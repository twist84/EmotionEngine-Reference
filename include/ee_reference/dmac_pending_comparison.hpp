#pragma once

#include <ee_reference/irq_observations.hpp>
#include <ee_reference/primary_device_constraints.hpp>

namespace ee_reference::devices
{
struct s_dmac_pending_comparison
{
    std::uint32_t primary, legacy_channels, play, dobie, iris;
};

// Contributing raw cause bits for the inspected source predicates,
// not COP0 exception entry or actual IRQ delivery. Dobie's loop over
// slots 0..14 includes undocumented bits if supplied by the caller;
// no claim that those bits can be raised by hardware or the peer.
constexpr s_dmac_pending_comparison compare_dmac_pending(std::uint32_t status)
{
    const auto paired=status & (status>>16u);
    return {specified_dmac_pending(status),observed_dmac_pending(status),
        paired & 0x63ffu,paired & 0x7fffu,paired & 0x43ffu};
}
}
