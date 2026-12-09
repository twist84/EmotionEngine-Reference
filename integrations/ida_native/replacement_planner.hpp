#pragma once

#include "boundary_browser.hpp"
#include "function_preview.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_plan_candidates = 512;
inline constexpr std::size_t max_plan_rows = 262144;
inline constexpr std::size_t max_plan_mapping_work = 32000000;

struct s_replacement_range
{
    std::uint32_t entry = 0;
    std::optional<std::uint64_t> idb_entry;
    std::vector<s_idb_range> linked_ranges;
    std::vector<std::uint32_t> members;
    std::size_t ordinary = 0, delays = 0, rejected_delays = 0;
    std::size_t incomplete = 0, indirect_exits = 0, unverified = 0;
    std::size_t non_code = 0, data = 0, other_owner = 0, outside_chunk = 0;
    std::size_t overlap = 0, ordinary_delay_aliases = 0;
    bool corroborated = false, exact_return = false, changed_owner = false;
    bool affine_mapping = true;
    std::optional<analysis::e_ee_flow_error> walk_error;
};

struct s_replacement_plan
{
    std::uint64_t owner = 0;
    s_idb_range entry_chunk{};
    std::vector<s_replacement_range> candidates;
    std::size_t observed_rows = 0, covered_bytes = 0, code_bytes = 0;
    std::size_t uncovered_bytes = 0, overlapping_words = 0;
};

inline bool provisional_contiguous(const s_replacement_range& row)
{
    return !row.walk_error && !row.changed_owner && row.corroborated &&
        row.exact_return && row.affine_mapping && row.linked_ranges.size() == 1 &&
        row.linked_ranges.front().begin == row.entry &&
        row.incomplete == 0 && row.indirect_exits == 0 &&
        row.rejected_delays == 0 && row.unverified == 0 &&
        row.non_code == 0 && row.other_owner == 0 &&
        row.outside_chunk == 0 && row.overlap == 0 && row.ordinary_delay_aliases == 0;
}

// Entry chunk only, not total multi-chunk function size. No mutation eligibility.
template<typename t_walk, typename t_observe>
std::expected<s_replacement_plan, analysis::e_discovery_error> plan_replacements(
    const s_scan& scan, const s_owner_group& group, s_idb_range chunk,
    t_walk walk, t_observe observe, std::size_t candidate_limit = max_plan_candidates,
    std::size_t row_limit = max_plan_rows)
{
    using enum analysis::e_ee_boundary;
    if (chunk.begin != group.owner || chunk.end <= chunk.begin ||
        (chunk.begin & 3u) != 0 || (chunk.end & 3u) != 0 ||
        chunk.end - chunk.begin > max_file_bytes ||
        group.members.size() > std::min(candidate_limit, max_plan_candidates))
    {
        return std::unexpected(analysis::e_discovery_error::work_limit);
    }
    row_limit = std::min(row_limit, max_plan_rows);
    s_replacement_plan result{};
    result.owner = group.owner;
    result.entry_chunk = chunk;
    std::map<std::uint32_t, std::size_t> uses;
    std::set<std::uint64_t> covered, code;
    std::set<std::size_t> visited;
    for (const auto index : group.members)
    {
        if (index >= scan.rows.size() || !visited.insert(index).second)
        {
            return std::unexpected(analysis::e_discovery_error::work_limit);
        }
        const auto& candidate = scan.rows[index];
        s_replacement_range row{};
        row.entry = candidate.evidence.address;
        row.corroborated = corroborated_entry(candidate);
        const auto entry_state = observe(candidate);
        row.idb_entry = entry_state.ea;
        row.changed_owner = !row.idb_entry || entry_state.function != group.owner ||
            candidate.evidence.disposition != analysis::e_entry_disposition::retain_candidate;
        if (row.changed_owner)
        {
            result.candidates.push_back(std::move(row));
            continue;
        }
        const auto report = walk(row.entry);
        if (!report)
        {
            row.walk_error = report.error();
            result.candidates.push_back(std::move(row));
            continue;
        }
        if (report->rows.size() > row_limit - result.observed_rows)
        {
            return std::unexpected(analysis::e_discovery_error::work_limit);
        }
        result.observed_rows += report->rows.size();
        std::set<std::uint32_t> ordinary, delays;
        std::map<std::uint32_t, const s_candidate*> members;
        for (const auto& word : report->rows)
        {
            const auto& evidence = word.candidate.evidence;
            if (word.parent && !word.accepted_delay)
            {
                ++row.rejected_delays;
                continue;
            }
            if (!word.parent)
            {
                if (word.boundary_kind == indirect)
                {
                    if (evidence.first_word == 0x03e00008u)
                    {
                        row.exact_return = true;
                    }
                    else
                    {
                        ++row.indirect_exits;
                    }
                }
                else if (word.boundary_kind != linear && word.boundary_kind != transfer)
                {
                    ++row.incomplete;
                }
            }
            if (!evidence.first_word || !evidence.file_offset || (evidence.address & 3u) != 0)
            {
                ++row.incomplete;
                ++row.unverified;
                continue;
            }
            (word.parent ? delays : ordinary).insert(evidence.address);
            members.try_emplace(evidence.address, &word.candidate);
        }
        row.ordinary = ordinary.size();
        row.delays = delays.size();
        if (!ordinary.contains(row.entry))
        {
            ++row.incomplete;
        }
        for (const auto& [pc, word] : members)
        {
            row.members.push_back(pc);
            ++uses[pc];
            row.ordinary_delay_aliases += ordinary.contains(pc) && delays.contains(pc) ? 1u : 0u;
            const auto end = std::uint64_t{pc} + 4u;
            if (!row.linked_ranges.empty() && row.linked_ranges.back().end == pc)
            {
                row.linked_ranges.back().end = end;
            }
            else
            {
                row.linked_ranges.push_back({pc, end});
            }
            const auto db = observe(*word);
            if (!db.ea || *db.ea > UINT64_MAX - 4u || (*db.ea & 3u) != 0)
            {
                ++row.unverified;
                continue;
            }
            if (pc < row.entry || *db.ea < *row.idb_entry ||
                *db.ea - *row.idb_entry != std::uint64_t{pc} - row.entry)
            {
                row.affine_mapping = false;
            }
            row.non_code += db.item != e_database_item::code ? 1u : 0u;
            row.data += db.item == e_database_item::data ? 1u : 0u;
            row.other_owner += db.function != group.owner ? 1u : 0u;
            if (*db.ea < chunk.begin || *db.ea + 4u > chunk.end)
            {
                ++row.outside_chunk;
                continue;
            }
            covered.insert(*db.ea);
            if (db.item == e_database_item::code && db.function == group.owner)
            {
                code.insert(*db.ea);
            }
        }
        result.candidates.push_back(std::move(row));
    }
    for (const auto& item : uses)
    {
        result.overlapping_words += item.second > 1 ? 1u : 0u;
    }
    for (auto& row : result.candidates)
    {
        for (const auto pc : row.members)
        {
            row.overlap += uses.at(pc) > 1 ? 1u : 0u;
        }
    }
    result.covered_bytes = covered.size() * 4u;
    result.code_bytes = code.size() * 4u;
    result.uncovered_bytes = static_cast<std::size_t>(chunk.end - chunk.begin) - result.covered_bytes;
    return result;
}
}
