#pragma once

#include "overlap_browser.hpp"

namespace ee_ida
{
enum class e_overlap_shape
{
    incomplete, no_common, conflicting, selected_reaches_peer,
    peer_reaches_selected, mutually_reachable, shared_exit_region, unresolved
};

inline const char* overlap_shape_name(e_overlap_shape shape)
{
    using enum e_overlap_shape;
    switch (shape)
    {
    case incomplete: return "incomplete control evidence";
    case no_common: return "no observed common instructions";
    case conflicting: return "conflicting roles, mappings or control observations";
    case selected_reaches_peer: return "selected reaches peer ordinary entry; alternate-entry/transfer hypothesis";
    case peer_reaches_selected: return "peer reaches selected ordinary entry; alternate-entry/transfer hypothesis";
    case mutually_reachable: return "mutual ordinary entry reachability";
    case shared_exit_region: return "closed common return region; shared-exit hypothesis";
    case unresolved: return "overlap without closed shared-exit evidence";
    }
    return "unknown";
}

struct s_overlap_shape
{
    e_overlap_shape kind = e_overlap_shape::incomplete;
    std::size_t common_returns = 0, common_ordinary = 0;
    std::size_t selected_ingress = 0, peer_ingress = 0;
    bool selected_contains_peer_walk = false, peer_contains_selected_walk = false;
};

using t_control_index = std::map<std::uint32_t, const s_walk_control*>;
using t_member_index = std::map<std::uint32_t, const s_walk_member*>;

// Each node must represent an accepted ordinary PC, and each traversed
// successor must be represented in the same bounded graph. Delay observations
// are attached to their actual parent, not inferred from address proximity.
inline bool index_control(const s_replacement_range& candidate, t_member_index& members,
    t_control_index& nodes)
{
    if (incomplete_walk(candidate) || candidate.control.empty() ||
        candidate.control.size() > max_flow_nodes ||
        candidate.member_observations.size() > 2u * max_flow_nodes ||
        candidate.member_observations.size() != candidate.members.size())
    {
        return false;
    }
    for (std::size_t i = 0; i < candidate.members.size(); ++i)
    {
        const auto& member = candidate.member_observations[i];
        if (member.pc != candidate.members[i] || (member.pc & 3u) != 0 ||
            !members.emplace(member.pc, &member).second ||
            !member.mapped || walk_role(member) == 0 || walk_role(member) == 3)
        {
            return false;
        }
    }
    std::set<std::uint32_t> represented_delays;
    for (const auto& node : candidate.control)
    {
        const auto member = members.find(node.pc);
        if (member == members.end() || !member->second->ordinary ||
            node.successors.size() > 3u || !nodes.emplace(node.pc, &node).second)
        {
            return false;
        }
        if (node.delay)
        {
            const auto slot = members.find(*node.delay);
            if (node.pc > UINT32_MAX - 4u || *node.delay != node.pc + 4u ||
                slot == members.end() || !slot->second->delay)
            {
                return false;
            }
            represented_delays.insert(*node.delay);
        }
        if (node.exact_return && (!node.delay || !node.successors.empty()))
        {
            return false;
        }
    }
    if (!nodes.contains(candidate.entry))
    {
        return false;
    }
    for (const auto& [pc, member] : members)
    {
        if ((member->ordinary && !nodes.contains(pc)) ||
            (member->delay && !represented_delays.contains(pc)))
        {
            return false;
        }
    }
    for (const auto& [pc, node] : nodes)
    {
        (void)pc;
        for (const auto& edge : node->successors)
        {
            if (edge.traversed != (edge.kind != analysis::e_ee_edge::call_target) ||
                (edge.traversed && !nodes.contains(edge.target)) ||
                (edge.executes_delay && !node->delay))
            {
                return false;
            }
        }
    }
    std::set<std::uint32_t> reached{candidate.entry};
    std::vector<std::uint32_t> queue{candidate.entry};
    for (std::size_t i = 0; i < queue.size(); ++i)
    {
        for (const auto& edge : nodes.at(queue[i])->successors)
        {
            if (edge.traversed && reached.insert(edge.target).second)
            {
                queue.push_back(edge.target);
            }
        }
    }
    return reached.size() == nodes.size();
}

inline s_overlap_shape classify_overlap_shape(const s_replacement_range& selected,
    const s_replacement_range& peer)
{
    using enum e_overlap_shape;
    s_overlap_shape result{};
    t_member_index left_members, right_members;
    t_control_index left, right;
    if (!index_control(selected, left_members, left) || !index_control(peer, right_members, right))
    {
        return result;
    }
    std::set<std::uint32_t> common, ordinary;
    for (const auto& [pc, member] : left_members)
    {
        const auto other = right_members.find(pc);
        if (other == right_members.end())
        {
            continue;
        }
        common.insert(pc);
        if (walk_role(*member) != walk_role(*other->second) || member->mapped != other->second->mapped)
        {
            result.kind = conflicting;
            return result;
        }
        if (member->ordinary)
        {
            if (*left.at(pc) != *right.at(pc))
            {
                result.kind = conflicting;
                return result;
            }
            ordinary.insert(pc);
        }
    }
    result.common_ordinary = ordinary.size();
    result.selected_contains_peer_walk = common.size() == right_members.size();
    result.peer_contains_selected_walk = common.size() == left_members.size();
    if (common.empty())
    {
        result.kind = no_common;
        return result;
    }
    const bool left_reaches = left.contains(peer.entry);
    const bool right_reaches = right.contains(selected.entry);
    if (left_reaches || right_reaches)
    {
        result.kind = left_reaches && right_reaches ? mutually_reachable :
            left_reaches ? selected_reaches_peer : peer_reaches_selected;
        return result;
    }
    result.kind = unresolved;
    const auto count_ingress = [&](const t_control_index& nodes)
    {
        std::size_t count = 0;
        for (const auto& [pc, node] : nodes)
        {
            if (!ordinary.contains(pc))
            {
                for (const auto& edge : node->successors)
                {
                    count += edge.traversed && ordinary.contains(edge.target) ? 1u : 0u;
                }
            }
        }
        return count;
    };
    result.selected_ingress = count_ingress(left);
    result.peer_ingress = count_ingress(right);
    if (ordinary.empty() || result.selected_ingress == 0 || result.peer_ingress == 0)
    {
        return result;
    }
    // The common ordinary subgraph must be closed, with all paths ending
    // in observed exact returns. Reject calls (including provisional return
    // continuations), cycles, missing delay membership and other terminals.
    std::map<std::uint32_t, std::size_t> remaining;
    std::map<std::uint32_t, std::vector<std::uint32_t>> predecessors;
    std::vector<std::uint32_t> terminal;
    std::set<std::uint32_t> common_delays;
    for (const auto pc : ordinary)
    {
        const auto& node = *left.at(pc);
        if (node.delay)
        {
            if (!common.contains(*node.delay))
            {
                return result;
            }
            common_delays.insert(*node.delay);
        }
        if (node.exact_return)
        {
            terminal.push_back(pc);
            ++result.common_returns;
        }
        else if (node.successors.empty())
        {
            return result;
        }
        remaining[pc] = node.successors.size();
        for (const auto& edge : node.successors)
        {
            if (!edge.traversed || edge.kind == analysis::e_ee_edge::call_return_candidate ||
                !ordinary.contains(edge.target))
            {
                return result;
            }
            predecessors[edge.target].push_back(pc);
        }
    }
    if (ordinary.size() + common_delays.size() != common.size())
    {
        return result;
    }
    for (std::size_t i = 0; i < terminal.size(); ++i)
    {
        for (const auto predecessor : predecessors[terminal[i]])
        {
            if (--remaining.at(predecessor) == 0)
            {
                terminal.push_back(predecessor);
            }
        }
    }
    if (terminal.size() == ordinary.size() && result.common_returns != 0)
    {
        result.kind = shared_exit_region;
    }
    return result;
}
}
