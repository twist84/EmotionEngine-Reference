#pragma once

#include "flow_browser.hpp"

#include <algorithm>
#include <map>

namespace ee_ida
{
// Parent spans are borrowed from a caller-owned stable chunk cache.
struct s_boundary_observation : s_database_observation
{
    std::span<const std::uint64_t> parents{};
    bool complete = true;
};

inline s_boundary_observation boundary_observation(s_database_observation db)
{
    return {db, {}, !db.function || db.chunk.has_value()};
}

inline s_boundary_observation boundary_observation(s_boundary_observation db)
{
    return db;
}

inline bool belongs_to(const s_boundary_observation& db, std::uint64_t owner)
{
    return db.complete && (db.parents.empty() ? db.function == owner :
        std::binary_search(db.parents.begin(), db.parents.end(), owner));
}

inline constexpr std::size_t max_owner_memberships = 262144;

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
    std::size_t memberships = 0, shared_entries = 0, unknown_owners = 0;
};

inline bool corroborated_entry(const s_candidate& candidate)
{
    const auto& evidence = candidate.evidence;
    return evidence.elf_entries != 0 || evidence.symbols != 0 ||
        evidence.calls != 0 || evidence.frames != 0;
}

// Observed IDB ownership, not a partition of the executable.
// All reported tail parents participate; primary-only observations remain explicit.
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
        const auto db = boundary_observation(observe(candidate));
        if (!db.ea)
        {
            ++result.unverified;
        }
        else if (!db.complete)
        {
            ++result.unknown_owners;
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
            const auto add = [&](std::uint64_t owner)
            {
                auto& group = groups[owner];
                group.owner = owner;
                group.members.push_back(i);
                if (*db.ea == owner)
                {
                    ++group.entry;
                }
                else
                {
                    ++group.interior;
                    ++result.interior;
                    group.corroborated_interior += corroborated_entry(candidate) ? 1u : 0u;
                }
            };
            const auto count = db.parents.empty() ? 1u : db.parents.size();
            if (count > max_owner_memberships - result.memberships)
            {
                return std::unexpected(analysis::e_discovery_error::work_limit);
            }
            result.memberships += count;
            if (db.parents.empty())
            {
                add(*db.function);
            }
            else
            {
                if (!std::is_sorted(db.parents.begin(), db.parents.end()) ||
                    std::adjacent_find(db.parents.begin(), db.parents.end()) != db.parents.end() ||
                    !std::binary_search(db.parents.begin(), db.parents.end(), *db.function))
                {
                    return std::unexpected(analysis::e_discovery_error::work_limit);
                }
                result.shared_entries += count > 1 ? 1u : 0u;
                for (const auto owner : db.parents)
                {
                    add(owner);
                }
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
    std::size_t shared = 0, unknown_owners = 0;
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
        const auto db = boundary_observation(observe(row.candidate));
        if (!db.ea)
        {
            ++result.unverified;
            continue;
        }
        result.non_code += db.item != e_database_item::code ? 1u : 0u;
        if (!db.complete)
        {
            ++result.unknown_owners;
        }
        else if (db.function)
        {
            result.shared += db.parents.size() > 1 ? 1u : 0u;
            if (belongs_to(db, owner))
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
