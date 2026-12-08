#pragma once

#include "function_comparison_context.hpp"

#include <optional>
#include <span>

namespace comparison_outgoing
{
using t_sequence = std::vector<std::size_t>;
using t_anchors = std::map<comparison_context::t_coordinate, std::size_t>;
struct s_member
{
    std::size_t image;
    std::span<const std::uint32_t> calls;
};
struct s_budget
{
    std::size_t observations = 1000000u, slots = 32000000u, keys = 32000000u;
};
enum class e_status { unambiguous, missing_image, unresolved, no_calls, resolved };
struct s_partition
{
    e_status status;
    std::map<t_sequence, std::vector<std::size_t>> children;
};

// All members of one exact topology/fixed-bracket parent, BEFORE eligibility
// or reservation filtering. The sequence is in serialized walk order, not
// execution order. Unknown targets block the whole parent. No anchor promotion.
inline std::optional<s_partition> partition(std::span<const s_member> members,
    std::size_t image_count, const t_anchors& anchors, s_budget& budget)
{
    if (image_count < 2u || image_count > 8u || members.empty() || members.size() > budget.observations)
    {
        return {};
    }
    auto remaining = budget;
    remaining.observations -= members.size();
    std::array<bool, 8> seen{};
    bool duplicate = false;
    std::size_t present = 0u;
    const auto count = members.front().calls.size();
    for (const auto& member : members)
    {
        if (member.image >= image_count || member.calls.size() != count || count > remaining.slots)
        {
            return {};
        }
        remaining.slots -= count;
        duplicate = duplicate || seen[member.image];
        if (!seen[member.image])
        {
            ++present;
            seen[member.image] = true;
        }
    }
    s_partition result{e_status::unambiguous, {}};
    if (duplicate)
    {
        if (present != image_count)
        {
            result.status = e_status::missing_image;
        }
        else if (count == 0u)
        {
            result.status = e_status::no_calls;
        }
        else
        {
            result.status = e_status::resolved;
            for (std::size_t i = 0u; i < members.size(); ++i)
            {
                if (count > remaining.keys)
                {
                    return {};
                }
                remaining.keys -= count;
                t_sequence key;
                const auto& member = members[i];
                for (const auto target : member.calls)
                {
                    const auto found = anchors.find({member.image, target});
                    if (found == anchors.end())
                    {
                        result.status = e_status::unresolved;
                        continue;
                    }
                    key.push_back(found->second);
                }
                if (result.status == e_status::resolved)
                {
                    result.children[std::move(key)].push_back(i);
                }
            }
        }
    }
    if (result.status == e_status::unresolved)
    {
        result.children.clear();
    }
    budget = remaining;
    return result;
}

inline bool full_unique(std::span<const std::size_t> indices, std::span<const s_member> members,
    std::size_t image_count)
{
    if (image_count < 2u || image_count > 8u || indices.size() != image_count)
    {
        return false;
    }
    std::array<bool, 8> seen{};
    for (const auto index : indices)
    {
        if (index >= members.size() || members[index].image >= image_count || seen[members[index].image])
        {
            return false;
        }
        seen[members[index].image] = true;
    }
    return true;
}
}
