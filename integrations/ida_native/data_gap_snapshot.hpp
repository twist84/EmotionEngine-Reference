#pragma once

#include "data_gap_evidence.hpp"
#include "reconstruction_snapshot.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_data_snapshot_bytes = 65536;

struct s_data_snapshot_byte
{
    std::uint64_t ea = 0, flags = 0;
    std::uint8_t value = 0;
    std::uint64_t offset = 0;
    bool typed = false;
    std::string name, comment, repeatable, type, fields, field_comments;
    bool operator==(const s_data_snapshot_byte&) const = default;
};

struct s_data_item_snapshot
{
    s_idb_range range{};
    std::vector<s_data_snapshot_byte> bytes;
    bool operator==(const s_data_item_snapshot&) const = default;
};

struct s_data_gap_snapshot
{
    std::vector<s_data_item_snapshot> items;
    std::vector<s_snapshot_reference> references;
    std::size_t skipped_items = 0;
    bool inventory_complete = false;
    bool operator==(const s_data_gap_snapshot&) const = default;
};

// Capture byte-level metadata and both directional reference inventories
// for items already observed as complete data. Revalidate the expected
// offset at every byte. This is a scoped observation, not a full IDB export
// or evidence that a change to function membership is safe.
template<typename t_byte, typename t_xrefs, typename t_idle>
std::expected<s_data_gap_snapshot, e_snapshot_error> capture_data_gap_snapshot(
    const s_data_gap_report& inventory, t_byte observe, t_xrefs xrefs, t_idle idle,
    std::size_t byte_limit = max_data_snapshot_bytes,
    std::size_t xref_limit = max_snapshot_xrefs,
    std::size_t text_limit = max_snapshot_text)
{
    using enum e_snapshot_error;
    if (!idle())
    {
        return std::unexpected(analysis_busy);
    }
    byte_limit = std::min(byte_limit, max_data_snapshot_bytes);
    xref_limit = std::min(xref_limit, max_snapshot_xrefs);
    text_limit = std::min(text_limit, max_snapshot_text);
    if (inventory.items.size() > max_data_gap_items)
    {
        return std::unexpected(work_limit);
    }
    s_data_gap_snapshot result{};
    result.inventory_complete = inventory.complete;
    std::optional<std::uint64_t> previous_end;
    const auto charge = [&](const std::string& value)
    {
        if (value.size() > text_limit)
        {
            return false;
        }
        text_limit -= value.size();
        return true;
    };
    for (const auto& item : inventory.items)
    {
        if (item.range.end <= item.range.begin ||
            (previous_end && item.range.begin < *previous_end))
        {
            return std::unexpected(unavailable);
        }
        previous_end = item.range.end;
        if (item.status != e_data_gap_status::observed_data)
        {
            ++result.skipped_items;
            continue;
        }
        const auto size = item.range.end - item.range.begin;
        if (!item.offset || size - 1u > UINT64_MAX - *item.offset)
        {
            return std::unexpected(unavailable);
        }
        if (size > byte_limit)
        {
            return std::unexpected(work_limit);
        }
        byte_limit -= static_cast<std::size_t>(size);
        s_data_item_snapshot captured{};
        captured.range = item.range;
        captured.bytes.reserve(static_cast<std::size_t>(size));
        for (auto ea = item.range.begin; ea < item.range.end; ++ea)
        {
            auto state = observe(ea, item.range);
            if (!state || state->ea != ea ||
                state->offset != *item.offset + (ea - item.range.begin))
            {
                return std::unexpected(unavailable);
            }
            if (!charge(state->name) || !charge(state->comment) ||
                !charge(state->repeatable) || !charge(state->type) ||
                !charge(state->fields) || !charge(state->field_comments))
            {
                return std::unexpected(work_limit);
            }
            captured.bytes.push_back(std::move(*state));
            for (const bool incoming : {true, false})
            {
                const auto visit = [&](const s_metadata_xref& ref)
                {
                    if (result.references.size() >= xref_limit ||
                        (incoming ? ref.to != ea : ref.from != ea))
                    {
                        return false;
                    }
                    result.references.push_back({ref.from, ref.to, incoming,
                        ref.code, ref.user, ref.type});
                    return true;
                };
                if (!xrefs(ea, incoming, visit))
                {
                    return std::unexpected(work_limit);
                }
            }
        }
        result.items.push_back(std::move(captured));
    }
    if (!idle())
    {
        return std::unexpected(analysis_busy);
    }
    std::sort(result.references.begin(), result.references.end());
    return result;
}
}
