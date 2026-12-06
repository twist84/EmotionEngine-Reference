#pragma once

#include <ee_reference/device_streams.hpp>
#include <ee_reference/irq_observations.hpp>

#include <set>
#include <vector>

namespace ee_reference::devices
{
enum class e_vif1_tte_policy { disabled, high64, zero_padded_qword };
enum class e_vif1_chain_error
{
    invalid_start, invalid_capture, unsupported_stall, cyclic_chain,
    tag_limit, byte_limit, address_overflow
};

struct s_vif1_chain_state
{
    std::uint32_t chcr{}, madr{}, qwc{}, tadr{};
    std::array<std::uint32_t,2> asr{};
    constexpr bool operator==(const s_vif1_chain_state&) const = default;
};

struct s_vif1_chain_plan
{
    s_vif1_chain_state before, after;
    std::vector<s_dma_capture_entry> tags;
    std::vector<std::uint8_t> bytes;
    e_vif1_tte_policy tte;
};

// Independent bounded flat-capture projection of a complete VIF1
// source chain. Explicit TTE candidates retain either the high 64
// bits or the pinned runtime's zero-padded qword. Do not infer that
// inserted zero words are harmless inside a partial VIF payload.
// No live RAM access, SPR translation, MFIFO or REFS scheduling.
inline std::expected<s_vif1_chain_plan,e_vif1_chain_error> plan_vif1_chain(
    std::span<const std::uint8_t> capture,std::uint32_t base,
    s_vif1_chain_state state,e_vif1_tte_policy tte,
    std::size_t max_tags = 4096u,std::size_t max_bytes = 1048576u)
{
    const bool tag_transfer = (state.chcr & 0x40u) != 0u;
    if ((state.chcr & 0x100u) == 0u || (state.chcr & 0xcu) != 4u ||
        (state.chcr & 1u) == 0u || (state.chcr & 0x30u) != 0u ||
        state.qwc != 0u || tag_transfer != (tte != e_vif1_tte_policy::disabled) ||
        (tte != e_vif1_tte_policy::disabled && tte != e_vif1_tte_policy::high64 &&
            tte != e_vif1_tte_policy::zero_padded_qword))
    {
        return std::unexpected(e_vif1_chain_error::invalid_start);
    }
    s_vif1_chain_plan plan{state,state,{},{},tte};
    std::set<std::array<std::uint32_t,4>> visited;
    s_dma_stack stack{state.asr,0u};
    const bool tie = (state.chcr & 0x80u) != 0u;
    for (std::size_t index = 0u; index < max_tags; ++index)
    {
        const auto key = std::array<std::uint32_t,4>{plan.after.tadr,stack.size,
            stack.size >= 1u ? stack.addresses[0] : 0u,
            stack.size >= 2u ? stack.addresses[1] : 0u};
        if (!visited.insert(key).second)
        {
            return std::unexpected(e_vif1_chain_error::cyclic_chain);
        }
        const auto entry = read_dma_capture_entry(capture,base,plan.after.tadr,stack,tie);
        if (!entry)
        {
            return std::unexpected(e_vif1_chain_error::invalid_capture);
        }
        if (entry->step.stall_control)
        {
            return std::unexpected(e_vif1_chain_error::unsupported_stall);
        }
        const auto end = std::uint64_t{entry->step.payload_address} + entry->payload_size;
        if (end > 0xffffffffu)
        {
            return std::unexpected(e_vif1_chain_error::address_overflow);
        }
        const std::size_t tag_bytes = tte == e_vif1_tte_policy::high64 ? 8u :
            tte == e_vif1_tte_policy::zero_padded_qword ? 16u : 0u;
        const auto remaining = max_bytes - plan.bytes.size();
        if (tag_bytes > remaining || entry->payload_size > remaining - tag_bytes)
        {
            return std::unexpected(e_vif1_chain_error::byte_limit);
        }
        if (tte == e_vif1_tte_policy::zero_padded_qword)
        {
            plan.bytes.insert(plan.bytes.end(),8u,0u);
        }
        if (tag_transfer)
        {
            for (unsigned byte = 0u; byte < 8u; ++byte)
            {
                plan.bytes.push_back(static_cast<std::uint8_t>(entry->tag.raw.high >> (8u * byte)));
            }
        }
        const auto payload = capture.subspan(entry->payload_offset,entry->payload_size);
        plan.bytes.insert(plan.bytes.end(),payload.begin(),payload.end());
        plan.tags.push_back(*entry);
        stack = entry->step.stack;
        plan.after.asr = stack.addresses;
        plan.after.chcr = (plan.after.chcr & 0x0000ffcfu) |
            (stack.size << 4u) | (static_cast<std::uint32_t>(entry->tag.raw.low) & 0xffff0000u);
        plan.after.madr = static_cast<std::uint32_t>(end);
        // For the empty-stack RET terminal, retain the pinned source
        // model's post-inline address rather than invent a return.
        plan.after.tadr = entry->step.next_tag.value_or(plan.after.madr);
        if (entry->step.terminal)
        {
            plan.after.chcr &= ~0x100u;
            return plan;
        }
    }
    return std::unexpected(e_vif1_chain_error::tag_limit);
}

struct s_vif1_chain_publication
{
    s_vif1_chain_state channel;
    std::uint32_t dstat;
    s_deferred_vif1_publication disposition;
};

// Read-only publication projection for a previously validated plan.
// Caller supplies the matching live snapshot and consumer disposition.
// Acceptance is not derived from packet size, EOP or VIF framing.
constexpr std::optional<s_vif1_chain_publication> project_vif1_chain_publication(
    const s_vif1_chain_plan& plan,s_vif1_chain_state current,
    std::uint32_t dstat,e_deferred_dma_result result)
{
    if (current != plan.before || plan.tags.empty() ||
        !plan.tags.back().step.terminal ||
        (result != e_deferred_dma_result::pending && result != e_deferred_dma_result::completed &&
            result != e_deferred_dma_result::rejected && result != e_deferred_dma_result::cancelled))
    {
        return {};
    }
    const auto disposition = observe_deferred_vif1_publication(result,true);
    return s_vif1_chain_publication{
        disposition.publish_channel ? plan.after : current,
        disposition.latch_channel_irq ? dstat | 2u : dstat,
        disposition};
}
}
