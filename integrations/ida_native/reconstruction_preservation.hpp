#pragma once

#include "reconstruction_snapshot.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_reconstruction_functions = 65536;

inline std::optional<std::vector<s_idb_range>> unrelated_entries(
    std::vector<s_idb_range> entries, s_idb_range original)
{
    if (entries.size() > max_reconstruction_functions || original.end <= original.begin)
    {
        return std::nullopt;
    }
    std::sort(entries.begin(), entries.end(),
        [](const auto& a, const auto& b) { return a.begin < b.begin; });
    std::vector<s_idb_range> result;
    std::optional<std::uint64_t> previous_end;
    for (const auto& range : entries)
    {
        if (range.end <= range.begin || (previous_end && range.begin < *previous_end))
        {
            return std::nullopt;
        }
        previous_end = range.end;
        if (range.begin >= original.begin && range.end <= original.end)
        {
            continue;
        }
        if (range.begin < original.end && original.begin < range.end)
        {
            return std::nullopt;
        }
        result.push_back(range);
    }
    return result;
}

// Capture every directional xref visit at aligned word starts, including
// ordinary flow, data and user references. Compare exact sorted records.
template<typename t_xrefs>
std::optional<std::vector<s_snapshot_reference>> capture_partition_references(
    s_idb_range range, t_xrefs xrefs, std::size_t limit = max_snapshot_xrefs)
{
    if (range.end <= range.begin || (range.begin & 3u) != 0 ||
        (range.end & 3u) != 0 || (range.end - range.begin) / 4u > max_snapshot_words)
    {
        return std::nullopt;
    }
    limit = std::min(limit, max_snapshot_xrefs);
    std::vector<s_snapshot_reference> result;
    for (auto ea = range.begin; ea < range.end; ea += 4u)
    {
        for (const bool incoming : {true, false})
        {
            const auto visit = [&](const s_metadata_xref& ref)
            {
                if (result.size() >= limit || (incoming ? ref.to != ea : ref.from != ea))
                {
                    return false;
                }
                result.push_back({ref.from, ref.to, incoming, ref.code, ref.user, ref.type});
                return true;
            };
            if (!xrefs(ea, incoming, visit))
            {
                return std::nullopt;
            }
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

inline bool preserved_word(const s_snapshot_word& old, const s_snapshot_word& now)
{
    return old.ea == now.ea && old.bytes == now.bytes && old.offsets == now.offsets &&
        old.item_head == now.item_head && old.item_size == now.item_size &&
        old.code_word == now.code_word && old.executable == now.executable &&
        old.segment == now.segment && old.permissions == now.permissions &&
        old.typed == now.typed && old.type == now.type && old.fields == now.fields &&
        old.field_comments == now.field_comments && old.comment == now.comment &&
        old.repeatable == now.repeatable && (old.name.empty() || old.name == now.name);
}
}
