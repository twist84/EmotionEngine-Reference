#pragma once

#include "overlap_shape.hpp"

namespace ee_ida
{
// A partition of the supplied complete walks, not of functions in the IDB.
// Parents are candidate entry PCs, never IDA primary-owner decisions.
enum class e_chunk_partition_error
{
    work_limit, empty_plan, incomplete_walk, duplicate_entry,
    invalid_mapping, mapping_conflict, role_conflict
};

inline const char* chunk_partition_error_name(e_chunk_partition_error error)
{
    using enum e_chunk_partition_error;
    switch (error)
    {
    case work_limit: return "work limit";
    case empty_plan: return "empty plan";
    case incomplete_walk: return "incomplete candidate walk";
    case duplicate_entry: return "duplicate candidate entry";
    case invalid_mapping: return "invalid mapping";
    case mapping_conflict: return "mapping conflict";
    case role_conflict: return "ordinary/delay role conflict";
    }
    return "unknown";
}

struct s_candidate_chunk
{
    s_idb_range linked{}, mapped{};
    std::vector<std::uint32_t> parents, entries;
    std::vector<s_walk_member> words;
    bool operator==(const s_candidate_chunk&) const = default;
};

struct s_chunk_partition
{
    std::vector<s_candidate_chunk> chunks;
    std::vector<s_idb_range> uncovered_ranges;
    std::vector<std::uint32_t> incomplete_entries;
    bool operator==(const s_chunk_partition&) const = default;
};

inline std::expected<s_chunk_partition, e_chunk_partition_error> partition_walk_chunks(
    const s_replacement_plan& plan, std::size_t row_limit = max_plan_rows,
    bool allow_partial = false)
{
    using enum e_chunk_partition_error;
    if (plan.candidates.empty())
    {
        return std::unexpected(empty_plan);
    }
    row_limit = std::min(row_limit, max_plan_rows);
    if (plan.candidates.size() > max_plan_candidates ||
        plan.uncovered_ranges.size() > row_limit)
    {
        return std::unexpected(work_limit);
    }
    struct s_word_membership
    {
        s_walk_member word;
        std::vector<std::uint32_t> parents;
    };
    std::size_t total = 0;
    s_chunk_partition result{};
    std::set<std::uint32_t> entries;
    std::map<std::uint32_t, s_word_membership> words;
    std::map<std::uint64_t, std::uint32_t> reverse_mapping;
    for (const auto& candidate : plan.candidates)
    {
        if (candidate.member_observations.size() > row_limit - total ||
            candidate.control.size() > max_flow_nodes)
        {
            return std::unexpected(work_limit);
        }
        total += candidate.member_observations.size();
        if (!entries.insert(candidate.entry).second)
        {
            return std::unexpected(duplicate_entry);
        }
        t_member_index members;
        t_control_index control;
        if (!index_control(candidate, members, control))
        {
            if (!allow_partial || candidate.members.size() != candidate.member_observations.size())
            {
                return std::unexpected(incomplete_walk);
            }
            // A failed graph validation may leave partially filled indexes.
            // Rebuild solely from exact observations; never infer reachability.
            members.clear();
            result.incomplete_entries.push_back(candidate.entry);
            for (std::size_t i = 0; i < candidate.members.size(); ++i)
            {
                const auto& member = candidate.member_observations[i];
                if (member.pc != candidate.members[i] || (member.pc & 3u) != 0 ||
                    walk_role(member) == 0 || walk_role(member) == 3 ||
                    !members.emplace(member.pc, &member).second)
                {
                    return std::unexpected(incomplete_walk);
                }
            }
        }
        for (const auto& [pc, member] : members)
        {
            if (!member->mapped && allow_partial)
            {
                continue;
            }
            if (!member->mapped || (*member->mapped & 3u) != 0 ||
                *member->mapped > UINT64_MAX - 4u)
            {
                return std::unexpected(invalid_mapping);
            }
            const auto [reverse, new_mapping] = reverse_mapping.emplace(*member->mapped, pc);
            if (!new_mapping && reverse->second != pc)
            {
                return std::unexpected(mapping_conflict);
            }
            auto [position, inserted] = words.try_emplace(pc, s_word_membership{*member, {}});
            auto& observation = position->second;
            if (!inserted && observation.word.mapped != member->mapped)
            {
                return std::unexpected(mapping_conflict);
            }
            if (!inserted && walk_role(observation.word) != walk_role(*member))
            {
                return std::unexpected(role_conflict);
            }
            observation.parents.push_back(candidate.entry);
        }
    }
    std::sort(result.incomplete_entries.begin(), result.incomplete_entries.end());
    result.uncovered_ranges = plan.uncovered_ranges;
    for (auto& [pc, observation] : words)
    {
        std::sort(observation.parents.begin(), observation.parents.end());
        const auto linked = static_cast<std::uint64_t>(pc);
        const auto mapped = *observation.word.mapped;
        const bool entry = entries.contains(pc);
        if (result.chunks.empty() || entry ||
            result.chunks.back().linked.end != linked ||
            result.chunks.back().mapped.end != mapped ||
            result.chunks.back().parents != observation.parents)
        {
            s_candidate_chunk chunk{};
            chunk.linked = {linked, linked + 4u};
            chunk.mapped = {mapped, mapped + 4u};
            chunk.parents = observation.parents;
            if (entry)
            {
                chunk.entries.push_back(pc);
            }
            result.chunks.push_back(std::move(chunk));
        }
        auto& chunk = result.chunks.back();
        chunk.linked.end = linked + 4u;
        chunk.mapped.end = mapped + 4u;
        chunk.words.push_back(observation.word);
    }
    return result;
}
}
