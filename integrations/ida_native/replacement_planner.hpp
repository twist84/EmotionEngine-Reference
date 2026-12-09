#pragma once

#include "boundary_browser.hpp"
#include "function_preview.hpp"

namespace ee_ida
{
inline constexpr std::size_t max_plan_candidates = 512;
inline constexpr std::size_t max_plan_rows = 262144;
inline constexpr std::size_t max_plan_mapping_work = 32000000;

struct s_walk_member
{
    std::uint32_t pc = 0;
    bool ordinary = false, delay = false;
    std::optional<std::uint64_t> mapped;
    bool operator==(const s_walk_member&) const = default;
};

struct s_walk_word_ownership
{
    std::uint32_t pc = 0;
    std::optional<std::uint64_t> mapped, primary, chunk;
    e_database_item item = e_database_item::unknown;
    bool complete = false;
    std::vector<std::uint64_t> parents;
    bool operator==(const s_walk_word_ownership&) const = default;
};

struct s_replacement_range
{
    std::uint32_t entry = 0;
    std::optional<std::uint64_t> idb_entry;
    std::vector<s_idb_range> linked_ranges, mapped_ranges;
    std::set<std::uint64_t> observed_chunks;
    std::vector<std::uint32_t> members;
    std::vector<s_walk_member> member_observations;
    std::vector<s_walk_control> control;
    std::vector<s_walk_word_ownership> ownership;
    std::size_t ordinary = 0, delays = 0, rejected_delays = 0;
    std::size_t incomplete = 0, indirect_exits = 0, unverified = 0;
    std::size_t non_code = 0, data = 0, other_owner = 0, outside_chunk = 0;
    std::size_t overlap = 0, ordinary_delay_aliases = 0;
    std::size_t shared_words = 0, unknown_owners = 0, other_entries = 0, corroborated_other_entries = 0;
    bool corroborated = false, exact_return = false, changed_owner = false;
    bool affine_mapping = true;
    std::optional<analysis::e_ee_flow_error> walk_error;
    bool operator==(const s_replacement_range&) const = default;
};

struct s_replacement_plan
{
    std::uint64_t owner = 0;
    s_idb_range entry_chunk{};
    std::vector<s_replacement_range> candidates;
    std::size_t observed_rows = 0, covered_bytes = 0, code_bytes = 0;
    std::size_t uncovered_bytes = 0, overlapping_words = 0;
    std::vector<s_idb_range> uncovered_ranges;
    bool operator==(const s_replacement_plan&) const = default;
};

inline bool provisional_contiguous(const s_replacement_range& row)
{
    return !row.walk_error && !row.changed_owner && row.corroborated &&
        row.exact_return && row.affine_mapping && row.linked_ranges.size() == 1 &&
        row.linked_ranges.front().begin == row.entry &&
        row.incomplete == 0 && row.indirect_exits == 0 &&
        row.rejected_delays == 0 && row.unverified == 0 &&
        row.non_code == 0 && row.other_owner == 0 &&
        row.outside_chunk == 0 && row.overlap == 0 && row.ordinary_delay_aliases == 0 &&
        row.shared_words == 0 && row.unknown_owners == 0 && row.other_entries == 0;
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
        scan.rows.size() > max_candidates ||
        group.members.size() > std::min(candidate_limit, max_plan_candidates))
    {
        return std::unexpected(analysis::e_discovery_error::work_limit);
    }
    row_limit = std::min(row_limit, max_plan_rows);
    s_replacement_plan result{};
    result.owner = group.owner;
    result.entry_chunk = chunk;
    std::map<std::uint32_t, std::size_t> uses;
    std::size_t ownership_parent_count = 0;
    std::set<std::uint64_t> covered, code;
    std::set<std::size_t> visited;
    std::map<std::uint32_t, bool> retained_entries;
    for (const auto& candidate : scan.rows)
    {
        if (candidate.evidence.disposition == analysis::e_entry_disposition::retain_candidate)
        {
            auto& corroborated = retained_entries[candidate.evidence.address];
            corroborated = corroborated || corroborated_entry(candidate);
        }
    }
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
        const auto entry_state = boundary_observation(observe(candidate));
        row.idb_entry = entry_state.ea;
        row.changed_owner = !row.idb_entry || !belongs_to(entry_state, group.owner) ||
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
        if (report->control.size() > report->rows.size() ||
            std::any_of(report->control.begin(), report->control.end(),
                [](const auto& node) { return node.successors.size() > 3u; }))
        {
            return std::unexpected(analysis::e_discovery_error::work_limit);
        }
        row.control = report->control;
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
        std::set<std::uint64_t> mapped_words;
        row.ordinary = ordinary.size();
        row.delays = delays.size();
        if (!ordinary.contains(row.entry))
        {
            ++row.incomplete;
        }
        for (const auto& [pc, word] : members)
        {
            row.members.push_back(pc);
            row.member_observations.push_back({pc, ordinary.contains(pc), delays.contains(pc), {}});
            ++uses[pc];
            const auto other = retained_entries.find(pc);
            if (pc != row.entry && other != retained_entries.end())
            {
                ++row.other_entries;
                row.corroborated_other_entries += other->second ? 1u : 0u;
            }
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
            const auto db = boundary_observation(observe(*word));
            s_walk_word_ownership ownership{};
            ownership.pc = pc;
            ownership.mapped = db.ea;
            ownership.primary = db.function;
            ownership.chunk = db.chunk;
            ownership.item = db.item;
            ownership.complete = db.ea.has_value() && db.complete;
            const auto parent_count = db.parents.empty() && db.function ? std::size_t{1} : db.parents.size();
            if (parent_count > max_owner_memberships - ownership_parent_count)
            {
                return std::unexpected(analysis::e_discovery_error::work_limit);
            }
            ownership_parent_count += parent_count;
            ownership.parents.assign(db.parents.begin(), db.parents.end());
            if (ownership.parents.empty() && db.function)
            {
                ownership.parents.push_back(*db.function);
            }
            row.ownership.push_back(std::move(ownership));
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
            row.member_observations.back().mapped = *db.ea;
            mapped_words.insert(*db.ea);
            if (db.chunk)
            {
                row.observed_chunks.insert(*db.chunk);
            }
            row.non_code += db.item != e_database_item::code ? 1u : 0u;
            row.data += db.item == e_database_item::data ? 1u : 0u;
            row.shared_words += db.parents.size() > 1 ? 1u : 0u;
            row.unknown_owners += db.complete ? 0u : 1u;
            row.other_owner += belongs_to(db, group.owner) ? 0u : 1u;
            if (*db.ea < chunk.begin || *db.ea + 4u > chunk.end)
            {
                ++row.outside_chunk;
                continue;
            }
            covered.insert(*db.ea);
            if (db.item == e_database_item::code && belongs_to(db, group.owner))
            {
                code.insert(*db.ea);
            }
        }
        for (const auto ea : mapped_words)
        {
            if (!row.mapped_ranges.empty() && row.mapped_ranges.back().end == ea)
            {
                row.mapped_ranges.back().end = ea + 4u;
            }
            else
            {
                row.mapped_ranges.push_back({ea, ea + 4u});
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
    auto next = chunk.begin;
    for (const auto ea : covered)
    {
        if (ea > next)
        {
            result.uncovered_ranges.push_back({next, ea});
        }
        next = ea + 4u;
    }
    if (next < chunk.end)
    {
        result.uncovered_ranges.push_back({next, chunk.end});
    }
    result.covered_bytes = covered.size() * 4u;
    result.code_bytes = code.size() * 4u;
    result.uncovered_bytes = static_cast<std::size_t>(chunk.end - chunk.begin) - result.covered_bytes;
    return result;
}

inline constexpr std::size_t max_gap_words = 1048576;

struct s_gap_classification
{
    std::size_t code = 0, data = 0, tail = 0, unknown = 0, unloaded = 0;
    std::size_t unexamined = 0;
};

// Classification of aligned IDB word starts, not a claim about all four
// bytes, ELF identity or architectural ownership. The uncovered range union
// remains available even when the optional classification cap is reached.
template<typename t_classify>
s_gap_classification classify_gaps(const s_replacement_plan& plan, t_classify classify,
    std::size_t limit = max_gap_words)
{
    s_gap_classification result{};
    limit = std::min(limit, max_gap_words);
    std::size_t examined = 0;
    for (const auto& range : plan.uncovered_ranges)
    {
        for (auto ea = range.begin; ea < range.end && examined < limit; ea += 4u)
        {
            ++examined;
            const auto item = classify(ea);
            if (!item)
            {
                ++result.unloaded;
            }
            else
            {
                switch (*item)
                {
                case e_database_item::code: ++result.code; break;
                case e_database_item::data: ++result.data; break;
                case e_database_item::tail: ++result.tail; break;
                case e_database_item::unknown: ++result.unknown; break;
                }
            }
        }
        if (examined == limit)
        {
            break;
        }
    }
    result.unexamined = plan.uncovered_bytes / 4u - examined;
    return result;
}
}
