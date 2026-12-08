#pragma once

#include "function_comparison_linear.hpp"

#include <ee_reference/ee_flow.hpp>

#include <map>

namespace comparison_walk
{
namespace a = ee_reference::analysis;
using comparison_structure::t_key;

static_assert(static_cast<std::uint32_t>(a::e_ee_boundary::linear) == comparison_linear::linear_boundary);
static_assert(static_cast<std::uint32_t>(a::e_ee_boundary::transfer) == comparison_linear::transfer_boundary);
static_assert(static_cast<std::uint32_t>(a::e_ee_boundary::indirect) == comparison_linear::indirect_boundary);
static_assert(static_cast<std::uint32_t>(a::e_ee_edge::linear) == comparison_linear::linear_edge);
static_assert(static_cast<std::uint32_t>(a::e_ee_edge::taken) == 1u);
static_assert(static_cast<std::uint32_t>(a::e_ee_edge::not_taken) == 2u);
static_assert(static_cast<std::uint32_t>(a::e_ee_edge::call_target) == comparison_linear::call_edge);
static_assert(static_cast<std::uint32_t>(a::e_ee_edge::call_return_candidate) == comparison_linear::return_edge);

// Preserve the original complete-walk signature encoding for every consumer.
inline bool serialize(const a::s_ee_flow& flow, const std::map<std::uint32_t, std::uint32_t>& indices,
    t_key& shape, t_key& raw, t_key& calls, std::vector<std::size_t>& offsets,
    bool context, bool addresses)
{
    for (const auto& node : flow.nodes)
    {
        if (!node.word)
        {
            return false;
        }
        const auto word = *node.word;
        const auto op = word >> 26u;
        // Only absolute direct-transfer fields are masked. Internal targets
        // are represented by traversed graph ordinals; call targets are not.
        if (addresses)
        {
            offsets.push_back(shape.size());
        }
        shape.push_back((op == 2u || op == 3u) ? word & 0xfc000000u : word);
        raw.push_back(word);
        shape.push_back(static_cast<std::uint32_t>(node.boundary));
        shape.push_back(node.delay_word ? 1u : 0u);
        if (node.delay_word)
        {
            shape.push_back(*node.delay_word);
            raw.push_back(*node.delay_word);
        }
        shape.push_back(static_cast<std::uint32_t>(node.successors.size()));
        for (const auto& edge : node.successors)
        {
            shape.push_back(static_cast<std::uint32_t>(edge.kind));
            shape.push_back(edge.executes_delay ? 1u : 0u);
            if (edge.kind == a::e_ee_edge::call_target)
            {
                shape.push_back(comparison_linear::external);
                if (context)
                {
                    calls.push_back(edge.target);
                }
            }
            else
            {
                const auto found = indices.find(edge.target);
                if (found == indices.end())
                {
                    return false;
                }
                shape.push_back(found->second);
            }
        }
    }
    return true;
}
}
