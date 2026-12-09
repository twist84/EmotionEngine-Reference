#pragma once

#include "chunk_partition.hpp"

namespace ee_ida
{
struct s_chunk_delay_evidence
{
    std::uint32_t entry = 0, instruction = 0, slot = 0;
    bool same_run = false;
    bool operator==(const s_chunk_delay_evidence&) const = default;
};

struct s_chunk_word_evidence
{
    std::uint32_t pc = 0;
    std::optional<s_walk_word_ownership> observed;
    std::size_t missing = 0;
    bool disagreement = false;
};

struct s_chunk_evidence
{
    std::vector<s_chunk_delay_evidence> delays;
    std::vector<s_chunk_word_evidence> words;
    std::size_t missing_delay_parents = 0;
};

// Only the selected run is examined. Candidate entry PCs and existing IDB
// parent addresses are different coordinate spaces. Missing or conflicting
// observations are never replaced by a guessed primary.
inline std::expected<s_chunk_evidence, e_chunk_partition_error> inspect_chunk_evidence(
    const s_replacement_plan& plan, const s_candidate_chunk& run,
    std::size_t work_limit = max_plan_rows)
{
    work_limit = std::min(work_limit, max_plan_rows);
    if (plan.candidates.size() > max_plan_candidates ||
        run.words.size() > work_limit || run.parents.size() > max_plan_candidates)
    {
        return std::unexpected(e_chunk_partition_error::work_limit);
    }
    s_chunk_evidence result{};
    std::map<std::uint32_t, std::size_t> indices;
    for (const auto& word : run.words)
    {
        if (!indices.emplace(word.pc, result.words.size()).second)
        {
            return std::unexpected(e_chunk_partition_error::incomplete_walk);
        }
        result.words.push_back({word.pc, {}, 0, false});
    }
    work_limit -= run.words.size();
    for (const auto entry : run.parents)
    {
        const auto found = std::find_if(plan.candidates.begin(), plan.candidates.end(),
            [entry](const auto& candidate) { return candidate.entry == entry; });
        if (found == plan.candidates.end())
        {
            return std::unexpected(e_chunk_partition_error::incomplete_walk);
        }
        const auto& walk = *found;
        if (walk.control.size() > work_limit)
        {
            return std::unexpected(e_chunk_partition_error::work_limit);
        }
        work_limit -= walk.control.size();
        std::set<std::uint32_t> associated;
        for (const auto& node : walk.control)
        {
            if (!node.delay || !indices.contains(*node.delay))
            {
                continue;
            }
            if (node.pc > UINT32_MAX - 4u || node.pc + 4u != *node.delay ||
                !associated.insert(*node.delay).second)
            {
                return std::unexpected(e_chunk_partition_error::incomplete_walk);
            }
            result.delays.push_back({entry, node.pc, *node.delay, indices.contains(node.pc)});
        }
        if (walk.ownership.size() > work_limit || run.words.size() > work_limit - walk.ownership.size())
        {
            return std::unexpected(e_chunk_partition_error::work_limit);
        }
        work_limit -= walk.ownership.size() + run.words.size();
        std::map<std::uint32_t, const s_walk_word_ownership*> observed;
        for (const auto& item : walk.ownership)
        {
            if (indices.contains(item.pc) && !observed.emplace(item.pc, &item).second)
            {
                return std::unexpected(e_chunk_partition_error::incomplete_walk);
            }
        }
        for (const auto& word : run.words)
        {
            auto& state = result.words.at(indices.at(word.pc));
            if (word.delay && !associated.contains(word.pc))
            {
                ++result.missing_delay_parents;
            }
            const auto record = observed.find(word.pc);
            if (record == observed.end() || !record->second->complete)
            {
                ++state.missing;
                continue;
            }
            const auto& value = *record->second;
            if (value.parents.size() > work_limit)
            {
                return std::unexpected(e_chunk_partition_error::work_limit);
            }
            work_limit -= value.parents.size();
            if (value.mapped != word.mapped ||
                (state.observed && *state.observed != value))
            {
                state.disagreement = true;
            }
            if (!state.observed)
            {
                state.observed = value;
            }
        }
    }
    return result;
}
}
