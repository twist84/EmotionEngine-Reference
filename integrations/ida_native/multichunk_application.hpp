#pragma once

#include "multichunk_plan.hpp"
#include "data_gap_preservation.hpp"
#include "stack_observation.hpp"

namespace ee_ida
{
struct s_multichunk_observations
{
    s_reconstruction_snapshot database;
    s_data_gap_snapshot data;
    s_frame_inventory frame;
    std::vector<s_candidate_stack_observation> stacks;
    bool operator==(const s_multichunk_observations&) const = default;
};

enum class e_multichunk_gate
{
    structural, stale, identity, data, frame, stack, code, reference, primary
};

inline const char* multichunk_gate_name(e_multichunk_gate value)
{
    using enum e_multichunk_gate;
    switch (value)
    {
    case structural: return "structural proposal refused";
    case stale: return "scoped observations changed";
    case identity: return "input identity or original ownership differs";
    case data: return "data preservation scope incomplete or conflicting";
    case frame: return "existing or unsupported frame/metadata";
    case stack: return "missing or nonzero stack observations";
    case code: return "code byte, mapping or ownership mismatch";
    case reference: return "unsupported crossing reference";
    case primary: return "explicit shared-tail primary selection required";
    }
    return "unknown";
}

// Pure review; caller must additionally qualify native operand metadata,
// input identity, original file bytes and all unrelated IDB state. No native
// mutation is connected to this interface.
template<typename t_is_call>
std::expected<s_multichunk_proposal, e_multichunk_gate> review_multichunk_application(
    const s_replacement_plan& plan, const s_owner_coverage& coverage,
    const s_multichunk_observations& before, const s_multichunk_observations& after,
    bool identity_matches, bool supported_metadata,
    const std::map<std::uint64_t, std::uint64_t>& shared_primaries, t_is_call is_call)
{
    using gate = e_multichunk_gate;
    auto proposal = build_multichunk_proposal(plan, coverage);
    const auto partition = partition_walk_chunks(plan);
    if (!proposal || !partition)
    {
        return std::unexpected(gate::structural);
    }
    if (before != after)
    {
        return std::unexpected(gate::stale);
    }
    const auto& db = after.database;
    if (!identity_matches || db.owner != plan.owner || db.input_size == 0 ||
        std::all_of(db.digest.begin(), db.digest.end(), [](auto byte) { return byte == 0; }) ||
        db.chunks.size() != 1 || db.chunks.front() != coverage.chunks.front().chunk)
    {
        return std::unexpected(gate::identity);
    }
    if (review_data_preservation_scope(coverage, *partition, after.data) !=
        e_data_preservation_review::observed_scope)
    {
        return std::unexpected(gate::data);
    }
    const auto& frame = after.frame;
    if (!supported_metadata || frame.owner != plan.owner ||
        validate_frame_inventory(frame, coverage) != e_frame_inventory_status::observed ||
        frame.frame_id || frame.locals || frame.saved || frame.purged_args ||
        frame.frame_pointer_delta || !frame.points.empty() || !frame.regvars.empty() || !frame.labels.empty())
    {
        return std::unexpected(gate::frame);
    }
    if (after.stacks.size() != plan.candidates.size())
    {
        return std::unexpected(gate::stack);
    }
    std::map<std::uint32_t, const s_candidate_stack_observation*> stacks;
    for (const auto& stack : after.stacks)
    {
        if (stack.owner != plan.owner || !stack.complete_partition || stack.missing ||
            stack.nonzero || stack.marked || stack.shared_marked ||
            !stacks.emplace(stack.entry, &stack).second)
        {
            return std::unexpected(gate::stack);
        }
    }
    std::map<std::uint64_t, std::vector<std::uint32_t>> memberships;
    std::map<std::uint32_t, std::vector<std::uint64_t>> candidate_words;
    for (const auto& run : partition->chunks)
    {
        for (const auto& word : run.words)
        {
            memberships.emplace(*word.mapped, run.parents);
            for (const auto parent : run.parents)
            {
                candidate_words[parent].push_back(*word.mapped);
            }
        }
    }
    for (auto& [entry, words] : candidate_words)
    {
        const auto found = stacks.find(entry);
        std::sort(words.begin(), words.end());
        if (found == stacks.end() || found->second->words.size() != words.size())
        {
            return std::unexpected(gate::stack);
        }
        for (std::size_t i = 0; i < words.size(); ++i)
        {
            const auto& row = found->second->words[i];
            if (row.ea != words[i] || row.shared != (memberships.at(row.ea).size() > 1) ||
                row.state != s_stack_word_state{})
            {
                return std::unexpected(gate::stack);
            }
        }
    }
    const auto size = plan.entry_chunk.end - plan.owner;
    if (size / 4u > max_snapshot_words || db.words.size() != size / 4u ||
        db.references.size() > max_snapshot_xrefs)
    {
        return std::unexpected(gate::code);
    }
    std::map<std::uint64_t, const s_data_snapshot_byte*> data_bytes;
    for (const auto& item : after.data.items)
    {
        for (const auto& byte : item.bytes)
        {
            data_bytes.emplace(byte.ea, &byte);
        }
    }
    for (std::size_t i = 0; i < db.words.size(); ++i)
    {
        const auto& word = db.words[i];
        const auto ea = plan.owner + i * 4u;
        if (word.ea != ea || word.typed || !word.offsets[0] ||
            *word.offsets[0] > UINT64_MAX - 3u)
        {
            return std::unexpected(gate::code);
        }
        const bool code_word = memberships.contains(ea);
        if (code_word && (!word.code_word || word.item_head != ea || word.item_size != 4 ||
            !word.executable || !word.segment || word.segment->begin > ea || word.segment->end < ea + 4u))
        {
            return std::unexpected(gate::code);
        }
        if (!code_word && word.code_word)
        {
            return std::unexpected(gate::data);
        }
        for (unsigned j = 0; j < 4; ++j)
        {
            if (!word.bytes[j] || word.offsets[j] != *word.offsets[0] + j ||
                word.owners[j] != plan.owner || word.chunks[j] != plan.owner)
            {
                return std::unexpected(gate::code);
            }
            if (!code_word)
            {
                const auto found = data_bytes.find(ea + j);
                if (found == data_bytes.end() || found->second->value != *word.bytes[j] ||
                    found->second->offset != *word.offsets[j] || found->second->flags != word.flags[j])
                {
                    return std::unexpected(gate::data);
                }
            }
        }
    }
    const auto is_entry = [&](std::uint64_t ea)
    {
        return std::any_of(proposal->entries.begin(), proposal->entries.end(),
            [ea](const auto& range) { return range.begin == ea; });
    };
    for (const auto& ref : db.references)
    {
        if (!ref.code)
        {
            continue;
        }
        const auto from = memberships.find(ref.from), to = memberships.find(ref.to);
        if (from != memberships.end() && to != memberships.end())
        {
            // A non-call transfer must preserve every source membership.
            if (std::includes(to->second.begin(), to->second.end(),
                    from->second.begin(), from->second.end()))
            {
                continue;
            }
        }
        if (!is_call(ref.type) || (to != memberships.end() && !is_entry(ref.to)) ||
            (ref.to >= plan.owner && ref.to < plan.entry_chunk.end && to == memberships.end()) ||
            (ref.from >= plan.owner && ref.from < plan.entry_chunk.end && from == memberships.end()))
        {
            return std::unexpected(gate::reference);
        }
    }
    std::size_t selected = 0;
    for (auto& tail : proposal->tails)
    {
        if (tail.primary)
        {
            continue;
        }
        const auto found = shared_primaries.find(tail.range.begin);
        if (found == shared_primaries.end() ||
            !std::binary_search(tail.parents.begin(), tail.parents.end(), found->second))
        {
            return std::unexpected(gate::primary);
        }
        tail.primary = found->second;
        ++selected;
    }
    if (selected != shared_primaries.size())
    {
        return std::unexpected(gate::primary);
    }
    return *proposal;
}

// Expected per-parent inventory after every successful operation, sorted by
// address. Shared tails have the same complete parent set for each parent.
inline std::optional<std::vector<s_observed_chunk>> expected_multichunk_inventory(
    const s_multichunk_proposal& proposal, std::uint64_t parent)
{
    const auto entry = std::find_if(proposal.entries.begin(), proposal.entries.end(),
        [parent](const auto& range) { return range.begin == parent; });
    if (entry == proposal.entries.end() || proposal.tails.size() > max_owner_chunks)
    {
        return std::nullopt;
    }
    std::vector<s_observed_chunk> result{{*entry, true, {parent}, parent}};
    for (const auto& tail : proposal.tails)
    {
        if (std::binary_search(tail.parents.begin(), tail.parents.end(), parent))
        {
            if (!tail.primary || result.size() >= max_owner_chunks)
            {
                return std::nullopt;
            }
            result.push_back({tail.range, false, tail.parents, tail.primary});
        }
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b)
        { return a.range.begin < b.range.begin; });
    return result;
}

enum class e_multichunk_operation { shrink, create, attach };
struct s_multichunk_step
{
    e_multichunk_operation operation;
    s_idb_range range;
    std::uint64_t parent;
    bool operator==(const s_multichunk_step&) const = default;
};

enum class e_multichunk_result { refused, stale, precondition, operation_failed, verification_failed, final_failed, analysis_pending, complete };
enum class e_multichunk_final { failed, analysis_pending, verified };
inline const char* multichunk_result_name(e_multichunk_result value)
{
    using enum e_multichunk_result;
    switch (value)
    {
    case refused: return "refused or not confirmed";
    case stale: return "revalidation failed";
    case precondition: return "operation precondition failed";
    case operation_failed: return "SDK operation failed";
    case verification_failed: return "operation verification failed";
    case final_failed: return "final scoped verification failed or unavailable";
    case analysis_pending: return "all operations verified; final preservation verification pending auto-analysis";
    case complete: return "immediate scoped verification complete";
    }
    return "unknown";
}

struct s_multichunk_result
{
    e_multichunk_result status = e_multichunk_result::refused;
    bool mutation_attempted = false;
    std::size_t verified_steps = 0;
    std::optional<s_multichunk_step> failed_step;
};

// Caller must pass an approved proposal, revalidate the exact review and
// supply synchronous callbacks. No rollback or atomicity is implied.
template<typename t_revalidate, typename t_ready, typename t_apply, typename t_verify, typename t_final>
s_multichunk_result apply_multichunk_proposal(const s_multichunk_proposal& proposal,
    bool confirmed, t_revalidate revalidate, t_ready ready, t_apply apply, t_verify verify, t_final final)
{
    using status = e_multichunk_result;
    using op = e_multichunk_operation;
    s_multichunk_result result{};
    if (!confirmed || proposal.entries.size() < 2 || proposal.entries.size() > max_plan_candidates ||
        proposal.tails.size() > max_plan_rows || proposal.uncovered.size() > max_plan_rows ||
        proposal.retained != proposal.entries.front() ||
        proposal.retained.begin != proposal.original.begin ||
        proposal.original.end <= proposal.original.begin)
    {
        return result;
    }
    std::vector<s_idb_range> partition = proposal.entries;
    std::set<std::uint64_t> entries;
    std::vector<s_multichunk_step> steps{{op::shrink, proposal.retained, proposal.retained.begin}};
    for (const auto& range : proposal.entries)
    {
        if (!entries.insert(range.begin).second)
        {
            return result;
        }
        if (range != proposal.retained)
        {
            steps.push_back({op::create, range, range.begin});
        }
    }
    for (const auto& tail : proposal.tails)
    {
        if (tail.parents.empty() || tail.parents.size() > 2 || !tail.primary ||
            !std::is_sorted(tail.parents.begin(), tail.parents.end()) ||
            std::adjacent_find(tail.parents.begin(), tail.parents.end()) != tail.parents.end() ||
            !std::binary_search(tail.parents.begin(), tail.parents.end(), *tail.primary))
        {
            return result;
        }
        partition.push_back(tail.range);
        steps.push_back({op::attach, tail.range, *tail.primary});
        for (const auto parent : tail.parents)
        {
            if (!entries.contains(parent))
            {
                return result;
            }
            if (parent != *tail.primary)
            {
                steps.push_back({op::attach, tail.range, parent});
            }
        }
    }
    partition.insert(partition.end(), proposal.uncovered.begin(), proposal.uncovered.end());
    std::sort(partition.begin(), partition.end(), [](const auto& a, const auto& b)
        { return a.begin < b.begin; });
    auto next = proposal.original.begin;
    for (const auto& range : partition)
    {
        if (range.begin != next || range.end <= range.begin || range.end > proposal.original.end ||
            (range.begin & 3u) != 0 || (range.end & 3u) != 0)
        {
            return result;
        }
        next = range.end;
    }
    if (next != proposal.original.end)
    {
        return result;
    }
    if (!revalidate())
    {
        result.status = status::stale;
        return result;
    }
    for (const auto& step : steps)
    {
        result.failed_step = step;
        if (!ready(step))
        {
            result.status = status::precondition;
            return result;
        }
        result.mutation_attempted = true;
        if (!apply(step))
        {
            result.status = status::operation_failed;
            return result;
        }
        if (!verify(step))
        {
            result.status = status::verification_failed;
            return result;
        }
        ++result.verified_steps;
    }
    result.failed_step.reset();
    switch (final(proposal))
    {
    case e_multichunk_final::failed:
        result.status = status::final_failed;
        break;
    case e_multichunk_final::analysis_pending:
        result.status = status::analysis_pending;
        break;
    case e_multichunk_final::verified:
        result.status = status::complete;
        break;
    }
    return result;
}
}
