#pragma once

#include <ee_reference/vif_transport.hpp>
#include <ee_reference/gif_execution.hpp>

namespace ee_reference::devices
{
enum class e_vif_direct_error { stale_frame, unsupported_command, invalid_disposition, gif_rejected };
struct s_vif_direct_observation
{
    unsigned command;
    std::size_t payload_bytes;
    bool published;
    std::optional<s_gif_batch> candidate;
    std::optional<e_gif_batch_error> gif_error;
};

// Compose a current VIF1 DIRECT/DIRECTHL frame with an explicitly
// ordered PATH2 batch. The caller owns GIF readiness and arbitration.
// Replan against the current bytes/cursor; no cached batch is trusted.
// A partial GIF packet may remain open after VIF frame acceptance.
// No inferred DMA completion, IRQ, GS register publication or physical
// distinction between DIRECT and DIRECTHL admission timing.
inline std::expected<s_vif_direct_observation,e_vif_direct_error> settle_vif_direct(
    c_vif_transport& transport,const s_vif_packet_state& vif,
    const s_vif_transport_frame& receipt,s_gif_context& gif,
    e_vif_external_disposition disposition,e_gif_boundary boundary=e_gif_boundary::tag)
{
    using e=e_vif_direct_error;
    using d=e_vif_external_disposition;
    const auto current=transport.front(vif);
    if (!current || current->stream_offset!=receipt.stream_offset ||
        current->raw!=receipt.raw || current->bytes!=receipt.bytes)
    {
        return std::unexpected(e::stale_frame);
    }
    const auto code=decode_vif(current->raw);
    if (code.irq || (code.command!=0x50u && code.command!=0x51u) ||
        !transport.settle_external(*current,vif,d::pending))
    {
        return std::unexpected(e::unsupported_command);
    }
    if (disposition!=d::pending && disposition!=d::accepted &&
        disposition!=d::rejected && disposition!=d::cancelled)
    {
        return std::unexpected(e::invalid_disposition);
    }
    const auto payload=transport.pending_bytes().subspan(4u,current->bytes-4u);
    const s_gif_segment segment{2u,payload};
    auto plan=plan_gif_batch(gif,std::span(&segment,1u),boundary);
    s_vif_direct_observation result{code.command,payload.size(),false,{},{}};
    if (!plan)
    {
        result.gif_error=plan.error();
        return result;
    }
    result.candidate=std::move(*plan);
    if (disposition==d::accepted)
    {
        if (!transport.settle_external(*current,vif,d::accepted))
        {
            return std::unexpected(e::stale_frame);
        }
        gif=result.candidate->after;
        result.published=true;
    }
    return result;
}
}
