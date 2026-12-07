#pragma once

#include <ee_reference/primary_device_constraints.hpp>

namespace ee_reference::devices
{
// EE-HW pp.24,42,61,74. This is the EE-side DMAC interface,
// not the IOP SDMA register set or the SIF protocol.
enum class e_specified_sif_stall { none,source,drain };
struct s_specified_sif_channel
{
    unsigned channel,priority_group;
    std::uint32_t chcr_address;
    bool to_iop,from_iop,direction_selectable,source_chain,destination_chain;
    e_specified_sif_stall stall;
};

constexpr std::optional<s_specified_sif_channel> specified_sif_channel(unsigned channel)
{
    using s = e_specified_sif_stall;
    switch (channel)
    {
    case 5u: return s_specified_sif_channel{5u,3u,0x1000c000u,false,true,false,false,true,s::source};
    case 6u: return s_specified_sif_channel{6u,3u,0x1000c400u,true,false,false,true,false,s::drain};
    case 7u: return s_specified_sif_channel{7u,2u,0x1000c800u,true,true,true,false,false,s::none};
    default: return {};
    }
}

struct s_specified_sif_dma
{
    bool to_iop,direction_field_effective,mode_documented;
    bool source_chain,destination_chain;
};

// Normal mode is distinct from the channel-specific chain modes.
// No assumption about SDMA availability or protocol readiness.
constexpr std::optional<s_specified_sif_dma> specified_sif_dma(unsigned channel,std::uint32_t chcr)
{
    const auto metadata = specified_sif_channel(channel);
    if (!metadata)
    {
        return {};
    }
    const bool to_iop = metadata->direction_selectable ? (chcr & 1u) != 0u : metadata->to_iop;
    const unsigned mode = (chcr >> 2u) & 3u;
    const bool source = mode == 1u && metadata->source_chain;
    const bool destination = mode == 1u && metadata->destination_chain;
    return s_specified_sif_dma{to_iop,metadata->direction_selectable,mode == 0u || source || destination,
        source,destination};
}

// EE-HW p.24 identifies only this SIF register in the EE map.
// No primary field/access mask is established by that entry.
constexpr std::uint32_t specified_sif_smflg_address = 0x1000f230u;
constexpr unsigned specified_sif_sbus_interrupt_source = 1u;

// EE-HW p.28: falling SBUS request edge. Caller supplies actual
// sampled levels, not a mailbox write or a DMA completion.
constexpr bool specified_sif_sbus_edge(bool previous_high,bool current_high)
{
    return previous_high && !current_high;
}
}
