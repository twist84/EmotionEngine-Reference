#include <ee_reference/device_irq_sequence.hpp>

#include <array>

namespace d=ee_reference::devices;
using e=d::e_device_irq_event;
using p=d::e_device_irq_policy;

int main()
{
    d::s_device_irq_snapshot state{0x18c01u,0x12300000u,0xfffffffeu,0u,{0u,0u},0u};
    const auto step=[&](e event,std::uint64_t value,std::uint32_t eligible,bool hit=false)
    {
        const auto next=d::observe_device_irq_event(state,event,value,p::documented_dmac);
        if (!next || next->eligible!=eligible || next->count_match!=hit ||
            (next->state.cause & ~0x8c00u)!=0x12300000u)
        {
            return false;
        }
        state=next->state;
        return true;
    };
    if (!step(e::intc_raise,5u,0u) || !step(e::intc_toggle,32u,0x400u) ||
        !step(e::dmac_raise,1u,0x400u) || !step(e::dmac_write,0x20000u,0xc00u) ||
        !step(e::count_advance,1u,0xc00u) || !step(e::count_advance,1u,0x8c00u,true) ||
        !step(e::status_snapshot,0x18c03u,0u) || !step(e::compare_write,0u,0u) ||
        !step(e::status_snapshot,0x18c01u,0xc00u) || !step(e::dmac_write,2u,0x400u) ||
        !step(e::intc_ack,32u,0u) || !step(e::dmac_raise,15u,0x800u) ||
        !step(e::dmac_write,0x8000u,0u) ||
        !step(e::count_advance,0xffffffffULL,0u) ||
        !step(e::count_advance,1u,0x8000u,true))
    {
        return 1;
    }
    if (state.count!=0u || state.dmac!=0x20000u ||
        d::observe_device_irq_event(state,e::dmac_raise,10u,p::documented_dmac) ||
        d::observe_device_irq_event(state,e::dmac_raise,15u,p::observed_channels) ||
        d::observe_device_irq_event(state,e::dmac_write,0x80000000u,p::documented_dmac) ||
        d::observe_device_irq_event(state,e::intc_raise,32u,p::documented_dmac) ||
        d::observe_device_irq_event(state,e::count_write,0x100000000ULL,p::documented_dmac))
    {
        return 2;
    }
    // All combinations of documented global gate bits, three masks
    // and pending levels. The supplied status snapshot changes only
    // eligibility, not latched device causes.
    constexpr std::array<std::uint32_t,3> bits{0x400u,0x800u,0x8000u};
    for (unsigned gate=0;gate<16u;++gate)
    {
        for (unsigned masks=0;masks<8u;++masks)
        {
            for (unsigned pending=0;pending<8u;++pending)
            {
                std::uint32_t mask=0u,expected_cause=0u;
                for (unsigned i=0;i<3u;++i)
                {
                    if ((masks&(1u<<i))!=0u) { mask|=bits[i]; }
                    if ((pending&(1u<<i))!=0u) { expected_cause|=bits[i]; }
                }
                d::s_device_irq_snapshot before{0u,expected_cause&0x8000u,0u,0u,
                    {pending&1u,1u},(pending&2u)?0x8000u:0u};
                const auto status=mask|(gate&7u)|((gate&8u)?0x10000u:0u);
                const auto result=d::observe_device_irq_event(before,e::status_snapshot,
                    status,p::documented_dmac);
                const auto legacy=d::observe_device_irq_event(before,e::status_snapshot,
                    status,p::observed_channels);
                const bool enabled=(gate&1u) && (gate&8u) && !(gate&6u);
                if (!result || !legacy || result->state.cause!=expected_cause ||
                    legacy->state.cause!=(expected_cause&~0x800u) ||
                    result->eligible!=(enabled?(expected_cause&mask):0u) ||
                    legacy->eligible!=(enabled?(expected_cause&mask&~0x800u):0u))
                {
                    return 3;
                }
            }
        }
    }
    return 0;
}
