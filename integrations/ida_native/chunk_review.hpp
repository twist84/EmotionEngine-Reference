#pragma once

#include "chunk_partition.hpp"
#include "chunk_inventory.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_chunk_review_work = 4000000;
inline constexpr std::size_t max_chunk_report_runs = 128;

enum class e_candidate_chunk_shape
{
    exclusive_entry, exclusive_continuation, shared_exit_hypothesis,
    alternate_entry_hypothesis, unresolved, partial_membership
};

inline const char* candidate_chunk_shape_name(e_candidate_chunk_shape shape)
{
    using enum e_candidate_chunk_shape;
    switch (shape)
    {
    case exclusive_entry: return "exclusive candidate entry";
    case exclusive_continuation: return "exclusive reachable continuation";
    case shared_exit_hypothesis: return "shared-exit hypothesis";
    case alternate_entry_hypothesis: return "alternate-entry/transfer hypothesis";
    case unresolved: return "unresolved shared membership";
    case partial_membership: return "partial group membership; parent completeness unknown";
    }
    return "unknown";
}

struct s_existing_chunk_piece
{
    s_idb_range range{};
    // Index in the validated selected-owner coverage, not a proposed owner.
    // Missing means outside that inventory, not necessarily unowned.
    std::optional<std::size_t> observed;
};

struct s_candidate_chunk_review
{
    std::size_t chunk_index = 0;
    e_candidate_chunk_shape shape = e_candidate_chunk_shape::unresolved;
    std::size_t pair_checks = 0, shared_exit_pairs = 0, alternate_pairs = 0;
    std::vector<s_existing_chunk_piece> pieces;
};

struct s_selected_chunk_review
{
    std::vector<s_candidate_chunk_review> rows;
    std::size_t omitted_rows = 0, total_rows = 0;
};

// Repartition the entire supplied group first; an incomplete peer cannot
// disappear from the parent set. Review only runs belonging to the chosen
// entry. Pair evidence is cached, bounded and evaluated for every pair of
// proposed parents in each displayed shared run. No primary selection.
inline std::expected<s_selected_chunk_review, e_chunk_partition_error> review_selected_chunks(
    const s_replacement_plan& plan, const s_chunk_partition& partition,
    const s_owner_coverage& coverage, std::uint32_t selected,
    std::size_t work_limit = max_chunk_review_work,
    std::size_t run_limit = max_chunk_report_runs)
{
    work_limit = std::min(work_limit, max_chunk_review_work);
    run_limit = std::min(run_limit, max_chunk_report_runs);
    if (plan.candidates.size() > max_plan_candidates ||
        partition.chunks.size() > max_plan_rows || coverage.chunks.size() > max_owner_chunks)
    {
        return std::unexpected(e_chunk_partition_error::work_limit);
    }
    std::map<std::uint32_t, const s_replacement_range*> walks;
    for (const auto& candidate : plan.candidates)
    {
        if (!walks.emplace(candidate.entry, &candidate).second)
        {
            return std::unexpected(e_chunk_partition_error::duplicate_entry);
        }
    }
    if (!walks.contains(selected))
    {
        return std::unexpected(e_chunk_partition_error::empty_plan);
    }
    std::map<std::pair<std::uint32_t, std::uint32_t>, e_overlap_shape> shapes;
    s_selected_chunk_review result{};
    for (std::size_t i = 0; i < partition.chunks.size(); ++i)
    {
        const auto& chunk = partition.chunks[i];
        if (!std::binary_search(chunk.parents.begin(), chunk.parents.end(), selected))
        {
            continue;
        }
        ++result.total_rows;
        if (result.rows.size() >= run_limit)
        {
            ++result.omitted_rows;
            continue;
        }
        s_candidate_chunk_review review{};
        review.chunk_index = i;
        if (!partition.incomplete_entries.empty())
        {
            review.shape = e_candidate_chunk_shape::partial_membership;
        }
        else if (chunk.parents.size() == 1u)
        {
            review.shape = chunk.entries.empty() ? e_candidate_chunk_shape::exclusive_continuation :
                e_candidate_chunk_shape::exclusive_entry;
        }
        else
        {
            for (std::size_t left = 0; left < chunk.parents.size(); ++left)
            {
                for (std::size_t right = left + 1; right < chunk.parents.size(); ++right)
                {
                    if (work_limit == 0)
                    {
                        return std::unexpected(e_chunk_partition_error::work_limit);
                    }
                    --work_limit;
                    const auto key = std::pair{chunk.parents[left], chunk.parents[right]};
                    auto found = shapes.find(key);
                    if (found == shapes.end())
                    {
                        const auto a = walks.find(key.first);
                        const auto b = walks.find(key.second);
                        if (a == walks.end() || b == walks.end())
                        {
                            return std::unexpected(e_chunk_partition_error::incomplete_walk);
                        }
                        const auto cost = a->second->member_observations.size() +
                            b->second->member_observations.size();
                        if (cost > work_limit)
                        {
                            return std::unexpected(e_chunk_partition_error::work_limit);
                        }
                        work_limit -= cost;
                        found = shapes.emplace(key, classify_overlap_shape(*a->second, *b->second).kind).first;
                    }
                    ++review.pair_checks;
                    if (found->second == e_overlap_shape::shared_exit_region)
                    {
                        ++review.shared_exit_pairs;
                    }
                    else if (found->second == e_overlap_shape::selected_reaches_peer ||
                        found->second == e_overlap_shape::peer_reaches_selected ||
                        found->second == e_overlap_shape::mutually_reachable)
                    {
                        ++review.alternate_pairs;
                    }
                }
            }
            if (review.shared_exit_pairs == review.pair_checks && chunk.entries.empty())
            {
                review.shape = e_candidate_chunk_shape::shared_exit_hypothesis;
            }
            else if (review.alternate_pairs == review.pair_checks)
            {
                review.shape = e_candidate_chunk_shape::alternate_entry_hypothesis;
            }
        }
        // Selected-owner coverage is validated/sorted by inspect_owner_coverage.
        // Intersect exact ranges, explicitly retaining outside-scope gaps.
        auto current = chunk.mapped.begin;
        auto existing = std::lower_bound(coverage.chunks.begin(), coverage.chunks.end(), current,
            [](const auto& observed, std::uint64_t ea) { return observed.chunk.range.end <= ea; });
        for (; existing != coverage.chunks.end() && existing->chunk.range.begin < chunk.mapped.end;
            ++existing)
        {
            const auto begin = std::max(current, existing->chunk.range.begin);
            const auto end = std::min(chunk.mapped.end, existing->chunk.range.end);
            if (current < begin)
            {
                review.pieces.push_back({{current, begin}, {}});
            }
            if (begin < end)
            {
                review.pieces.push_back({{begin, end},
                    static_cast<std::size_t>(existing - coverage.chunks.begin())});
                current = end;
            }
        }
        if (current < chunk.mapped.end)
        {
            review.pieces.push_back({{current, chunk.mapped.end}, {}});
        }
        if (review.pieces.size() > work_limit)
        {
            return std::unexpected(e_chunk_partition_error::work_limit);
        }
        work_limit -= review.pieces.size();
        result.rows.push_back(std::move(review));
    }
    return result;
}
}
