#pragma once

#include "function_comparison_structure.hpp"

#include <utility>

namespace comparison_linear
{
// Numeric values are those of the existing complete-walk serialization.
// This internal projection is not an instruction or execution model.
constexpr std::uint32_t linear_boundary = 0u, transfer_boundary = 1u, indirect_boundary = 2u;
constexpr std::uint32_t linear_edge = 0u, call_edge = 3u, return_edge = 4u;
constexpr std::uint32_t external = 0xffffffffu;
constexpr std::size_t max_nodes = 1024u;
constexpr std::size_t max_chain_difference = 4u, max_total_difference = 16u;

struct s_projection
{
    comparison_structure::t_key key;
    std::vector<std::uint32_t> chain_lengths;
};

struct s_edge
{
    std::uint32_t kind, executes_delay, target;
};
struct s_node
{
    std::uint32_t boundary, delay;
    std::vector<s_edge> edges;
};

inline std::optional<s_projection> project(std::span<const std::uint32_t> shape)
{
    // At most three edges and one delay word per original node.
    if (shape.size() > max_nodes * 14u)
    {
        return {};
    }
    const auto topology = comparison_structure::project(shape);
    if (!topology)
    {
        return {};
    }
    std::vector<s_node> nodes;
    for (std::size_t cursor = 0u; cursor < topology->size();)
    {
        if (nodes.size() == max_nodes)
        {
            return {};
        }
        s_node node{(*topology)[cursor++], (*topology)[cursor++], {}};
        const auto count = (*topology)[cursor++];
        if (node.boundary > indirect_boundary || count > 3u ||
            (node.boundary == linear_boundary ? (node.delay != 0u || count != 1u) : node.delay != 1u))
        {
            return {};
        }
        for (std::uint32_t i = 0u; i < count; ++i)
        {
            const s_edge edge{(*topology)[cursor++], (*topology)[cursor++], (*topology)[cursor++]};
            if (edge.kind > return_edge || (edge.kind == call_edge) != (edge.target == external) ||
                (node.boundary == linear_boundary) != (edge.kind == linear_edge) ||
                (node.boundary == indirect_boundary && edge.kind != return_edge))
            {
                return {};
            }
            node.edges.push_back(edge);
        }
        nodes.push_back(std::move(node));
    }
    std::vector<std::size_t> incoming(nodes.size());
    std::vector<bool> keep(nodes.size());
    keep[0] = true;
    for (std::size_t i = 0u; i < nodes.size(); ++i)
    {
        const auto& node = nodes[i];
        if (node.boundary != linear_boundary)
        {
            keep[i] = true;
        }
        for (const auto& edge : node.edges)
        {
            if (edge.target != external)
            {
                ++incoming[edge.target];
                if (edge.kind != linear_edge)
                {
                    keep[edge.target] = true;
                }
            }
        }
    }
    for (std::size_t i = 0u; i < nodes.size(); ++i)
    {
        keep[i] = keep[i] || incoming[i] != 1u;
    }
    // Canonical retained-node ordinals in ordered traversal from the entry.
    // Every removed node has a unique linear predecessor and successor.
    s_projection result;
    std::vector<std::uint32_t> ordinals(nodes.size(), external), work{0u};
    std::vector<bool> visited(nodes.size());
    ordinals[0] = 0u;
    visited[0] = true;
    std::size_t reached = 1u;
    for (std::size_t i = 0u; i < work.size(); ++i)
    {
        const auto& node = nodes[work[i]];
        result.key.insert(result.key.end(), {node.boundary, node.delay, static_cast<std::uint32_t>(node.edges.size())});
        for (const auto& edge : node.edges)
        {
            auto target = edge.target;
            std::uint32_t length = 0u;
            if (target != external)
            {
                for (; !keep[target]; target = nodes[target].edges.front().target)
                {
                    if (visited[target])
                    {
                        return {};
                    }
                    visited[target] = true;
                    ++reached;
                    ++length;
                }
                if (ordinals[target] == external)
                {
                    ordinals[target] = static_cast<std::uint32_t>(work.size());
                    work.push_back(target);
                    visited[target] = true;
                    ++reached;
                }
                target = ordinals[target];
            }
            result.key.insert(result.key.end(), {edge.kind, edge.executes_delay, target});
            result.chain_lengths.push_back(length);
        }
    }
    if (reached != nodes.size())
    {
        return {};
    }
    return result;
}

// Length differences are a bounded observation, not an instruction edit
// distance or a claim that inserted/deleted instructions are harmless.
inline bool compatible(const s_projection& left, const s_projection& right)
{
    if (left.key != right.key || left.chain_lengths.size() != right.chain_lengths.size())
    {
        return false;
    }
    std::size_t total = 0u;
    for (std::size_t i = 0u; i < left.chain_lengths.size(); ++i)
    {
        const auto a = left.chain_lengths[i], b = right.chain_lengths[i];
        const auto difference = a > b ? a - b : b - a;
        if (difference > max_chain_difference || difference > max_total_difference - total)
        {
            return false;
        }
        total += difference;
    }
    return true;
}
}
