#pragma once

#include "chunk_inventory.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_metadata_words = 262144;
inline constexpr std::size_t max_metadata_xrefs = 1048576;
inline constexpr std::size_t max_metadata_samples = 64;

struct s_word_metadata
{
    bool loaded = false, code_word = false, executable = false;
    bool user_name = false, typed = false, comment = false;
};

struct s_metadata_xref
{
    std::uint64_t from = 0, to = 0;
    bool code = false, user = false;
    unsigned type = 0;
};

struct s_owner_metadata
{
    bool analysis_idle = false, xrefs_complete = true;
    std::size_t examined = 0, unexamined = 0, unloaded = 0;
    std::size_t non_code = 0, non_executable = 0, names = 0, types = 0, comments = 0;
    std::size_t incoming = 0, outgoing = 0, external_incoming = 0, external_outgoing = 0;
    std::size_t incoming_data = 0, outgoing_data = 0, user_xrefs = 0, xref_visits = 0;
    std::vector<std::uint64_t> metadata_samples;
};

inline bool contains_owner_address(const s_owner_coverage& coverage, std::uint64_t ea)
{
    const auto found = std::upper_bound(coverage.chunks.begin(), coverage.chunks.end(), ea,
        [](std::uint64_t address, const s_chunk_coverage& chunk)
        {
            return address < chunk.chunk.range.begin;
        });
    return found != coverage.chunks.begin() && ea < std::prev(found)->chunk.range.end;
}

// Word starts only. Each direction is counted separately; internal edges may
// appear in both counts. The enumeration callback returns false on refusal
// or exhaustion, and must stop immediately when the visitor returns false.
template<typename t_word, typename t_xrefs>
s_owner_metadata inspect_owner_metadata(const s_owner_coverage& coverage,
    bool analysis_idle, t_word word, t_xrefs xrefs,
    std::size_t word_limit = max_metadata_words, std::size_t xref_limit = max_metadata_xrefs)
{
    s_owner_metadata result{};
    result.analysis_idle = analysis_idle;
    word_limit = std::min(word_limit, max_metadata_words);
    xref_limit = std::min(xref_limit, max_metadata_xrefs);
    for (const auto& chunk : coverage.chunks)
    {
        for (auto ea = chunk.chunk.range.begin;
            ea < chunk.chunk.range.end && result.examined < word_limit; ea += 4u)
        {
            ++result.examined;
            const auto state = word(ea);
            result.unloaded += state.loaded ? 0u : 1u;
            result.non_code += state.code_word ? 0u : 1u;
            result.non_executable += state.executable ? 0u : 1u;
            result.names += state.user_name ? 1u : 0u;
            result.types += state.typed ? 1u : 0u;
            result.comments += state.comment ? 1u : 0u;
            if ((state.user_name || state.typed || state.comment) &&
                result.metadata_samples.size() < max_metadata_samples)
            {
                result.metadata_samples.push_back(ea);
            }
            if (!result.xrefs_complete)
            {
                continue;
            }
            for (const bool incoming : {true, false})
            {
                const auto visit = [&](const s_metadata_xref& ref)
                {
                    if (result.xref_visits >= xref_limit ||
                        (incoming ? ref.to != ea : ref.from != ea))
                    {
                        return false;
                    }
                    ++result.xref_visits;
                    result.user_xrefs += ref.user ? 1u : 0u;
                    if (incoming)
                    {
                        ++result.incoming;
                        result.incoming_data += ref.code ? 0u : 1u;
                        result.external_incoming += contains_owner_address(coverage, ref.from) ? 0u : 1u;
                    }
                    else
                    {
                        ++result.outgoing;
                        result.outgoing_data += ref.code ? 0u : 1u;
                        result.external_outgoing += contains_owner_address(coverage, ref.to) ? 0u : 1u;
                    }
                    return true;
                };
                if (!xrefs(ea, incoming, visit))
                {
                    result.xrefs_complete = false;
                    break;
                }
            }
        }
        if (result.examined == word_limit)
        {
            break;
        }
    }
    result.unexamined = static_cast<std::size_t>(coverage.bytes / 4u) - result.examined;
    return result;
}
}
