#pragma once

#include "chunk_inventory.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_data_gap_bytes = 262144;
inline constexpr std::size_t max_data_gap_items = 4096;

struct s_data_gap_byte
{
    std::uint64_t head = 0, size = 0;
    std::optional<std::uint8_t> value;
    std::optional<std::uint64_t> offset, owner, chunk;
    bool data_head = false, data_member = false, original_match = false;
};

enum class e_data_gap_status
{
    observed_data, unavailable, invalid_extent, crosses_gap, inconsistent_item,
    mapping_mismatch, ownership_mismatch, shared_owner, work_limit
};

inline const char* data_gap_status_name(e_data_gap_status status)
{
    using enum e_data_gap_status;
    switch (status)
    {
    case observed_data: return "complete observed data item";
    case unavailable: return "unavailable byte/item observation";
    case invalid_extent: return "invalid or non-data item extent";
    case crosses_gap: return "item crosses uncovered interval";
    case inconsistent_item: return "inconsistent item membership";
    case mapping_mismatch: return "unverified original byte mapping";
    case ownership_mismatch: return "inconsistent existing chunk ownership";
    case shared_owner: return "existing shared chunk; review required";
    case work_limit: return "work limit";
    }
    return "unknown";
}

struct s_data_gap_item
{
    s_idb_range range{};
    e_data_gap_status status = e_data_gap_status::unavailable;
    std::optional<std::uint64_t> offset;
};

struct s_data_gap_report
{
    std::vector<s_data_gap_item> items;
    std::size_t examined_bytes = 0;
    bool complete = true;
};

// Inventory only: exact IDB item bounds, loaded bytes, original mapping and
// selected-owner observations. Never interpret bytes as instructions, and
// never authorize detachment. Cross-references and metadata are separate.
template<typename t_observe>
s_data_gap_report inspect_data_gap_items(const s_owner_coverage& coverage, t_observe observe,
    std::size_t byte_limit = max_data_gap_bytes, std::size_t item_limit = max_data_gap_items)
{
    using enum e_data_gap_status;
    byte_limit = std::min(byte_limit, max_data_gap_bytes);
    item_limit = std::min(item_limit, max_data_gap_items);
    s_data_gap_report result{};
    for (const auto& covered_chunk : coverage.chunks)
    {
        const auto& chunk = covered_chunk.chunk;
        for (const auto& gap : covered_chunk.gaps)
        {
            auto ea = gap.begin;
            while (ea < gap.end)
            {
                if (result.examined_bytes == byte_limit || result.items.size() == item_limit)
                {
                    result.complete = false;
                    return result;
                }
                ++result.examined_bytes;
                const auto first = observe(ea);
                s_data_gap_item item{{ea, ea + 1u}, unavailable, {}};
                if (first)
                {
                    if (first->head > ea || first->size == 0 ||
                        first->size > UINT64_MAX - first->head ||
                        first->head + first->size <= ea ||
                        !first->data_member)
                    {
                        item.status = invalid_extent;
                    }
                    else if (first->head != ea || first->size > gap.end - ea)
                    {
                        item.status = crosses_gap;
                        item.range.end = std::min(gap.end, first->head + first->size);
                    }
                    else if (!first->data_head)
                    {
                        item.status = inconsistent_item;
                    }
                    else
                    {
                        item.range.end = ea + first->size;
                        item.offset = first->offset;
                        item.status = observed_data;
                        if (first->size - 1u > byte_limit - result.examined_bytes)
                        {
                            item.status = work_limit;
                            result.items.push_back(item);
                            result.complete = false;
                            return result;
                        }
                        for (auto address = ea; address < item.range.end; ++address)
                        {
                            const auto state = address == ea ? first : observe(address);
                            if (address != ea)
                            {
                                ++result.examined_bytes;
                            }
                            if (!state || !state->value)
                            {
                                item.status = unavailable;
                                break;
                            }
                            if (!state->data_member || state->head != ea ||
                                state->size != first->size || state->data_head != (address == ea))
                            {
                                item.status = inconsistent_item;
                                break;
                            }
                            const auto delta = address - ea;
                            if (!item.offset || *item.offset > UINT64_MAX - delta ||
                                state->offset != *item.offset + delta || !state->original_match)
                            {
                                item.status = mapping_mismatch;
                                break;
                            }
                            if (!chunk.primary || state->owner != chunk.primary ||
                                state->chunk != chunk.range.begin)
                            {
                                item.status = ownership_mismatch;
                                break;
                            }
                        }
                        if (item.status == observed_data && chunk.owners.size() != 1u)
                        {
                            item.status = shared_owner;
                        }
                    }
                }
                // Refusal records describe an interval, not proof of every byte
                // in it. Only observed_data qualifies as a complete observation.
                result.items.push_back(item);
                ea = item.range.end;
            }
        }
    }
    return result;
}
}
