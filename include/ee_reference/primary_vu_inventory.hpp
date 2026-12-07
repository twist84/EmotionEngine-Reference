#pragma once

#include <ee_reference/primary_vu_dependencies.hpp>
#include <array>

namespace ee_reference
{
// Finite primary context inventory. Arbitrary operand, placement, launch
// address and delay-coordinate inputs remain available through native queries.
struct s_primary_vu_lifecycle_row
{
    e_vu_unit unit;
    e_primary_vu_state prior;
    e_primary_vu_event event;
    s_primary_vu_transition result;
};

struct s_primary_vu_inventory
{
    std::array<std::optional<s_primary_vu_ccr>,32> ccrs;
    std::array<s_primary_vu_memory,4> memories;
    std::array<s_primary_vu_lifecycle_row,60> lifecycle;
    std::array<s_primary_vu_publication,6> publications;
    std::array<s_primary_vu_flag_fields,9> flags;
    std::array<std::array<e_primary_vu_flag_collision,9>,9> collisions;
    std::array<std::optional<e_primary_vu_writer>,8> write_priorities;
};

constexpr s_primary_vu_inventory primary_vu_inventory()
{
    s_primary_vu_inventory result{};
    for (unsigned i = 0u; i < result.ccrs.size(); ++i)
    {
        result.ccrs[i] = primary_vu_ccr(i);
    }
    unsigned memory_index = 0u, lifecycle_index = 0u;
    for (auto unit : {e_vu_unit::vu0,e_vu_unit::vu1})
    {
        for (bool micro : {true,false})
        {
            result.memories[memory_index++] = *primary_vu_memory(unit,micro);
        }
        for (unsigned state = 0u; state < 3u; ++state)
        {
            for (unsigned event = 0u; event < 10u; ++event)
            {
                const auto prior = static_cast<e_primary_vu_state>(state);
                const auto observed = static_cast<e_primary_vu_event>(event);
                result.lifecycle[lifecycle_index++] = {unit,prior,observed,
                    primary_vu_transition(unit,prior,observed)};
            }
        }
    }
    for (unsigned i = 0u; i < result.publications.size(); ++i)
    {
        result.publications[i] = *primary_vu_publication(static_cast<e_primary_vu_publication>(i));
    }
    for (unsigned i = 0u; i < result.flags.size(); ++i)
    {
        const auto effect = static_cast<e_primary_vu_flag_effect>(i);
        result.flags[i] = *primary_vu_flag_fields(effect);
        for (unsigned j = 0u; j < result.flags.size(); ++j)
        {
            result.collisions[i][j] = primary_vu_flag_collision(effect,
                static_cast<e_primary_vu_flag_effect>(j));
        }
    }
    for (unsigned i = 0u; i < result.write_priorities.size(); ++i)
    {
        result.write_priorities[i] = primary_vu_write_priority((i & 1u) != 0u,
            (i & 2u) != 0u,(i & 4u) != 0u);
    }
    return result;
}
}
