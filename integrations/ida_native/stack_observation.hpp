#pragma once

#include "frame_review.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_stack_observation_words = 65536;

struct s_stack_word_state
{
    std::int64_t before = 0, effective = 0, change = 0;
    std::uint64_t marked_operands = 0;
    bool operator==(const s_stack_word_state&) const = default;
};

struct s_stack_word_record
{
    std::uint64_t ea = 0;
    std::optional<s_stack_word_state> state;
    bool shared = false;
    bool operator==(const s_stack_word_record&) const = default;
};

struct s_candidate_stack_observation
{
    std::uint64_t owner = 0;
    std::uint32_t entry = 0;
    bool complete_partition = false;
    std::vector<s_stack_word_record> words;
    std::size_t missing = 0, nonzero = 0, marked = 0, shared_marked = 0;
    bool operator==(const s_candidate_stack_observation&) const = default;
};

// Record only IDA metadata for the explicit old owner. Zero returned by
// an SP query is not proof of a zero architectural stack displacement.
template<typename t_observe, typename t_idle>
std::expected<s_candidate_stack_observation, e_snapshot_error> observe_candidate_stack(
    const s_owner_coverage& coverage, const s_chunk_partition& partition,
    std::uint64_t owner, std::uint32_t selected, t_observe observe, t_idle idle,
    std::size_t word_limit = max_stack_observation_words)
{
    using enum e_snapshot_error;
    if (!idle())
    {
        return std::unexpected(analysis_busy);
    }
    if (coverage.chunks.size() > max_owner_chunks || partition.chunks.size() > max_plan_rows ||
        std::none_of(coverage.chunks.begin(), coverage.chunks.end(), [owner](const auto& row)
            { return row.chunk.entry && row.chunk.range.begin == owner; }))
    {
        return std::unexpected(unavailable);
    }
    word_limit = std::min(word_limit, max_stack_observation_words);
    s_candidate_stack_observation result{};
    result.owner = owner;
    result.entry = selected;
    result.complete_partition = partition.incomplete_entries.empty();
    std::size_t membership_budget = max_plan_rows;
    std::vector<const s_candidate_chunk*> runs;
    for (const auto& run : partition.chunks)
    {
        if (run.parents.empty() || run.parents.size() > membership_budget ||
            run.parents.size() > max_plan_candidates)
        {
            return std::unexpected(work_limit);
        }
        membership_budget -= run.parents.size();
        if (std::binary_search(run.parents.begin(), run.parents.end(), selected))
        {
            runs.push_back(&run);
        }
    }
    if (runs.empty())
    {
        return std::unexpected(unavailable);
    }
    std::sort(runs.begin(), runs.end(), [](const auto* a, const auto* b)
        { return a->mapped.begin < b->mapped.begin; });
    std::optional<std::uint64_t> previous_end;
    for (const auto* run : runs)
    {
        const auto range = run->mapped;
        if (range.end <= range.begin || (range.begin & 3u) != 0 ||
            (range.end & 3u) != 0 || (previous_end && range.begin < *previous_end) ||
            run->words.size() != (range.end - range.begin) / 4u)
        {
            return std::unexpected(unavailable);
        }
        previous_end = range.end;
        if (run->words.size() > word_limit)
        {
            return std::unexpected(work_limit);
        }
        word_limit -= run->words.size();
        for (std::size_t i = 0; i < run->words.size(); ++i)
        {
            const auto ea = range.begin + i * 4u;
            if (run->words[i].mapped != ea)
            {
                return std::unexpected(unavailable);
            }
            s_stack_word_record row{};
            row.ea = ea;
            row.shared = run->parents.size() > 1u;
            if (contains_owner_address(coverage, ea) && contains_owner_address(coverage, ea + 3u))
            {
                row.state = observe(owner, ea);
            }
            if (!row.state)
            {
                ++result.missing;
            }
            else
            {
                result.nonzero += row.state->before != 0 || row.state->effective != 0 ||
                    row.state->change != 0 ? 1u : 0u;
                result.marked += row.state->marked_operands != 0 ? 1u : 0u;
                result.shared_marked += row.shared && row.state->marked_operands != 0 ? 1u : 0u;
            }
            result.words.push_back(row);
        }
    }
    if (!idle())
    {
        return std::unexpected(analysis_busy);
    }
    return result;
}

enum class e_frame_preservation_change
{
    unchanged, incomplete_scope, frame_metadata, stack_scope, stack_observations
};

inline e_frame_preservation_change compare_frame_preservation(
    const s_frame_inventory& before, const s_frame_inventory& after,
    const s_candidate_stack_observation& stack_before, const s_candidate_stack_observation& stack_after)
{
    using enum e_frame_preservation_change;
    if (!stack_before.complete_partition || !stack_after.complete_partition ||
        stack_before.missing != 0 || stack_after.missing != 0 ||
        stack_before.words.empty() || stack_after.words.empty())
    {
        return incomplete_scope;
    }
    if (before.owner != stack_before.owner || after.owner != stack_after.owner ||
        stack_before.owner != stack_after.owner || stack_before.entry != stack_after.entry ||
        stack_before.words.size() != stack_after.words.size())
    {
        return stack_scope;
    }
    for (std::size_t i = 0; i < stack_before.words.size(); ++i)
    {
        const auto& a = stack_before.words[i];
        const auto& b = stack_after.words[i];
        if (a.ea != b.ea || a.shared != b.shared)
        {
            return stack_scope;
        }
        if (!a.state || !b.state)
        {
            return incomplete_scope;
        }
    }
    if (before != after)
    {
        return frame_metadata;
    }
    return stack_before == stack_after ? unchanged : stack_observations;
}
}
