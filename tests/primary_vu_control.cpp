#include <ee_reference/primary_vu_control.hpp>

namespace ee = ee_reference;

int main()
{
    constexpr std::uint32_t reads[] = {0xfffu,0xffffu,0xffffffu,0u,0x7fffffu,0xffffffffu,0xffffffffu,0u,
        0u,0u,0xffffu,0xffffu,0xc0cu,0x7fafu,0u,0u};
    constexpr std::uint32_t writes[] = {0xfc0u,0u,0xffffffu,0u,0x7fffffu,0xffffffffu,0xffffffffu,0u,
        0u,0u,0u,0xffffu,0xf0fu,0u,0u,0xffffu};
    for (unsigned index = 0u; index < 33u; ++index)
    {
        const bool known = index < 19u || (index >= 20u && index <= 22u) ||
            (index >= 26u && index <= 29u) || index == 31u;
        const auto reg = ee::primary_vu_ccr(index);
        if (reg.has_value() != known)
        {
            return 1;
        }
        if (!reg)
        {
            continue;
        }
        const auto expected_read = index < 16u ? 0xffffu : reads[index - 16u];
        const auto expected_write = index < 16u ? (index == 0u ? 0u : 0xffffu) : writes[index - 16u];
        const bool initial_zero = index == 0u || (index >= 16u && index <= 18u) || index == 28u || index == 29u;
        if (reg->index != index || reg->read_mask.has_value() != (expected_read != 0u) ||
            reg->read_mask.value_or(0u) != expected_read || reg->write_mask != expected_write ||
            reg->constant_zero != (index == 0u) || reg->initial_value !=
                (initial_zero ? std::optional<std::uint32_t>{0u} : std::nullopt))
        {
            return 2;
        }
    }
    for (std::uint32_t word = 0u; word < 65536u; ++word)
    {
        const auto status = ee::primary_vpu_status(word | 0xffff0000u);
        const bool flags[] = {status.vbs0,status.vds0,status.vts0,status.vfs0,status.div0,status.ibs0,
            status.vbs1,status.vds1,status.vts1,status.vfs1,status.vgw1,status.div1,status.efu1};
        constexpr unsigned positions[] = {0u,1u,2u,3u,5u,7u,8u,9u,10u,11u,12u,13u,14u};
        std::uint32_t reconstructed = 0u;
        for (unsigned index = 0u; index < 13u; ++index)
        {
            if (flags[index])
            {
                reconstructed |= 1u << positions[index];
            }
        }
        if (reconstructed != (word & 0x7fafu) ||
            status.outside_fields != ((word & ~0x7fafu) | 0xffff0000u))
        {
            return 3;
        }
    }
    using s = ee::e_primary_vu_state;
    using e = ee::e_primary_vu_event;
    using d = ee::e_primary_vu_event_disposition;
    // Expected outcome table in state order ready/run/stop.
    constexpr d expected[2][10][3] = {
        {{d::unchanged,d::transition,d::transition},{d::transition,d::transition,d::unchanged},
         {d::not_documented,d::transition,d::not_documented},{d::not_documented,d::transition,d::not_documented},
         {d::not_documented,d::transition,d::not_documented},{d::not_documented,d::transition,d::not_documented},
         {d::transition,d::ee_stall,d::transition},{d::transition,d::vif_unavailable,d::vif_unavailable},
         {d::not_documented,d::not_documented,d::not_documented},{d::transition,d::ee_stall,d::indeterminate}},
        {{d::unchanged,d::transition,d::transition},{d::transition,d::transition,d::unchanged},
         {d::not_documented,d::transition,d::not_documented},{d::not_documented,d::transition,d::not_documented},
         {d::not_documented,d::transition,d::not_documented},{d::not_documented,d::not_documented,d::not_documented},
         {d::not_documented,d::not_documented,d::not_documented},{d::transition,d::vif_unavailable,d::vif_unavailable},
         {d::transition,d::ignored,d::transition},{d::not_documented,d::not_documented,d::not_documented}}
    };
    constexpr s targets[] = {s::ready,s::stop,s::stop,s::stop,s::ready,s::ready,s::run,s::run,s::run,s::run};
    for (unsigned unit = 0u; unit < 2u; ++unit)
    {
        for (unsigned event = 0u; event < 10u; ++event)
        {
            for (unsigned prior = 0u; prior < 3u; ++prior)
            {
                const auto state = static_cast<s>(prior);
                const auto result = ee::primary_vu_transition(static_cast<ee::e_vu_unit>(unit),state,static_cast<e>(event));
                const auto disposition = expected[unit][event][prior];
                const bool has_next = disposition != d::not_documented && disposition != d::indeterminate;
                const auto next = disposition == d::transition ? targets[event] : state;
                if (result.disposition != disposition || result.next.has_value() != has_next ||
                    (has_next && result.next.value_or(s::ready) != next))
                {
                    return 4;
                }
            }
        }
    }
    if (ee::primary_vu_transition(static_cast<ee::e_vu_unit>(2u),s::ready,e::ee_call).next ||
        ee::primary_vu_transition(ee::e_vu_unit::vu0,static_cast<s>(3u),e::ee_call).next ||
        ee::primary_vu_transition(ee::e_vu_unit::vu0,s::ready,static_cast<e>(10u)).next)
    {
        return 5;
    }
    return 0;
}
