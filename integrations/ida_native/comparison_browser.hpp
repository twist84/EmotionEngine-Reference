#pragma once

#include "flow_browser.hpp"
#include "../../src/function_comparison_walk.hpp"

namespace ee_ida
{
using t_comparison_key = comparison_walk::t_key;

struct s_comparison_member
{
    std::uint32_t entry;
    t_comparison_key raw;
    bool pointer_only;
    bool has_return;
};

struct s_comparison_inventory
{
    std::map<t_comparison_key, std::vector<s_comparison_member>> groups;
    std::size_t eligible = 0, limited = 0, incomplete = 0;
};

inline std::expected<s_comparison_inventory, analysis::e_discovery_error> comparison_inventory(
    const ee::elf::c_file& file, const s_scan& scan, std::size_t mapping_budget = 16000000,
    std::size_t key_budget = 16000000)
{
    using namespace analysis;
    s_comparison_inventory result{};
    const auto cost = std::size_t{file.header().phnum};
    for (const auto& row : scan.rows)
    {
        const auto& entry = row.evidence;
        if (entry.disposition != e_entry_disposition::retain_candidate)
        {
            continue;
        }
        bool exhausted = false;
        const auto read = [&](std::uint32_t pc) -> std::optional<std::uint32_t>
        {
            if (mapping_budget < cost)
            {
                exhausted = true;
                return {};
            }
            mapping_budget -= cost;
            const auto mapping = map_executable(file, pc, 4);
            return mapping ? std::optional(ee::elf::detail::u32(mapping->bytes, 0)) : std::nullopt;
        };
        const auto flow = inspect_ee_flow(entry.address, read, {}, max_flow_nodes,
            e_ee_flow_policy::intraprocedural_candidates);
        if (exhausted)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        if (!flow)
        {
            if (flow.error() == e_ee_flow_error::node_limit)
            {
                ++result.limited;
            }
            else
            {
                ++result.incomplete;
            }
            continue;
        }
        const auto boundaries = observe_pointer_flow_boundaries(*flow);
        if (boundaries.unknown_selector || boundaries.recognized_stop || boundaries.missing ||
            boundaries.missing_delay || boundaries.complex_delay || boundaries.undefined_link)
        {
            ++result.incomplete;
            continue;
        }
        std::map<std::uint32_t, std::uint32_t> indices;
        for (std::size_t i = 0; i < flow->nodes.size(); ++i)
        {
            indices.emplace(flow->nodes[i].pc, static_cast<std::uint32_t>(i));
        }
        t_comparison_key shape, raw, calls;
        std::vector<std::size_t> offsets;
        if (!comparison_walk::serialize(*flow, indices, shape, raw, calls, offsets, false, false) ||
            shape.size() > key_budget || raw.size() > key_budget - shape.size())
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        key_budget -= shape.size() + raw.size();
        result.groups[std::move(shape)].push_back({entry.address, std::move(raw),
            entry.pointer_only, boundaries.returns != 0 && boundaries.unresolved == 0});
        ++result.eligible;
    }
    return result;
}

struct s_cross_match
{
    std::uint32_t local, donor;
    std::size_t words, local_members, donor_members;
    bool exact, rename_candidate;
};

// No Cartesian expansion of ambiguous groups. Only one-to-one shape groups
// are shown; excluded and ambiguous totals remain explicit.
struct s_cross_report
{
    std::vector<s_cross_match> matches;
    std::size_t ambiguous_groups = 0;
    std::size_t unmatched_local_groups = 0;
};

inline s_cross_report compare_inventories(const s_comparison_inventory& local,
    const s_comparison_inventory& donor)
{
    s_cross_report result{};
    for (const auto& [shape, members] : local.groups)
    {
        const auto other = donor.groups.find(shape);
        if (other == donor.groups.end())
        {
            ++result.unmatched_local_groups;
            continue;
        }
        if (members.size() != 1 || other->second.size() != 1)
        {
            ++result.ambiguous_groups;
            continue;
        }
        const auto& left = members.front();
        const auto& right = other->second.front();
        const bool exact = left.raw == right.raw;
        result.matches.push_back({left.entry, right.entry, left.raw.size(), members.size(),
            other->second.size(), exact, exact && left.raw.size() >= 4 &&
            !left.pointer_only && !right.pointer_only && left.has_return && right.has_return});
    }
    return result;
}

inline bool simple_symbol(std::string_view name)
{
    if (name.empty() || name.size() > 255)
    {
        return false;
    }
    const auto alpha = [](char c)
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
    };
    if (!alpha(name.front()))
    {
        return false;
    }
    for (const auto c : name)
    {
        if (!alpha(c) && !(c >= '0' && c <= '9'))
        {
            return false;
        }
    }
    return true;
}

struct s_donor_names
{
    std::map<std::uint32_t, std::set<std::string>> by_entry;
    std::map<std::string, std::set<std::uint32_t>> by_name;
};

inline std::optional<s_donor_names> donor_names(const ee::elf::c_file& file)
{
    s_donor_names result{};
    ee::elf::c_name_lookup lookup;
    std::size_t budget = 100000;
    for (std::size_t i = 0; i < file.header().shnum; ++i)
    {
        const auto section = file.section(i);
        if (!section || (section->type != ee::elf::sht_symtab && section->type != ee::elf::sht_dynsym))
        {
            continue;
        }
        const auto count = file.symbol_count(i);
        if (!count || *count > budget)
        {
            return {};
        }
        budget -= *count;
        for (std::size_t j = 0; j < *count; ++j)
        {
            const auto symbol = file.symbol_with_lookup(i, j, lookup);
            if (!symbol)
            {
                return {};
            }
            if ((symbol->info & 15u) != 2u || symbol->shndx == 0 ||
                symbol->shndx >= file.header().shnum || !simple_symbol(symbol->name))
            {
                continue;
            }
            const auto owner = file.section(symbol->shndx);
            if (!owner || (owner->flags & 6u) != 6u || symbol->value < owner->addr ||
                std::uint64_t{symbol->value} + 4u > std::uint64_t{owner->addr} + owner->size)
            {
                continue;
            }
            std::string name(symbol->name);
            result.by_entry[symbol->value].insert(name);
            result.by_name[name].insert(symbol->value);
        }
    }
    return result;
}

inline std::optional<std::string> unique_donor_name(const s_donor_names& names, std::uint32_t entry)
{
    const auto found = names.by_entry.find(entry);
    if (found == names.by_entry.end() || found->second.size() != 1)
    {
        return {};
    }
    const auto& name = *found->second.begin();
    const auto inverse = names.by_name.find(name);
    if (inverse == names.by_name.end() || inverse->second.size() != 1 ||
        !inverse->second.contains(entry))
    {
        return {};
    }
    return name;
}
}
