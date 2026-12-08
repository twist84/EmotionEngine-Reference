#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace comparison_structure
{
using t_key = std::vector<std::uint32_t>;

// Project the existing complete-walk key, not an instruction stream.
// Keep boundary, delay presence, edge kind, delay execution and target ordinal.
// Instruction and delay words are omitted only from this structural key.
inline std::optional<t_key> project(std::span<const std::uint32_t> shape)
{
    if (shape.empty())
    {
        return {};
    }
    t_key result;
    std::size_t cursor = 0u, nodes = 0u;
    while (cursor < shape.size())
    {
        if (shape.size() - cursor < 4u)
        {
            return {};
        }
        ++cursor; // instruction word
        result.push_back(shape[cursor++]); // boundary
        const auto delay = shape[cursor++];
        if (delay > 1u || (delay != 0u && shape.size() - cursor < 2u))
        {
            return {};
        }
        result.push_back(delay);
        cursor += delay; // delay word, if present
        const auto edges = shape[cursor++];
        if (edges > (shape.size() - cursor) / 3u)
        {
            return {};
        }
        result.push_back(edges);
        for (std::uint32_t i = 0u; i < edges; ++i)
        {
            const auto kind = shape[cursor++];
            const auto executes_delay = shape[cursor++];
            const auto target = shape[cursor++];
            if (executes_delay > delay)
            {
                return {};
            }
            result.push_back(kind);
            result.push_back(executes_delay);
            result.push_back(target);
        }
        ++nodes;
    }
    // Validate internal ordinals after the complete node count is known.
    for (cursor = 0u; cursor < result.size();)
    {
        cursor += 2u;
        const auto edges = result[cursor++];
        for (std::uint32_t i = 0u; i < edges; ++i)
        {
            cursor += 2u;
            const auto target = result[cursor++];
            if (target != 0xffffffffu && target >= nodes)
            {
                return {};
            }
        }
    }
    return result;
}
}
