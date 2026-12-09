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

enum class e_preservation_refusal
{
    function_flags, frame, color, type, interior_metadata
};

struct s_preservation_refusal
{
    e_preservation_refusal reason;
    std::uint64_t ea;
};

inline const char* preservation_refusal_name(e_preservation_refusal reason)
{
    using enum e_preservation_refusal;
    switch (reason)
    {
    case function_flags: return "unsupported function flags";
    case frame: return "existing frame or stack metadata";
    case color: return "non-default function color";
    case type: return "existing type information";
    case interior_metadata: return "metadata or reference at a non-word-start byte";
    }
    return "unknown";
}

template<typename t_interior>
std::optional<s_preservation_refusal> inspect_preservation_policy(
    const s_reconstruction_snapshot& snapshot, std::uint64_t allowed_flags,
    std::uint64_t absent_frame, std::uint64_t default_color, t_interior has_interior_metadata,
    bool separate_data_scope = false)
{
    using enum e_preservation_refusal;
    const auto& props = snapshot.entry.properties;
    if ((props[0] & ~allowed_flags) != 0)
    {
        return s_preservation_refusal{function_flags, snapshot.owner};
    }
    if (props[1] != absent_frame || props[2] != 0 || props[3] != 0 ||
        props[4] != 0 || props[5] != 0)
    {
        return s_preservation_refusal{frame, snapshot.owner};
    }
    if (props[6] != default_color)
    {
        return s_preservation_refusal{color, snapshot.owner};
    }
    for (const auto& state : snapshot.words)
    {
        if (state.typed)
        {
            return s_preservation_refusal{type, state.ea};
        }
        // Multi-chunk callers separately verify every byte of the fixed data scope.
        if (separate_data_scope && !state.code_word)
        {
            continue;
        }
        for (unsigned i = 1; i < 4u; ++i)
        {
            if (has_interior_metadata(state.ea + i))
            {
                return s_preservation_refusal{interior_metadata, state.ea + i};
            }
        }
    }
    return std::nullopt;
}

inline bool preserved_entry(const s_snapshot_entry& before, const s_snapshot_entry& after,
    std::uint64_t analysis_flags)
{
    return (before.properties[0] & ~analysis_flags) == (after.properties[0] & ~analysis_flags) &&
        std::equal(before.properties.begin() + 1, before.properties.end(), after.properties.begin() + 1) &&
        before.name == after.name && before.comment == after.comment &&
        before.repeatable == after.repeatable;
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
