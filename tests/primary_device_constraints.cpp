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
    // All D_STAT documented status/mask bit pairs, plus unconditional BEIS.
    constexpr unsigned causes[] = {0u,1u,2u,3u,4u,5u,6u,7u,8u,9u,13u,14u,15u};
    for (const auto cause : causes)
    {
        const auto bit = 1u << cause;
        const auto mask = cause == 15u ? 0u : bit << 16u;
        if (d::specified_dmac_pending(bit) != (cause == 15u ? bit : 0u) ||
            d::specified_dmac_pending(bit | mask) != bit ||
            d::specified_dmac_status_write(bit | mask,bit).fields != mask ||
            d::specified_dmac_status_write(bit,mask).fields != (bit | mask))
        {
            return 10;
        }
    }
    for (unsigned selected = 0u; selected < 1024u; ++selected)
    {
        for (unsigned completed = 0u; completed < 1024u; ++completed)
        {
            bool expected = true;
            for (unsigned channel = 0u; channel < 10u; ++channel)
            {
                const auto bit = 1u << channel;
                expected &= (selected & bit) == 0u || (completed & bit) != 0u;
            }
            if (d::specified_dmac_cpcond0(selected,completed) != expected)
            {
                return 11;
            }
        }
    }
    for (unsigned channel = 0u; channel < 11u; ++channel)
    {
        for (unsigned bits = 0u; bits < 16u; ++bits)
        {
            const auto pcr = ((bits & 2u) != 0u ? 0x80000000u : 0u) |
                ((bits & 4u) != 0u ? 1u << (16u + channel) : 0u);
            const auto enabled = d::specified_dmac_channel_enabled(channel,bits & 1u,pcr,
                (bits & 8u) != 0u ? 0x100u : 0u);
            if (enabled.has_value() != (channel < 10u) ||
                (enabled && *enabled != ((bits & 9u) == 9u && ((bits & 2u) == 0u || (bits & 4u) != 0u))))
            {
                return 12;
            }
        }
    }
    constexpr unsigned sources[] = {0u,5u,8u,3u};
    constexpr unsigned drains[] = {0u,1u,2u,6u};
    for (unsigned word = 0u; word < 2048u; ++word)
    {
        const auto ctrl = d::specified_dmac_control(word | 0xfffff800u);
        const auto mfifo = (word / 4u) % 4u;
        const auto source = (word / 16u) % 4u;
        const auto drain = (word / 64u) % 4u;
        const auto release = word / 256u;
        if (ctrl.outside_fields != 0xfffff800u || ctrl.mfifo_selector_documented != (mfifo != 1u) ||
            ctrl.mfifo_channel.has_value() != (mfifo >= 2u) ||
            (ctrl.mfifo_channel && *ctrl.mfifo_channel != mfifo - 1u) ||
            ctrl.stall_source_channel.has_value() != (source != 0u) ||
            (ctrl.stall_source_channel && *ctrl.stall_source_channel != sources[source]) ||
            ctrl.stall_drain_channel.has_value() != (drain != 0u) ||
            (ctrl.stall_drain_channel && *ctrl.stall_drain_channel != drains[drain]) ||
            ctrl.release_bus_cycles.has_value() != (release < 6u) ||
            (ctrl.release_bus_cycles && *ctrl.release_bus_cycles != (8u << release)))
        {
            return 13;
        }
    }
    for (unsigned n = 0u; n <= 27u; ++n)
    {
        const auto bytes = 16u << n;
        const auto mask = bytes - 16u;
        const auto ring = d::specified_dmac_ring(0u,mask);
        if (!ring || ring->bytes != bytes || ring->mask != mask ||
            d::specified_dmac_ring(1u,mask) ||
            (n != 0u && d::specified_dmac_ring(16u,mask)))
        {
            return 14;
        }
    }
    if (d::specified_dmac_ring(0u,0x50u) || d::specified_dmac_ring(0x80000000u,0u))
    {
        return 15;
    }
    using channel_reg = d::e_specified_dmac_channel_register;
    unsigned present = 0u;
    for (unsigned channel = 0u; channel < 11u; ++channel)
    {
        for (unsigned index = 0u; index < 7u; ++index)
        {
            const auto reg = d::specified_dmac_channel_register(channel,static_cast<channel_reg>(index));
            const bool expected = channel < 10u && (index < 3u ||
                (index == 3u && ((0x257u >> channel) & 1u) != 0u) ||
                ((index == 4u || index == 5u) && channel < 3u) ||
                (index == 6u && channel >= 8u));
            if (reg.has_value() != expected)
            {
                return 16;
            }
            present += reg.has_value() ? 1u : 0u;
        }
    }
    if (present != 44u)
    {
        return 17;
    }
    for (unsigned channel = 0u; channel < 10u; ++channel)
    {
        for (unsigned mode = 0u; mode < 4u; ++mode)
        {
            for (unsigned depth = 0u; depth < 4u; ++depth)
            {
                for (const auto qwc : {0u,1u,0x10000u,0xffffu})
                {
                    const auto fields = d::specified_dmac_start_fields(channel,(mode << 2u) | (depth << 4u),qwc);
                    const bool required = mode == 0u || mode == 2u;
                    if (!fields || fields->mode_documented != (mode < 3u) ||
                        fields->stack_depth_documented != (depth < 3u) ||
                        fields->nonzero_count_required != required ||
                        fields->count_restriction_satisfied != (!required || (qwc & 0xffffu) != 0u) ||
                        fields->direction_field_effective != (channel == 1u || channel == 7u))
                    {
                        return 18;
                    }
                }
            }
        }
    }
    return 0;
}
