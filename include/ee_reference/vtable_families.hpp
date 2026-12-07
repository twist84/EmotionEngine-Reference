#pragma once

#include <ee_reference/vtable_candidates.hpp>

namespace ee_reference::analysis
{
struct s_family_method
{
    std::uint32_t offset, target;
};

struct s_family_layout
{
    std::uint32_t base, run_address;
    std::size_t section;
    std::vector<std::size_t> stores;
    std::set<std::int32_t> receiver_offsets;
    std::vector<s_family_method> methods;
};

struct s_family_relation
{
    std::size_t first, second, shared, distinct_shared, different;
    std::vector<std::uint32_t> shared_offsets, different_offsets;
};

struct s_vtable_families
{
    std::vector<s_family_layout> layouts;
    std::vector<s_family_relation> relations;
    std::size_t comparisons = 0;
};

// Pairwise structural evidence only: no transitive grouping, type identity,
// inheritance direction or runtime target inference. Repeated occurrences
// of a single common stub do not establish a relation.
inline std::expected<s_vtable_families, e_discovery_error> compare_vtable_layouts(
    std::vector<s_family_layout> layouts, s_discovery_limits limits = {})
{
    s_vtable_families result{std::move(layouts), {}, 0};
    auto work = limits.mapping_work;
    auto records = limits.entries;
    for (const auto& layout : result.layouts)
    {
        if (layout.methods.size() > records)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        records -= layout.methods.size();
    }
    for (std::size_t i = 0; i < result.layouts.size(); ++i)
    {
        const auto& lhs = result.layouts[i];
        for (std::size_t j = i + 1u; j < result.layouts.size(); ++j)
        {
            if (work == 0)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            --work;
            const auto& rhs = result.layouts[j];
            if (lhs.section == rhs.section && lhs.run_address == rhs.run_address)
            {
                continue;
            }
            bool common_receiver = false;
            for (const auto offset : lhs.receiver_offsets)
            {
                if (work == 0)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                --work;
                if (rhs.receiver_offsets.contains(offset))
                {
                    common_receiver = true;
                    break;
                }
            }
            if (!common_receiver)
            {
                continue;
            }
            ++result.comparisons;
            s_family_relation relation{i, j, 0, 0, 0, {}, {}};
            std::set<std::uint32_t> shared_targets;
            for (std::size_t a = 0, b = 0; a < lhs.methods.size() && b < rhs.methods.size();)
            {
                if (work == 0)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                --work;
                const auto& left = lhs.methods[a];
                const auto& right = rhs.methods[b];
                if (left.offset < right.offset)
                {
                    ++a;
                }
                else if (right.offset < left.offset)
                {
                    ++b;
                }
                else
                {
                    if (left.target == right.target)
                    {
                        relation.shared_offsets.push_back(left.offset);
                        shared_targets.insert(left.target);
                    }
                    else
                    {
                        relation.different_offsets.push_back(left.offset);
                    }
                    ++a;
                    ++b;
                }
            }
            relation.shared = relation.shared_offsets.size();
            relation.different = relation.different_offsets.size();
            relation.distinct_shared = shared_targets.size();
            if (relation.distinct_shared < 2u || relation.shared < relation.different)
            {
                continue;
            }
            const auto cost = 1u + relation.shared + relation.different;
            if (cost > records)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            records -= cost;
            result.relations.push_back(std::move(relation));
        }
    }
    return result;
}

inline std::expected<s_vtable_families, e_discovery_error> scan_vtable_families(
    const elf::c_file& file, s_discovery_limits limits = {})
{
    const auto evidence = scan_vtable_evidence(file, limits);
    if (!evidence)
    {
        return std::unexpected(evidence.error());
    }
    const auto pointers = discover_pointer_entries(file, limits, e_pointer_scan_policy::include_mixed_wax);
    if (!pointers)
    {
        return std::unexpected(pointers.error());
    }
    std::map<std::pair<std::size_t, std::uint32_t>, std::vector<const s_pointer_entry*>> runs;
    for (const auto& pointer : pointers->entries)
    {
        if (pointer.run_address)
        {
            runs[{pointer.source_section, *pointer.run_address}].push_back(&pointer);
        }
    }
    std::map<std::uint32_t, s_family_layout> layouts;
    auto work = limits.mapping_work;
    auto records = limits.entries;
    for (std::size_t i = 0; i < evidence->stores.size(); ++i)
    {
        const auto& store = evidence->stores[i];
        const auto base = store.installation.table_address;
        const auto [position, inserted] = layouts.try_emplace(base,
            s_family_layout{base, store.run_address, store.table_section, {}, {}, {}});
        auto& layout = position->second;
        layout.stores.push_back(i);
        layout.receiver_offsets.insert(store.installation.receiver_offset);
        if (!inserted)
        {
            continue;
        }
        const auto run = runs.find({store.table_section, store.run_address});
        if (run == runs.end())
        {
            continue;
        }
        for (const auto* pointer : run->second)
        {
            if (work == 0)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            --work;
            if (pointer->source_address >= base)
            {
                if (records == 0)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                --records;
                layout.methods.push_back({pointer->source_address - base, pointer->target});
            }
        }
    }
    std::vector<s_family_layout> ordered;
    for (auto& [base, layout] : layouts)
    {
        ordered.push_back(std::move(layout));
    }
    return compare_vtable_layouts(std::move(ordered), limits);
}
}
