#pragma once

#include <cstdint>
#include <optional>

namespace ee_reference::devices
{
struct s_intc_latches
{
    std::uint32_t status, mask;
};

constexpr s_intc_latches observe_intc_status_write(s_intc_latches state, std::uint32_t word)
{
    return {state.status & ~word, state.mask};
}

constexpr s_intc_latches observe_intc_mask_write(s_intc_latches state, std::uint32_t word)
{
    return {state.status, state.mask ^ word};
}

constexpr std::optional<s_intc_latches> observe_intc_raise(s_intc_latches state, unsigned cause)
{
    if (cause >= 32u)
    {
        return {};
    }
    state.status |= std::uint32_t{1} << cause;
    return state;
}

// Latches and pending lines, not a COP0 exception-entry model.
constexpr std::uint32_t observed_intc_pending(s_intc_latches state)
{
    return state.status & state.mask;
}

constexpr std::uint32_t observe_dmac_status_write(std::uint32_t status, std::uint32_t word)
{
    return (status & ~(word & 0xffffu)) ^ (word & 0xffff0000u);
}

constexpr std::uint32_t observed_dmac_pending(std::uint32_t status)
{
    return status & (status >> 16u) & 0x3ffu;
}

constexpr std::optional<std::uint32_t> observe_dmac_raise(std::uint32_t status, unsigned channel)
{
    if (channel >= 10u)
    {
        return {};
    }
    return status | (std::uint32_t{1} << channel);
}

// The two independent pending levels update only Cause.IP2/IP3.
constexpr std::uint32_t observe_device_irq_lines(std::uint32_t cause,
    s_intc_latches intc, std::uint32_t dmac_status)
{
    return (cause & ~0xc00u) |
        (observed_intc_pending(intc) ? 0x400u : 0u) |
        (observed_dmac_pending(dmac_status) ? 0x800u : 0u);
}

enum class e_deferred_dma_result { pending, completed, rejected, cancelled };

struct s_deferred_vif1_publication
{
    bool pending;
    bool publish_channel;
    bool latch_channel_irq;
    bool record_chain_rejection;
};

// Explicit observation of the pinned deferred VIF1 controller boundary.
// The consumer result is supplied by the caller; neither host readiness
// nor an arbitrary DMA request proves completion.
constexpr s_deferred_vif1_publication observe_deferred_vif1_publication(
    e_deferred_dma_result result, bool chain)
{
    switch (result)
    {
    case e_deferred_dma_result::pending:
        return {true, false, false, false};
    case e_deferred_dma_result::completed:
        return {false, true, true, false};
    case e_deferred_dma_result::rejected:
        return {false, false, false, chain};
    case e_deferred_dma_result::cancelled:
        return {false, false, false, false};
    }
    return {};
}
}
