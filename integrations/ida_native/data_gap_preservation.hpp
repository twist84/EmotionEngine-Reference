#pragma once

#include "data_gap_snapshot.hpp"
#include "chunk_partition.hpp"

namespace ee_ida
{
enum class e_data_preservation_review
{
    observed_scope, incomplete_inventory, incomplete_partition, invalid_scope,
    code_overlap, unsupported_type, code_reference, work_limit
};

inline const char* data_preservation_review_name(e_data_preservation_review review)
{
    using enum e_data_preservation_review;
    switch (review)
    {
    case observed_scope: return "complete scoped data observations; no mutation authorization";
    case incomplete_inventory: return "incomplete or refused data inventory";
    case incomplete_partition: return "incomplete candidate membership";
    case invalid_scope: return "data snapshot does not exactly cover uncovered intervals";
    case code_overlap: return "candidate code overlaps data item";
    case unsupported_type: return "typed data requires additional metadata qualification";
    case code_reference: return "code reference to/from data requires review";
    case work_limit: return "work limit";
    }
    return "unknown";
}

// Require exact coverage of every gap in the validated selected-owner
// inventory. A complete observation is only a diagnostic prerequisite.
// In particular, this does not qualify operand metadata or type dependencies.
inline e_data_preservation_review review_data_preservation_scope(
    const s_owner_coverage& coverage, const s_chunk_partition& partition,
    const s_data_gap_snapshot& snapshot)
{
    using enum e_data_preservation_review;
    if (!snapshot.inventory_complete || snapshot.skipped_items != 0)
    {
        return incomplete_inventory;
    }
    if (!partition.incomplete_entries.empty())
    {
        return incomplete_partition;
    }
    if (coverage.chunks.size() > max_owner_chunks ||
        partition.chunks.size() > max_plan_rows ||
        snapshot.items.size() > max_data_gap_items ||
        snapshot.references.size() > max_snapshot_xrefs)
    {
        return work_limit;
    }
    std::vector<s_idb_range> mapped;
    for (const auto& run : partition.chunks)
    {
        if (run.mapped.end <= run.mapped.begin)
        {
            return invalid_scope;
        }
        mapped.push_back(run.mapped);
    }
    std::sort(mapped.begin(), mapped.end(), [](const auto& a, const auto& b)
        {
            return a.begin < b.begin;
        });
    for (std::size_t i = 1; i < mapped.size(); ++i)
    {
        if (mapped[i].begin < mapped[i - 1].end)
        {
            return invalid_scope;
        }
    }
    std::size_t index = 0, examined = 0, gap_count = 0;
    std::optional<std::uint64_t> previous_end;
    for (const auto& row : coverage.chunks)
    {
        for (const auto& gap : row.gaps)
        {
            if (++gap_count > max_plan_rows)
            {
                return work_limit;
            }
            if (gap.end <= gap.begin || gap.begin < row.chunk.range.begin ||
                gap.end > row.chunk.range.end ||
                (previous_end && gap.begin < *previous_end))
            {
                return invalid_scope;
            }
            previous_end = gap.end;
            const auto overlap = std::lower_bound(mapped.begin(), mapped.end(), gap.begin,
                [](const auto& range, std::uint64_t address) { return range.end <= address; });
            if (overlap != mapped.end() && overlap->begin < gap.end)
            {
                return code_overlap;
            }
            auto current = gap.begin;
            while (current < gap.end)
            {
                if (index >= snapshot.items.size())
                {
                    return invalid_scope;
                }
                const auto& item = snapshot.items[index++];
                if (item.range.begin != current || item.range.end <= current ||
                    item.range.end > gap.end ||
                    item.bytes.size() != item.range.end - current)
                {
                    return invalid_scope;
                }
                if (item.bytes.size() > max_data_snapshot_bytes - examined)
                {
                    return work_limit;
                }
                examined += item.bytes.size();
                for (std::size_t i = 0; i < item.bytes.size(); ++i)
                {
                    const auto& byte = item.bytes[i];
                    if (byte.ea != current + i ||
                        item.bytes.front().offset > UINT64_MAX - i ||
                        byte.offset != item.bytes.front().offset + i)
                    {
                        return invalid_scope;
                    }
                    if (byte.typed)
                    {
                        return unsupported_type;
                    }
                }
                current = item.range.end;
            }
        }
    }
    if (index != snapshot.items.size())
    {
        return invalid_scope;
    }
    for (const auto& ref : snapshot.references)
    {
        const auto address = ref.incoming ? ref.to : ref.from;
        const auto found = std::upper_bound(snapshot.items.begin(), snapshot.items.end(), address,
            [](std::uint64_t ea, const auto& item) { return ea < item.range.begin; });
        if (found == snapshot.items.begin() || address >= std::prev(found)->range.end)
        {
            return invalid_scope;
        }
        if (ref.code)
        {
            return code_reference;
        }
    }
    return observed_scope;
}

enum class e_data_preservation_change { unchanged, incomplete_scope, item_layout, bytes_or_metadata, references };

// Compare the original fixed data-item scope, NOT the new function gaps:
// a successfully detached item is no longer in the old owner's inventory.
// The caller must separately verify the requested ownership changes.
inline e_data_preservation_change compare_data_preservation(
    const s_data_gap_snapshot& before, const s_data_gap_snapshot& after)
{
    using enum e_data_preservation_change;
    if (!before.inventory_complete || !after.inventory_complete ||
        before.skipped_items != 0 || after.skipped_items != 0)
    {
        return incomplete_scope;
    }
    if (before.items.size() != after.items.size())
    {
        return item_layout;
    }
    for (std::size_t i = 0; i < before.items.size(); ++i)
    {
        if (before.items[i].range != after.items[i].range)
        {
            return item_layout;
        }
        if (before.items[i].bytes != after.items[i].bytes)
        {
            return bytes_or_metadata;
        }
    }
    return before.references == after.references ? unchanged : references;
}
}
