#pragma once

#include "flow_browser.hpp"

#include <algorithm>
#include <map>

namespace ee_ida
{
struct s_owner_group
{
    std::uint64_t owner = 0;
    std::vector<std::size_t> members;
    std::size_t entry = 0, interior = 0, corroborated_interior = 0;
};

struct s_boundary_inventory
{
    std::vector<s_owner_group> groups;
    std::size_t retained = 0, unverified = 0, unowned = 0, chunk_only = 0;
    std::size_t owned = 0, interior = 0, excluded = 0;
};

inline bool corroborated_entry(const s_candidate& candidate)
{
    const auto& evidence = candidate.evidence;
    return evidence.elf_entries != 0 || evidence.symbols != 0 ||
        evidence.calls != 0 || evidence.frames != 0;
}

// Observed IDB ownership, not a partition of the executable.
// get_func_start may report one owner of a shared tail.
template<typename t_observe>
std::expected<s_boundary_inventory, analysis::e_discovery_error> inspect_boundaries(
    const s_scan& scan, t_observe observe, std::size_t limit = max_candidates)
{
    if (scan.rows.size() > limit)
    {
        return std::unexpected(analysis::e_discovery_error::work_limit);
    }
    s_boundary_inventory result{};
    std::map<std::uint64_t, s_owner_group> groups;
    for (std::size_t i = 0; i < scan.rows.size(); ++i)
    {
        const auto& candidate = scan.rows[i];
        if (candidate.evidence.disposition != analysis::e_entry_disposition::retain_candidate)
        {
            ++result.excluded;
            continue;
        }
        ++result.retained;
        const auto db = observe(candidate);
        if (!db.ea)
        {
            ++result.unverified;
        }
        else if (!db.function)
        {
            if (db.chunk)
            {
                ++result.chunk_only;
            }
            else
            {
                ++result.unowned;
            }
        }
        else
        {
            ++result.owned;
            auto& group = groups[*db.function];
            group.owner = *db.function;
            group.members.push_back(i);
            if (*db.ea == *db.function)
            {
                ++group.entry;
            }
            else
            {
                ++group.interior;
                ++result.interior;
                group.corroborated_interior += corroborated_entry(candidate) ? 1u : 0u;
            }
        }
    }
    for (auto& item : groups)
    {
        if (item.second.interior != 0)
        {
            result.groups.push_back(std::move(item.second));
        }
    }
    std::sort(result.groups.begin(), result.groups.end(),
        [](const s_owner_group& left, const s_owner_group& right)
        {
            if (left.corroborated_interior != right.corroborated_interior)
            {
                return left.corroborated_interior > right.corroborated_interior;
            }
            if (left.interior != right.interior)
            {
                return left.interior > right.interior;
            }
            return left.owner < right.owner;
        });
    return result;
}

struct s_walk_ownership
{
    std::size_t same_owner = 0, other_owner = 0, unowned = 0, chunk_only = 0;
    std::size_t unverified = 0, non_code = 0, delay_observations = 0;
};

template<typename t_observe>
s_walk_ownership inspect_walk_ownership(const s_flow_report& flow,
    std::uint64_t owner, t_observe observe)
{
    s_walk_ownership result{};
    std::set<std::uint32_t> seen;
    for (const auto& row : flow.rows)
    {
        if (row.parent && !row.accepted_delay)
        {
            ++result.delay_observations;
            continue;
        }
        if (!seen.insert(row.candidate.evidence.address).second)
        {
            continue;
        }
        const auto db = observe(row.candidate);
        if (!db.ea)
        {
            ++result.unverified;
            continue;
        }
        result.non_code += db.item != e_database_item::code ? 1u : 0u;
        if (db.function)
        {
            if (*db.function == owner)
            {
                ++result.same_owner;
            }
            else
            {
                ++result.other_owner;
            }
        }
        else if (db.chunk)
        {
            ++result.chunk_only;
        }
        else
        {
            ++result.unowned;
        }
    }
    return result;
}
}
