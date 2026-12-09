#pragma once

#include "replacement_planner.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_owner_chunks = 4096;
inline constexpr std::size_t max_tail_referers = 65536;

struct s_observed_chunk
{
    s_idb_range range{};
    bool entry = false;
    std::vector<std::uint64_t> owners;
    std::optional<std::uint64_t> primary;
    bool operator==(const s_observed_chunk&) const = default;
};

struct s_chunk_coverage
{
    s_observed_chunk chunk;
    std::uint64_t covered = 0;
    std::vector<s_idb_range> gaps;
};

struct s_owner_coverage
{
    std::vector<s_chunk_coverage> chunks;
    std::uint64_t bytes = 0, covered = 0, shared_bytes = 0, shared_covered = 0;
    std::size_t shared_chunks = 0;
};

enum class e_chunk_error
{
    invalid_range, invalid_owners, missing_entry, overlapping_chunks, work_limit
};

// Validate a complete selected-owner snapshot. Shared tails are not exclusive
// ownership even when the selected owner is the primary IDA referer.
inline std::expected<s_owner_coverage, e_chunk_error> inspect_owner_coverage(
    const s_replacement_plan& plan, std::vector<s_observed_chunk> chunks)
{
    using enum e_chunk_error;
    if (chunks.size() > max_owner_chunks || plan.candidates.size() > max_plan_candidates)
    {
        return std::unexpected(work_limit);
    }
    std::sort(chunks.begin(), chunks.end(), [](const auto& a, const auto& b)
        {
            return a.range.begin < b.range.begin;
        });
    std::size_t entries = 0, referers = 0;
    s_owner_coverage result{};
    std::optional<std::uint64_t> previous_end;
    for (auto& chunk : chunks)
    {
        const auto [begin, end] = chunk.range;
        if (end <= begin || (begin & 3u) != 0 || (end & 3u) != 0)
        {
            return std::unexpected(invalid_range);
        }
        if (previous_end && begin < *previous_end)
        {
            return std::unexpected(overlapping_chunks);
        }
        previous_end = end;
        const auto bytes = end - begin;
        if (bytes > max_file_bytes - result.bytes ||
            chunk.owners.size() > max_tail_referers - referers)
        {
            return std::unexpected(work_limit);
        }
        referers += chunk.owners.size();
        std::sort(chunk.owners.begin(), chunk.owners.end());
        if (std::adjacent_find(chunk.owners.begin(), chunk.owners.end()) != chunk.owners.end() ||
            !std::binary_search(chunk.owners.begin(), chunk.owners.end(), plan.owner) ||
            !chunk.primary ||
            !std::binary_search(chunk.owners.begin(), chunk.owners.end(), *chunk.primary))
        {
            return std::unexpected(invalid_owners);
        }
        if (chunk.entry)
        {
            ++entries;
            if (chunk.range != plan.entry_chunk || begin != plan.owner ||
                chunk.owners.size() != 1 || chunk.primary != plan.owner)
            {
                return std::unexpected(invalid_owners);
            }
        }
        result.bytes += bytes;
    }
    if (entries != 1)
    {
        return std::unexpected(missing_entry);
    }
    // Merge mapped intervals once across all walks. Count only their
    // intersections with actual chunks; gaps between chunks are not function bytes.
    std::vector<s_idb_range> ranges;
    for (const auto& row : plan.candidates)
    {
        if (row.mapped_ranges.size() > max_plan_rows - ranges.size())
        {
            return std::unexpected(work_limit);
        }
        for (const auto& range : row.mapped_ranges)
        {
            if (range.end <= range.begin || (range.begin & 3u) != 0 || (range.end & 3u) != 0)
            {
                return std::unexpected(invalid_range);
            }
            ranges.push_back(range);
        }
    }
    std::sort(ranges.begin(), ranges.end(), [](const auto& a, const auto& b)
        {
            return a.begin < b.begin;
        });
    std::vector<s_idb_range> merged;
    for (const auto& range : ranges)
    {
        if (merged.empty() || range.begin > merged.back().end)
        {
            merged.push_back(range);
        }
        else
        {
            merged.back().end = std::max(merged.back().end, range.end);
        }
    }
    std::size_t index = 0;
    for (auto& chunk : chunks)
    {
        s_chunk_coverage coverage{};
        coverage.chunk = std::move(chunk);
        const auto [begin, end] = coverage.chunk.range;
        auto next = begin;
        for (; index < merged.size() && merged[index].end <= begin; ++index)
        {
        }
        for (auto i = index; i < merged.size() && merged[i].begin < end; ++i)
        {
            const auto first = std::max(begin, merged[i].begin);
            const auto last = std::min(end, merged[i].end);
            if (first > next)
            {
                coverage.gaps.push_back({next, first});
            }
            coverage.covered += last - first;
            next = last;
        }
        if (next < end)
        {
            coverage.gaps.push_back({next, end});
        }
        result.covered += coverage.covered;
        if (coverage.chunk.owners.size() > 1)
        {
            ++result.shared_chunks;
            result.shared_bytes += end - begin;
            result.shared_covered += coverage.covered;
        }
        result.chunks.push_back(std::move(coverage));
    }
    return result;
}
}
