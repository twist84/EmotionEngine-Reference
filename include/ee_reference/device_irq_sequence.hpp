#pragma once

#include <ee_reference/cop0_register_effects.hpp>
#include <ee_reference/irq_observations.hpp>
#include <ee_reference/primary_device_constraints.hpp>
#include <ee_reference/primary_constraints.hpp>

namespace ee_reference::devices
{
struct s_device_irq_snapshot
{
    std::uint32_t status, cause, count, compare;
    s_intc_latches intc;
    std::uint32_t dmac;
};

enum class e_device_irq_event
{
    intc_raise, intc_ack, intc_toggle, dmac_raise, dmac_write,
    count_write, compare_write, count_advance, status_snapshot
};

enum class e_device_irq_policy { documented_dmac, observed_channels };
struct s_device_irq_observation
{
    s_device_irq_snapshot state;
    std::uint32_t intc_pending, dmac_pending, eligible;
    bool count_match;
};

// Explicitly ordered latch/clock observations, not a delivery scheduler.
// Preserve other Cause bits; status is a supplied snapshot, not an
// architectural MTC0 write. INTC uses the observed latch policy; DMAC
// uses the selected documented or legacy ten-channel projection.
constexpr std::optional<s_device_irq_observation> observe_device_irq_event(
    s_device_irq_snapshot state,e_device_irq_event event,std::uint64_t value,
    e_device_irq_policy policy)
{
    using e=e_device_irq_event;
    using p=e_device_irq_policy;
    if ((policy!=p::documented_dmac && policy!=p::observed_channels) ||
        (event!=e::count_advance && value>0xffffffffULL))
    {
        return {};
    }
    const auto word=static_cast<std::uint32_t>(value);
    bool hit=false;
    switch (event)
    {
    case e::intc_raise:
        {
            const auto next=observe_intc_raise(state.intc,word);
            if (!next)
            {
                return {};
            }
            state.intc=*next;
        }
        break;
    case e::intc_ack: state.intc=observe_intc_status_write(state.intc,word); break;
    case e::intc_toggle: state.intc=observe_intc_mask_write(state.intc,word); break;
    case e::dmac_raise:
        if (word>=16u ||
            ((policy==p::documented_dmac?specified_dmac_status_bits:0x3ffu)&(1u<<word))==0u)
        {
            return {};
        }
        state.dmac|=1u<<word;
        break;
    case e::dmac_write:
        if (policy==p::documented_dmac)
        {
            const auto next=specified_dmac_status_write(state.dmac,word);
            if (next.outside_fields!=0u ||
                (state.dmac & ~(specified_dmac_status_bits|specified_dmac_mask_bits))!=0u)
            {
                return {};
            }
            state.dmac=next.fields;
        }
        else
        {
            state.dmac=observe_dmac_status_write(state.dmac,word);
        }
        break;
    case e::count_write: state.count=word; break;
    case e::compare_write: state.compare=word; state.cause&=~0x8000u; break;
    case e::count_advance:
        {
            const auto next=project_cop0_count_advance(state.count,state.compare,state.cause,value);
            state.count=next.count;
            state.cause=next.cause;
            hit=next.reached_compare;
        }
        break;
    case e::status_snapshot: state.status=word; break;
    default: return {};
    }
    const auto intc=observed_intc_pending(state.intc);
    const auto dmac=policy==p::documented_dmac?specified_dmac_pending(state.dmac):
        observed_dmac_pending(state.dmac);
    state.cause=(state.cause&~0xc00u)|(intc?0x400u:0u)|(dmac?0x800u:0u);
    return s_device_irq_observation{state,intc,dmac,
        specified_pending_irq(state.status,state.cause),hit};
}
}
