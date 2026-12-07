#include <ee_reference/primary_device_constraints.hpp>

namespace d = ee_reference::devices;

int main()
{
    for (unsigned source = 0u; source < 32u; ++source)
    {
        const auto event = d::specified_intc_edge({0u,0u},source);
        if (event.has_value() != (source < 15u))
        {
            return 1;
        }
        if (!event)
        {
            continue;
        }
        const auto bit = std::uint32_t{1} << source;
        const auto repeated = d::specified_intc_edge(event->fields,source);
        if (!event->newly_latched || event->fields.status != bit ||
            d::specified_intc_pending(event->fields) != 0u ||
            !repeated || repeated->newly_latched)
        {
            return 2;
        }
        const auto enabled = d::specified_intc_write(event->fields,true,bit);
        const auto cleared = d::specified_intc_write(enabled.fields,false,bit);
        if (d::specified_intc_pending(enabled.fields) != bit ||
            cleared.fields.status != 0u || cleared.fields.mask != bit ||
            d::specified_intc_pending(cleared.fields) != 0u)
        {
            return 3;
        }
    }
    for (std::uint32_t word = 0u; word < 32768u; ++word)
    {
        const d::s_intc_latches prior{0x5555u,0x2aaau};
        const auto status = d::specified_intc_write(prior,false,word | 0xffff8000u);
        const auto mask = d::specified_intc_write(prior,true,word | 0xffff8000u);
        if (status.fields.status != (prior.status & ~word) ||
            status.fields.mask != prior.mask || mask.fields.status != prior.status ||
            mask.fields.mask != (prior.mask ^ word) ||
            status.outside_fields != 0xffff8000u || mask.outside_fields != 0xffff8000u ||
            d::specified_intc_pending({0xffff8000u,0xffff8000u}) != 0u)
        {
            return 4;
        }
    }
    using reg = d::e_specified_timer_register;
    for (unsigned timer = 0u; timer < 5u; ++timer)
    {
        for (unsigned index = 0u; index < 4u; ++index)
        {
            const auto entry = d::specified_timer_register(timer,static_cast<reg>(index));
            const bool expected = timer < 4u && (index != 3u || timer < 2u);
            if (entry.has_value() != expected)
            {
                return 5;
            }
            if (entry)
            {
                const auto* peer = d::find_timer(timer);
                if (!peer || entry->address != peer->base + index * 16u ||
                    entry->intc_cause != peer->intc_cause ||
                    entry->documented_mask != (index == 1u ? 0xfffu : 0xffffu))
                {
                    return 6;
                }
            }
        }
        const auto captured = d::specified_timer_hold_capture(timer,0x1234u,true);
        if (captured.has_value() != (timer < 2u) ||
            (captured && *captured != 0x1234u) ||
            d::specified_timer_hold_capture(timer,0u,false))
        {
            return 7;
        }
    }
    for (std::uint32_t word = 0u; word < 4096u; ++word)
    {
        const auto mode = d::specified_timer_mode(word | 0xfffff000u);
        const auto clock = word % 4u;
        constexpr unsigned divisors[] = {1u,16u,256u};
        if (mode.outside_fields != 0xfffff000u ||
            mode.gate_selection_documented != (clock != 3u || (word & 4u) == 0u || (word & 8u) != 0u) ||
            mode.bus_clock_divisor.has_value() != (clock != 3u) ||
            (mode.bus_clock_divisor && *mode.bus_clock_divisor != divisors[clock]))
        {
            return 8;
        }
        for (unsigned flags = 0u; flags < 4u; ++flags)
        {
            const auto prior = flags << 10u;
            const auto strict = d::specified_timer_mode_write(prior,word);
            const auto candidate = d::specified_timer_mode_write(prior,word,
                d::e_timer_overflow_ack::same_flag_candidate);
            if (strict.controls != (word & 0x3ffu) ||
                strict.flags.has_value() != ((word & 0x800u) == 0u) ||
                !candidate.flags || *candidate.flags != (prior & ~(word & 0xc00u)) ||
                (strict.flags && *strict.flags != *candidate.flags))
            {
                return 9;
            }
        }
    }
    return 0;
}
