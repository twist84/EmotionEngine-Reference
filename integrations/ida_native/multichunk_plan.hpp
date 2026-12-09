#pragma once

#include "chunk_partition.hpp"
#include "chunk_inventory.hpp"

namespace ee_ida
{
enum class e_multichunk_plan_error
{
    existing_chunks, candidate_evidence, partition, ownership, entry,
    delay_boundary, shared_region, uncovered_scope, work_limit
};

inline const char* multichunk_plan_error_name(e_multichunk_plan_error error)
{
    using enum e_multichunk_plan_error;
    switch (error)
    {
    case existing_chunks: return "initial scope requires one exclusive existing entry chunk";
    case candidate_evidence: return "weak or competing candidate or incomplete control evidence";
    case partition: return "complete mapped candidate partition unavailable";
    case ownership: return "mapped code ownership not verified";
    case entry: return "missing exclusive entry or retained original entry";
    case delay_boundary: return "delay association crosses proposed chunk boundary";
    case shared_region: return "shared region lacks initial two-parent closed-exit evidence";
    case uncovered_scope: return "candidate and owner coverage disagree";
    case work_limit: return "work limit";
    }
    return "unknown";
}

struct s_multichunk_tail
{
    s_idb_range range{};
    std::vector<std::uint64_t> parents;
    // No automatic primary choice for a shared tail.
    std::optional<std::uint64_t> primary;
    bool operator==(const s_multichunk_tail&) const = default;
};

struct s_multichunk_proposal
{
    s_idb_range original{}, retained{};
    std::vector<s_idb_range> entries, uncovered;
    std::vector<s_multichunk_tail> tails;
    bool operator==(const s_multichunk_proposal&) const = default;
};

// Structural preview only. Initial scope does not detach existing tails.
// Requires independent corroborated entries, complete word observations and
// a closed two-parent shared exit if overlap exists. Data, frame, xrefs,
// snapshot stability, user review and live operation verification are
// separate prerequisites; success here never authorizes mutation.
inline std::expected<s_multichunk_proposal, e_multichunk_plan_error> build_multichunk_proposal(
    const s_replacement_plan& plan, const s_owner_coverage& coverage,
    std::size_t work_limit = max_plan_rows)
{
    using enum e_multichunk_plan_error;
    work_limit = std::min(work_limit, max_plan_rows);
    if (coverage.chunks.size() != 1 || !coverage.chunks.front().chunk.entry ||
        coverage.chunks.front().chunk.range != plan.entry_chunk ||
        coverage.chunks.front().chunk.owners != std::vector<std::uint64_t>{plan.owner} ||
        coverage.chunks.front().chunk.primary != plan.owner ||
        plan.entry_chunk.begin != plan.owner || plan.entry_chunk.end <= plan.owner ||
        (plan.owner & 3u) != 0 || (plan.entry_chunk.end & 3u) != 0)
    {
        return std::unexpected(existing_chunks);
    }
    if (plan.candidates.size() < 2 || plan.candidates.size() > max_plan_candidates)
    {
        return std::unexpected(candidate_evidence);
    }
    std::map<std::uint32_t, const s_replacement_range*> walks;
    for (const auto& walk : plan.candidates)
    {
        if (!walk.corroborated || !walk.exact_return || incomplete_walk(walk) ||
            walk.corroborated_other_entries != 0 || !walk.idb_entry ||
            walk.ordinary_delay_aliases != 0 || walk.unknown_owners != 0 ||
            walk.other_owner != 0 || walk.non_code != 0 ||
            !walks.emplace(walk.entry, &walk).second ||
            walk.ownership.size() != walk.member_observations.size())
        {
            return std::unexpected(candidate_evidence);
        }
        if (walk.member_observations.size() > work_limit ||
            walk.control.size() > work_limit - walk.member_observations.size())
        {
            return std::unexpected(work_limit);
        }
        work_limit -= walk.member_observations.size() + walk.control.size();
        for (std::size_t i = 0; i < walk.ownership.size(); ++i)
        {
            const auto& member = walk.member_observations[i];
            const auto& observed = walk.ownership[i];
            if (!member.mapped || observed.pc != member.pc ||
                observed.mapped != member.mapped || !observed.complete ||
                observed.item != e_database_item::code ||
                observed.primary != plan.owner || observed.chunk != plan.owner ||
                observed.parents != std::vector<std::uint64_t>{plan.owner})
            {
                return std::unexpected(ownership);
            }
        }
        if (std::any_of(walk.control.begin(), walk.control.end(),
                [](const auto& node) { return node.successors.empty() && !node.exact_return; }))
        {
            return std::unexpected(candidate_evidence);
        }
    }
    const auto partitioned = partition_walk_chunks(plan);
    if (!partitioned)
    {
        return std::unexpected(partition);
    }
    std::map<std::uint32_t, std::size_t> run_at;
    std::map<std::uint32_t, std::uint64_t> entries;
    std::vector<const s_candidate_chunk*> ordered;
    for (std::size_t i = 0; i < partitioned->chunks.size(); ++i)
    {
        const auto& run = partitioned->chunks[i];
        ordered.push_back(&run);
        if (run.mapped.begin < plan.owner || run.mapped.end > plan.entry_chunk.end)
        {
            return std::unexpected(ownership);
        }
        for (const auto& word : run.words)
        {
            run_at.emplace(word.pc, i);
        }
        if (!run.entries.empty())
        {
            if (run.entries.size() != 1 || run.parents != run.entries ||
                walks.at(run.entries.front())->idb_entry != run.mapped.begin ||
                !run.words.front().ordinary ||
                !entries.emplace(run.entries.front(), run.mapped.begin).second)
            {
                return std::unexpected(entry);
            }
        }
    }
    if (entries.size() != walks.size())
    {
        return std::unexpected(entry);
    }
    for (const auto& walk : plan.candidates)
    {
        for (const auto& node : walk.control)
        {
            if (node.delay && run_at.at(node.pc) != run_at.at(*node.delay))
            {
                return std::unexpected(delay_boundary);
            }
        }
    }
    std::sort(ordered.begin(), ordered.end(), [](const auto* a, const auto* b)
        { return a->mapped.begin < b->mapped.begin; });
    s_multichunk_proposal result{};
    result.original = plan.entry_chunk;
    auto next = plan.owner;
    std::set<std::pair<std::uint32_t, std::uint32_t>> shared_pairs;
    for (const auto* run : ordered)
    {
        if (run->mapped.begin < next)
        {
            return std::unexpected(partition);
        }
        if (run->mapped.begin > next)
        {
            result.uncovered.push_back({next, run->mapped.begin});
        }
        next = run->mapped.end;
        if (!run->entries.empty())
        {
            result.entries.push_back(run->mapped);
            if (run->mapped.begin == plan.owner)
            {
                result.retained = run->mapped;
            }
            continue;
        }
        s_multichunk_tail tail{};
        tail.range = run->mapped;
        for (const auto parent : run->parents)
        {
            tail.parents.push_back(entries.at(parent));
        }
        std::sort(tail.parents.begin(), tail.parents.end());
        if (tail.parents.size() == 1)
        {
            tail.primary = tail.parents.front();
        }
        else
        {
            if (run->parents.size() != 2 ||
                !shared_pairs.emplace(run->parents[0], run->parents[1]).second)
            {
                return std::unexpected(shared_region);
            }
            const auto& left = *walks.at(run->parents[0]);
            const auto& right = *walks.at(run->parents[1]);
            const auto cost = left.member_observations.size() + right.member_observations.size();
            if (cost > work_limit)
            {
                return std::unexpected(work_limit);
            }
            work_limit -= cost;
            if (classify_overlap_shape(left, right).kind != e_overlap_shape::shared_exit_region)
            {
                return std::unexpected(shared_region);
            }
        }
        result.tails.push_back(std::move(tail));
    }
    if (next < plan.entry_chunk.end)
    {
        result.uncovered.push_back({next, plan.entry_chunk.end});
    }
    if (result.retained.begin != plan.owner || result.retained.end <= result.retained.begin)
    {
        return std::unexpected(entry);
    }
    if (result.uncovered != coverage.chunks.front().gaps ||
        result.uncovered != plan.uncovered_ranges)
    {
        return std::unexpected(uncovered_scope);
    }
    return result;
}
}
