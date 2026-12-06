#pragma once

#include <ee_reference/entry_audit.hpp>
#include <ee_reference/loaded_transfers.hpp>

#include <set>

namespace ee_reference::analysis
{
enum class e_entry_relation { ordinary_entry, delay_entry };

struct s_entry_relation
{
    std::uint32_t from, to;
    e_entry_relation kind;
};

struct s_entry_walk
{
    std::uint32_t entry;
    bool node_limited = false;
    std::size_t ordinary = 0, delays = 0;
    std::size_t shared_ordinary = 0, shared_delays = 0;
    std::optional<std::uint32_t> thunk_transfer, thunk_target;
    bool thunk_indirect = false;
    std::optional<std::uint32_t> thunk_slot, thunk_linked_raw, thunk_linked_target;
};

struct s_entry_relationships
{
    std::vector<s_entry_walk> walks;
    std::vector<s_entry_relation> relations;
    std::size_t ordinary_pcs = 0, delay_pcs = 0, combined_pcs = 0;
    std::size_t shared_ordinary_pcs = 0, shared_delay_pcs = 0, node_limited = 0;
};

// Candidate walks are independent, with no call-target traversal, exclusive
// ownership or automatic merging. Limit the total retained memberships as
// well as mapping work and per-entry nodes; never return partial results
// on global exhaustion. Node-limited walks have no partial memberships.
inline std::expected<s_entry_relationships, e_discovery_error> inspect_entry_relationships(
    const elf::c_file& file, const s_entry_audit& audit, std::size_t max_nodes = 256,
    std::size_t max_mapping_work = 16000000, std::size_t max_memberships = 4000000,
    std::size_t max_relations = 1000000)
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_discovery_error::unsupported_file);
    }
    std::set<std::uint32_t> seeds;
    for (const auto& item : audit.records)
    {
        if (item.disposition == e_entry_disposition::retain_candidate)
        {
            if (seeds.size() >= max_memberships)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            seeds.insert(item.address);
        }
    }
    struct s_memberships
    {
        std::vector<std::size_t> ordinary, delays;
    };
    std::map<std::uint32_t, s_memberships> pcs;
    s_entry_relationships result;
    const auto cost = std::size_t{file.header().phnum};
    auto budget = max_mapping_work;
    auto memberships = max_memberships;
    for (const auto entry : seeds)
    {
        bool exhausted = false;
        const auto read = [&](std::uint32_t pc) -> std::optional<std::uint32_t>
        {
            if (budget < cost)
            {
                exhausted = true;
                return {};
            }
            budget -= cost;
            const auto mapping = map_executable(file, pc, 4);
            return mapping ? std::optional<std::uint32_t>{elf::detail::u32(mapping->bytes, 0)} : std::nullopt;
        };
        const auto flow = inspect_ee_flow(entry, read, {}, max_nodes,
            e_ee_flow_policy::intraprocedural_candidates);
        if (exhausted)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        s_entry_walk walk{};
        walk.entry = entry;
        if (!flow)
        {
            walk.node_limited = flow.error() == e_ee_flow_error::node_limit;
            result.node_limited += walk.node_limited ? 1u : 0u;
            result.walks.push_back(walk);
            continue;
        }
        std::set<std::uint32_t> ordinary, delays;
        for (const auto& node : flow->nodes)
        {
            if (node.word)
            {
                ordinary.insert(node.pc);
            }
            if (node.delay_pc && node.delay_word && (node.boundary == e_ee_boundary::transfer ||
                node.boundary == e_ee_boundary::indirect))
            {
                delays.insert(*node.delay_pc);
            }
        }
        if (ordinary.size() > memberships || delays.size() > memberships - ordinary.size())
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        memberships -= ordinary.size() + delays.size();
        walk.ordinary = ordinary.size();
        walk.delays = delays.size();
        const auto index = result.walks.size();
        const auto add = [&](const std::set<std::uint32_t>& addresses, e_entry_relation kind)
        {
            for (const auto pc : addresses)
            {
                auto& owners = pcs[pc];
                (kind == e_entry_relation::ordinary_entry ? owners.ordinary : owners.delays).push_back(index);
                if (pc != entry && seeds.contains(pc))
                {
                    if (result.relations.size() >= max_relations)
                    {
                        return false;
                    }
                    result.relations.push_back({entry, pc, kind});
                }
            }
            return true;
        };
        if (!add(ordinary, e_entry_relation::ordinary_entry) || !add(delays, e_entry_relation::delay_entry))
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        // Narrow thunk shape: 0-7 contiguous linear instructions then a
        // nonlinking jump with a recognized delay. Direct target must be
        // independently mapped; a register jump may remain unresolved.
        // This is a structural stub hypothesis, not proof of ABI behaviour.
        for (std::size_t i = 0; i < flow->nodes.size() && i < 8u; ++i)
        {
            const auto& node = flow->nodes[i];
            if (!node.word || std::uint64_t{entry} + i * 4u != node.pc)
            {
                break;
            }
            if (node.boundary == e_ee_boundary::linear)
            {
                continue;
            }
            const bool direct = node.boundary == e_ee_boundary::transfer &&
                node.transfer.kind == e_ee_transfer::jump;
            const bool indirect = node.boundary == e_ee_boundary::indirect &&
                !node.transfer.link && node.word != 0x03e00008u;
            if (direct || indirect)
            {
                const auto target = direct ? node.transfer.target : node.indirect_candidate;
                if (target && read(*target))
                {
                    walk.thunk_target = target;
                }
                if (exhausted)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                if (indirect || walk.thunk_target)
                {
                    walk.thunk_transfer = node.pc;
                    walk.thunk_indirect = indirect;
                    if (indirect)
                    {
                        // At most four mappings for the exact load stub.
                        if (cost != 0 && budget / cost < 4u)
                        {
                            return std::unexpected(e_discovery_error::work_limit);
                        }
                        budget -= cost * 4u;
                        const auto loaded = inspect_loaded_transfer(file, entry);
                        if (loaded && loaded->jump_pc == node.pc && !loaded->link)
                        {
                            const auto& slot = loaded->slot.entries.front();
                            walk.thunk_slot = slot.slot_address;
                            walk.thunk_linked_raw = slot.raw;
                            if (slot.status == e_table_target_status::executable_mapping)
                            {
                                walk.thunk_linked_target = slot.target;
                            }
                        }
                    }
                }
            }
            break;
        }
        result.walks.push_back(walk);
    }
    result.combined_pcs = pcs.size();
    for (const auto& [pc, owners] : pcs)
    {
        (void)pc;
        result.ordinary_pcs += !owners.ordinary.empty() ? 1u : 0u;
        result.delay_pcs += !owners.delays.empty() ? 1u : 0u;
        if (owners.ordinary.size() > 1u)
        {
            ++result.shared_ordinary_pcs;
            for (const auto index : owners.ordinary)
            {
                ++result.walks[index].shared_ordinary;
            }
        }
        if (owners.delays.size() > 1u)
        {
            ++result.shared_delay_pcs;
            for (const auto index : owners.delays)
            {
                ++result.walks[index].shared_delays;
            }
        }
    }
    return result;
}
}
