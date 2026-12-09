#pragma once

#include "owner_metadata.hpp"
#include <tuple>

namespace ee_ida
{
inline constexpr std::size_t max_snapshot_words = 65536;
inline constexpr std::size_t max_snapshot_xrefs = 262144;
inline constexpr std::size_t max_snapshot_text = 16u * 1024u * 1024u;

struct s_snapshot_word
{
    std::uint64_t ea = 0, item_head = 0, item_size = 0;
    std::array<std::optional<std::uint8_t>, 4> bytes{};
    std::array<std::optional<std::uint64_t>, 4> offsets{};
    std::array<std::uint64_t, 4> flags{}, owners{}, chunks{};
    std::optional<s_idb_range> segment;
    unsigned permissions = 0;
    std::string name, comment, repeatable, type, fields, field_comments;
    bool typed = false, code_word = false, executable = false;
    bool operator==(const s_snapshot_word&) const = default;
};

struct s_snapshot_entry
{
    std::array<std::uint64_t, 7> properties{};
    std::string name, comment, repeatable;
    bool operator==(const s_snapshot_entry&) const = default;
};

struct s_snapshot_reference
{
    std::uint64_t from = 0, to = 0;
    bool incoming = false, code = false, user = false;
    unsigned type = 0;
    auto operator<=>(const s_snapshot_reference&) const = default;
};

struct s_reconstruction_snapshot
{
    std::uint64_t owner = 0, input_size = 0;
    t_digest digest{};
    s_snapshot_entry entry;
    std::vector<s_observed_chunk> chunks;
    std::vector<s_snapshot_word> words;
    std::vector<s_snapshot_reference> references;
    bool operator==(const s_reconstruction_snapshot&) const = default;
};

enum class e_snapshot_error { analysis_busy, unavailable, work_limit };
enum class e_snapshot_change { unchanged, identity, chunks, entry, words, references };

inline e_snapshot_change compare_snapshots(const s_reconstruction_snapshot& before,
    const s_reconstruction_snapshot& after)
{
    using enum e_snapshot_change;
    if (before.owner != after.owner || before.input_size != after.input_size ||
        before.digest != after.digest)
    {
        return identity;
    }
    if (before.chunks != after.chunks)
    {
        return chunks;
    }
    if (before.entry != after.entry)
    {
        return entry;
    }
    if (before.words != after.words)
    {
        return words;
    }
    if (before.references != after.references)
    {
        return references;
    }
    return unchanged;
}

// Compare exact captured observations, not counts or fingerprints.
// Word-start names/types/comments/xrefs are scoped, not a full IDB export.
template<typename t_word, typename t_xrefs, typename t_idle>
std::expected<s_reconstruction_snapshot, e_snapshot_error> capture_snapshot(
    const s_owner_coverage& coverage, s_reconstruction_snapshot result,
    t_word word, t_xrefs xrefs, t_idle idle,
    std::size_t word_limit = max_snapshot_words,
    std::size_t xref_limit = max_snapshot_xrefs,
    std::size_t text_limit = max_snapshot_text)
{
    using enum e_snapshot_error;
    if (!idle())
    {
        return std::unexpected(analysis_busy);
    }
    if (!result.chunks.empty() || !result.words.empty() || !result.references.empty() ||
        coverage.bytes / 4u > std::min(word_limit, max_snapshot_words))
    {
        return std::unexpected(work_limit);
    }
    xref_limit = std::min(xref_limit, max_snapshot_xrefs);
    text_limit = std::min(text_limit, max_snapshot_text);
    const auto charge = [&](const std::string& value)
    {
        if (value.size() > text_limit)
        {
            return false;
        }
        text_limit -= value.size();
        return true;
    };
    if (!charge(result.entry.name) || !charge(result.entry.comment) ||
        !charge(result.entry.repeatable))
    {
        return std::unexpected(work_limit);
    }
    result.words.reserve(static_cast<std::size_t>(coverage.bytes / 4u));
    for (const auto& chunk : coverage.chunks)
    {
        result.chunks.push_back(chunk.chunk);
        for (auto ea = chunk.chunk.range.begin; ea < chunk.chunk.range.end; ea += 4u)
        {
            auto state = word(ea);
            if (!state || state->ea != ea)
            {
                return std::unexpected(unavailable);
            }
            if (!charge(state->name) || !charge(state->comment) || !charge(state->repeatable) ||
                !charge(state->type) || !charge(state->fields) || !charge(state->field_comments))
            {
                return std::unexpected(work_limit);
            }
            result.words.push_back(std::move(*state));
            for (const bool incoming : {true, false})
            {
                const auto visit = [&](const s_metadata_xref& ref)
                {
                    if (result.references.size() >= xref_limit ||
                        (incoming ? ref.to != ea : ref.from != ea))
                    {
                        return false;
                    }
                    result.references.push_back({ref.from, ref.to, incoming, ref.code, ref.user, ref.type});
                    return true;
                };
                if (!xrefs(ea, incoming, visit))
                {
                    return std::unexpected(work_limit);
                }
            }
        }
    }
    if (!idle())
    {
        return std::unexpected(analysis_busy);
    }
    std::sort(result.references.begin(), result.references.end());
    return result;
}
}
