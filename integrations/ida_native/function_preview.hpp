#pragma once

#include "flow_browser.hpp"

#include <map>

namespace ee_ida
{
enum class e_preview_error
{
    not_retained, weak_evidence, relationship_unavailable, shared_or_thunk,
    incomplete_flow, unsupported_exit, noncontiguous, other_entry,
    unmapped_or_changed, existing_function_or_chunk, not_code, different_segment
};

inline const char* preview_error_name(e_preview_error error)
{
    using enum e_preview_error;
    switch (error)
    {
    case not_retained: return "candidate is not retained";
    case weak_evidence: return "no ELF entry, symbol, direct call or frame evidence";
    case relationship_unavailable: return "complete relationship evidence unavailable";
    case shared_or_thunk: return "shared membership, related entry or thunk";
    case incomplete_flow: return "missing, stopped or complex flow";
    case unsupported_exit: return "unsupported indirect exit or no exact JR RA";
    case noncontiguous: return "walk does not form one contiguous interval";
    case other_entry: return "another retained entry lies inside interval";
    case unmapped_or_changed: return "word not mapped consistently or has changed";
    case existing_function_or_chunk: return "existing function or chunk overlaps";
    case not_code: return "word is not an existing four-byte code item";
    case different_segment: return "interval crosses executable segment bounds";
    }
    return "unknown";
}

struct s_function_preview
{
    std::uint32_t entry = 0;
    std::uint64_t end = 0; // exclusive linked end, widened before arithmetic
    std::vector<s_candidate> words;
};

inline std::expected<s_function_preview, e_preview_error> preview_function(
    const s_candidate& selected, const s_scan& scan, const s_flow_report& report)
{
    using enum e_preview_error;
    using namespace analysis;
    const auto& evidence = selected.evidence;
    if (evidence.disposition != e_entry_disposition::retain_candidate)
    {
        return std::unexpected(not_retained);
    }
    if (evidence.elf_entries == 0 && evidence.symbols == 0 &&
        evidence.calls == 0 && evidence.frames == 0)
    {
        return std::unexpected(weak_evidence);
    }
    if (!report.relationships_requested || report.relationship_error || !report.relationship ||
        report.relationship_unobserved != 0 ||
        report.relationship->entry != evidence.address || report.relationship->node_limited)
    {
        return std::unexpected(relationship_unavailable);
    }
    const auto& walk = *report.relationship;
    if (walk.shared_ordinary || walk.shared_delays || walk.thunk_transfer ||
        !report.related_entries.empty())
    {
        return std::unexpected(shared_or_thunk);
    }
    std::map<std::uint32_t, s_candidate> words;
    std::set<std::uint32_t> ordinary, delays;
    bool exact_return = false;
    for (const auto& row : report.rows)
    {
        const auto& record = row.candidate.evidence;
        if (!record.first_word || !record.file_offset)
        {
            return std::unexpected(incomplete_flow);
        }
        if (row.parent)
        {
            if (!row.accepted_delay || !delays.insert(record.address).second)
            {
                return std::unexpected(shared_or_thunk);
            }
        }
        else
        {
            if (!ordinary.insert(record.address).second)
            {
                return std::unexpected(shared_or_thunk);
            }
            using enum e_ee_boundary;
            if (row.boundary_kind == indirect)
            {
                if (*record.first_word != 0x03e00008u)
                {
                    return std::unexpected(unsupported_exit);
                }
                exact_return = true;
            }
            else if (row.boundary_kind != linear && row.boundary_kind != transfer)
            {
                return std::unexpected(incomplete_flow);
            }
        }
        if (!words.emplace(record.address, row.candidate).second)
        {
            return std::unexpected(shared_or_thunk);
        }
    }
    if (!exact_return)
    {
        return std::unexpected(unsupported_exit);
    }
    if (words.empty() || words.begin()->first != evidence.address ||
        ordinary.size() != walk.ordinary || delays.size() != walk.delays)
    {
        return std::unexpected(noncontiguous);
    }
    s_function_preview result{};
    result.entry = evidence.address;
    result.end = result.entry;
    for (const auto& [pc, word] : words)
    {
        if (pc != result.end)
        {
            return std::unexpected(noncontiguous);
        }
        result.words.push_back(word);
        result.end += 4u;
    }
    for (const auto& row : scan.rows)
    {
        if (row.evidence.disposition == e_entry_disposition::retain_candidate &&
            row.evidence.address > result.entry && row.evidence.address < result.end)
        {
            return std::unexpected(other_entry);
        }
    }
    return result;
}

struct s_word_state
{
    std::optional<std::uint64_t> ea;
    bool occupied = false;
    bool code_word = false;
    std::optional<std::uint64_t> executable_segment;
};

struct s_idb_range
{
    std::uint64_t begin, end; // half open
    bool operator==(const s_idb_range&) const = default;
};

// Query current database state for every word. This is deliberately not an
// instruction creation or ownership inference API.
template<typename t_observe>
std::expected<s_idb_range, e_preview_error> verify_preview(
    const s_function_preview& preview, t_observe observe)
{
    using enum e_preview_error;
    if (preview.words.empty())
    {
        return std::unexpected(noncontiguous);
    }
    std::optional<std::uint64_t> begin, segment;
    std::uint64_t next = 0;
    for (const auto& word : preview.words)
    {
        const auto state = observe(word);
        if (!state.ea || *state.ea > UINT64_MAX - 4u)
        {
            return std::unexpected(unmapped_or_changed);
        }
        if (state.occupied)
        {
            return std::unexpected(existing_function_or_chunk);
        }
        if (!state.code_word)
        {
            return std::unexpected(not_code);
        }
        if (!state.executable_segment)
        {
            return std::unexpected(different_segment);
        }
        if (!begin)
        {
            begin = state.ea;
            segment = state.executable_segment;
            next = *begin;
        }
        if (*state.ea != next)
        {
            return std::unexpected(noncontiguous);
        }
        if (segment != state.executable_segment)
        {
            return std::unexpected(different_segment);
        }
        next += 4u;
    }
    return s_idb_range{*begin, next};
}
}
