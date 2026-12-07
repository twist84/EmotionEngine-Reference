#pragma once

#include <ee_reference/devices.hpp>
#include <ee_reference/irq_observations.hpp>

namespace ee_reference::devices
{
// EE-HW v6.0, pp.28-31. Only documented INTC fields are projected.
// A caller must supply an edge, not an asserted peripheral level.
constexpr std::uint32_t specified_intc_bits = 0x7fffu;

struct s_specified_intc_write
{
    s_intc_latches fields;
    std::uint32_t outside_fields;
};

constexpr s_specified_intc_write specified_intc_write(
    s_intc_latches prior, bool mask_register, std::uint32_t word)
{
    s_intc_latches fields{prior.status & specified_intc_bits,
        prior.mask & specified_intc_bits};
    if (mask_register)
    {
        fields.mask ^= word & specified_intc_bits;
    }
    else
    {
        fields.status &= ~(word & specified_intc_bits);
    }
    return {fields,word & ~specified_intc_bits};
}

struct s_specified_intc_edge
{
    s_intc_latches fields;
    bool newly_latched;
};

constexpr std::optional<s_specified_intc_edge> specified_intc_edge(
    s_intc_latches prior, unsigned source)
{
    if (source >= 15u)
    {
        return {};
    }
    const auto bit = std::uint32_t{1} << source;
    return s_specified_intc_edge{
        {(prior.status | bit) & specified_intc_bits,prior.mask & specified_intc_bits},
        (prior.status & bit) == 0u};
}

constexpr std::uint32_t specified_intc_pending(s_intc_latches fields)
{
    return fields.status & fields.mask & specified_intc_bits;
}

// EE-HW pp.34-39: register value observations, not bus access
// acceptance, clock scheduling or timer interrupt generation.
enum class e_specified_timer_register { count, mode, comp, hold };

struct s_specified_timer_register
{
    unsigned timer;
    e_specified_timer_register reg;
    std::uint32_t address;
    unsigned intc_cause;
    std::uint32_t documented_mask;
};

constexpr std::optional<s_specified_timer_register> specified_timer_register(
    unsigned timer, e_specified_timer_register reg)
{
    if (timer >= 4u)
    {
        return {};
    }
    unsigned offset = 0u;
    std::uint32_t mask = 0xffffu;
    switch (reg)
    {
    case e_specified_timer_register::count: break;
    case e_specified_timer_register::mode: offset = 16u; mask = 0xfffu; break;
    case e_specified_timer_register::comp: offset = 32u; break;
    case e_specified_timer_register::hold:
        if (timer >= 2u)
        {
            return {};
        }
        offset = 48u;
        break;
    default: return {};
    }
    return s_specified_timer_register{timer,reg,0x10000000u + timer * 0x800u + offset,
        9u + timer,mask};
}

struct s_specified_timer_mode
{
    s_timer_mode fields;
    std::uint32_t outside_fields;
    // The manual excludes HBLANK gate selection when HBLANK is
    // already the count clock. Do not invent behavior in that case.
    bool gate_selection_documented;
    std::optional<unsigned> bus_clock_divisor;
};

constexpr s_specified_timer_mode specified_timer_mode(std::uint32_t word)
{
    const auto fields = decode_timer_mode(word);
    return {fields,word & ~0xfffu,
        !fields.enable_gate || fields.gate_source || fields.clock_source != 3u,
        fields.clock_source == 3u ? std::nullopt :
            std::optional<unsigned>{1u << (4u * fields.clock_source)}};
}

// p.36 OVFF description names the equal flag in its clear sentence.
// The peer same-flag W1C policy is an explicit reconciliation candidate;
// the primary-only result is withheld when a write touches OVFF.
enum class e_timer_overflow_ack { unresolved, same_flag_candidate };

struct s_specified_timer_mode_write
{
    std::uint32_t controls;
    std::optional<std::uint32_t> flags;
    std::uint32_t outside_fields;
};

constexpr s_specified_timer_mode_write specified_timer_mode_write(
    std::uint32_t prior, std::uint32_t word,
    e_timer_overflow_ack policy = e_timer_overflow_ack::unresolved)
{
    std::optional<std::uint32_t> flags = (prior & 0xc00u) & ~(word & 0xc00u);
    if ((word & 0x800u) != 0u && policy == e_timer_overflow_ack::unresolved)
    {
        flags.reset();
    }
    return {word & 0x3ffu,flags,word & ~0xfffu};
}

// Caller supplies the actual SBUS interrupt event and counter sample;
// no sampling time or interrupt delivery is synthesized.
constexpr std::optional<std::uint16_t> specified_timer_hold_capture(
    unsigned timer, std::uint16_t counter, bool sbus_interrupt)
{
    if (timer >= 2u || !sbus_interrupt)
    {
        return {};
    }
    return counter;
}

// EE-HW v6.0 pp.64-66. Documented D_STAT fields, separate from
// the existing source-observed ten-channel completion projection.
inline constexpr std::uint32_t specified_dmac_status_bits = 0xe3ffu;
inline constexpr std::uint32_t specified_dmac_mask_bits = 0x63ff0000u;

struct s_specified_dmac_status_write
{
    std::uint32_t fields;
    std::uint32_t outside_fields;
};

constexpr s_specified_dmac_status_write specified_dmac_status_write(
    std::uint32_t prior, std::uint32_t word)
{
    const auto fields = prior & (specified_dmac_status_bits | specified_dmac_mask_bits);
    return {(fields & ~(word & specified_dmac_status_bits)) ^ (word & specified_dmac_mask_bits),
        word & ~(specified_dmac_status_bits | specified_dmac_mask_bits)};
}

// Return the contributing cause bits, not COP0 exception entry.
constexpr std::uint32_t specified_dmac_pending(std::uint32_t status)
{
    return (status & (status >> 16u) & 0x63ffu) | (status & 0x8000u);
}

constexpr bool specified_dmac_cpcond0(std::uint32_t pcr, std::uint32_t status)
{
    const auto selected = pcr & 0x3ffu;
    return (status & selected) == selected;
}

// Only the three predicates in the D_PCR formula. Peripheral readiness,
// suspension, arbitration and actual DMA execution are not inferred.
constexpr std::optional<bool> specified_dmac_channel_enabled(
    unsigned channel, std::uint32_t ctrl, std::uint32_t pcr, std::uint32_t chcr)
{
    if (channel >= 10u)
    {
        return {};
    }
    return (ctrl & 1u) != 0u && (chcr & 0x100u) != 0u &&
        ((pcr & 0x80000000u) == 0u || (pcr & (1u << (16u + channel))) != 0u);
}

struct s_specified_dmac_control
{
    bool dma_enabled, cycle_stealing;
    unsigned mfifo_selector, stall_source_selector, stall_drain_selector, release_selector;
    std::optional<unsigned> mfifo_channel, stall_source_channel, stall_drain_channel;
    std::optional<unsigned> release_bus_cycles;
    bool mfifo_selector_documented;
    std::uint32_t outside_fields;
};

constexpr s_specified_dmac_control specified_dmac_control(std::uint32_t word)
{
    const auto mfifo = (word >> 2u) & 3u;
    const auto source = (word >> 4u) & 3u;
    const auto drain = (word >> 6u) & 3u;
    const auto release = (word >> 8u) & 7u;
    constexpr unsigned sources[] = {0u,5u,8u,3u};
    constexpr unsigned drains[] = {0u,1u,2u,6u};
    return {(word & 1u) != 0u,(word & 2u) != 0u,mfifo,source,drain,release,
        mfifo >= 2u ? std::optional<unsigned>{mfifo - 1u} : std::nullopt,
        source != 0u ? std::optional<unsigned>{sources[source]} : std::nullopt,
        drain != 0u ? std::optional<unsigned>{drains[drain]} : std::nullopt,
        release < 6u ? std::optional<unsigned>{8u << release} : std::nullopt,
        mfifo != 1u,word & ~0x7ffu};
}

// EE-HW pp.68-69. Size and alignment only; no producer/consumer
// occupancy or physical memory accessibility is inferred.
struct s_specified_dmac_ring
{
    std::uint32_t base, mask, bytes;
};

constexpr std::optional<s_specified_dmac_ring> specified_dmac_ring(
    std::uint32_t base, std::uint32_t mask)
{
    if (((base | mask) & 0x8000000fu) != 0u)
    {
        return {};
    }
    const auto qwords_minus_one = mask >> 4u;
    if ((qwords_minus_one & (qwords_minus_one + 1u)) != 0u || (base & mask) != 0u)
    {
        return {};
    }
    return s_specified_dmac_ring{base,mask,mask + 16u};
}

enum class e_specified_dmac_register { ctrl, stat, pcr, sqwc, rbor, rbsr, stadr, enabler, enablew };
enum class e_specified_register_access { read_write, read_only, write_only };

struct s_specified_dmac_register
{
    std::uint32_t address, documented_mask;
    e_specified_register_access access;
    unsigned printed_page;
};

constexpr std::optional<s_specified_dmac_register> specified_dmac_register(e_specified_dmac_register reg)
{
    using a = e_specified_register_access;
    switch (reg)
    {
    case e_specified_dmac_register::ctrl: return s_specified_dmac_register{0x1000e000u,0x7ffu,a::read_write,64u};
    case e_specified_dmac_register::stat: return s_specified_dmac_register{0x1000e010u,0x63ffe3ffu,a::read_write,65u};
    case e_specified_dmac_register::pcr: return s_specified_dmac_register{0x1000e020u,0x83ff03ffu,a::read_write,66u};
    case e_specified_dmac_register::sqwc: return s_specified_dmac_register{0x1000e030u,0x00ff00ffu,a::read_write,67u};
    case e_specified_dmac_register::rbor: return s_specified_dmac_register{0x1000e050u,0x7ffffff0u,a::read_write,68u};
    case e_specified_dmac_register::rbsr: return s_specified_dmac_register{0x1000e040u,0x7ffffff0u,a::read_write,69u};
    case e_specified_dmac_register::stadr: return s_specified_dmac_register{0x1000e060u,0x7ffffff0u,a::read_write,70u};
    case e_specified_dmac_register::enabler: return s_specified_dmac_register{0x1000f520u,0x10000u,a::read_only,72u};
    case e_specified_dmac_register::enablew: return s_specified_dmac_register{0x1000f590u,0x10000u,a::write_only,71u};
    }
    return {};
}

enum class e_specified_dmac_channel_register { chcr, madr, qwc, tadr, asr0, asr1, sadr };

// EE-HW pp.73-79: register presence is channel-specific.
// The mask describes documented variable fields, not accepted access widths.
constexpr std::optional<s_specified_dmac_register> specified_dmac_channel_register(
    unsigned channel, e_specified_dmac_channel_register reg)
{
    constexpr std::uint32_t bases[] = {0x10008000u,0x10009000u,0x1000a000u,0x1000b000u,
        0x1000b400u,0x1000c000u,0x1000c400u,0x1000c800u,0x1000d000u,0x1000d400u};
    if (channel >= 10u)
    {
        return {};
    }
    unsigned offset = 0u;
    unsigned page = 74u;
    std::uint32_t mask = 0xffff01fdu;
    switch (reg)
    {
    case e_specified_dmac_channel_register::chcr: break;
    case e_specified_dmac_channel_register::madr:
        offset = 16u; page = 75u; mask = channel >= 8u ? 0x7ffffff0u : 0xfffffff0u;
        break;
    case e_specified_dmac_channel_register::qwc:
        offset = 32u; page = 79u; mask = 0xffffu;
        break;
    case e_specified_dmac_channel_register::tadr:
        if (channel != 0u && channel != 1u && channel != 2u && channel != 4u && channel != 6u && channel != 9u)
        {
            return {};
        }
        offset = 48u; page = 76u; mask = 0xfffffff0u;
        break;
    case e_specified_dmac_channel_register::asr0:
    case e_specified_dmac_channel_register::asr1:
        if (channel >= 3u)
        {
            return {};
        }
        offset = reg == e_specified_dmac_channel_register::asr0 ? 64u : 80u;
        page = 77u; mask = 0xfffffff0u;
        break;
    case e_specified_dmac_channel_register::sadr:
        if (channel < 8u)
        {
            return {};
        }
        offset = 128u; page = 78u; mask = 0x3ff0u;
        break;
    default: return {};
    }
    return s_specified_dmac_register{bases[channel] + offset,mask,
        e_specified_register_access::read_write,page};
}

// EE-HW pp.74,79-80: raw start-field observations only, not a
// complete channel/direction/mode legality check.
struct s_specified_dmac_start_fields
{
    unsigned mode, stack_depth;
    bool mode_documented, stack_depth_documented, nonzero_count_required;
    bool count_restriction_satisfied;
    bool direction_field_effective;
    std::uint32_t outside_chcr_fields, outside_qwc_fields;
};

constexpr std::optional<s_specified_dmac_start_fields> specified_dmac_start_fields(
    unsigned channel, std::uint32_t chcr, std::uint32_t qwc)
{
    if (channel >= 10u)
    {
        return {};
    }
    const auto mode = (chcr >> 2u) & 3u;
    const auto depth = (chcr >> 4u) & 3u;
    const bool requires_count = mode == 0u || mode == 2u;
    return s_specified_dmac_start_fields{mode,depth,mode != 3u,depth != 3u,requires_count,
        !requires_count || (qwc & 0xffffu) != 0u,channel == 1u || channel == 7u,
        chcr & ~0xffff01fdu,qwc & ~0xffffu};
}

// EE-HW pp.42-43,46,48,57,59-61,73. Separate direction namespaces
// from the three CHCR modes. Do not infer peripheral readiness.
enum class e_specified_dma_chain { source, destination };
enum class e_specified_dma_tag_stop { none, before_payload, after_payload };
struct s_specified_dma_tag_constraints
{
    bool channel_documented, id_documented, priority_documented;
    bool address_aligned, scratchpad_field_documented;
    bool mfifo_configuration_documented, mfifo_packet_end_restricted;
    bool stall_tag, tag_interrupt;
    e_specified_dma_tag_stop stop;
    std::uint32_t payload_bytes;
    std::uint64_t outside_fields;
};

constexpr std::optional<s_specified_dma_tag_constraints> specified_dma_tag_constraints(
    unsigned channel,e_specified_dma_chain chain,std::uint64_t low,
    unsigned stack_depth,bool tie,bool mfifo,bool producer_packet_end)
{
    if (channel >= 10u || stack_depth > 2u ||
        (chain != e_specified_dma_chain::source && chain != e_specified_dma_chain::destination))
    {
        return {};
    }
    const bool source = chain == e_specified_dma_chain::source;
    const unsigned id = static_cast<unsigned>((low >> 28u) & 7u);
    const unsigned pce = static_cast<unsigned>((low >> 26u) & 3u);
    const bool irq = tie && (low & 0x80000000ull) != 0u;
    const bool channel_ok = source ? ((0x257u >> channel) & 1u) != 0u :
        channel == 5u || channel == 8u;
    const bool mfifo_ok = !mfifo || (source && (channel == 1u || channel == 2u));
    bool id_ok = source ? ((id != 4u || channel == 1u || channel == 2u || channel == 6u) &&
        ((id != 5u && id != 6u) || channel < 3u)) : id == 0u || id == 1u || id == 7u;
    if (mfifo)
    {
        id_ok = id_ok && source && (id == 0u || id == 1u || id == 3u || id == 4u || id == 7u);
    }
    const bool overflow = source && id == 5u && stack_depth == 2u;
    const bool terminal = id == 7u || (source && (id == 0u || (id == 6u && stack_depth == 0u)));
    // Only documented tag termination/undefined-ID observations. Do not
    // predict an outcome for an unsupported channel or MFIFO setup.
    auto stop = e_specified_dma_tag_stop::none;
    if (channel_ok && mfifo_ok)
    {
        if (!id_ok || overflow)
        {
            stop = e_specified_dma_tag_stop::before_payload;
        }
        else if (terminal || irq)
        {
            stop = e_specified_dma_tag_stop::after_payload;
        }
    }
    return s_specified_dma_tag_constraints{channel_ok,id_ok,pce != 1u,
        (low & 0xf00000000ull) == 0u,
        (low >> 63u) == 0u || channel < 8u,mfifo_ok,
        mfifo && producer_packet_end && (id == 0u || id == 3u || id == 4u),
        source ? id == 4u : id == 0u,irq,stop,
        static_cast<std::uint32_t>(low & 0xffffu) * 16u,
        low & 0x0000000003ff0000ull};
}

// EE-HW pp.50,67. Only complete rows with nonzero transfer size;
// no trailing skip/address publication or scratchpad wrap inferred.
struct s_specified_dma_interleave
{
    unsigned transfer_qwords, skip_qwords, rows;
    std::uint64_t payload_bytes, memory_span_bytes;
};

constexpr std::optional<s_specified_dma_interleave> specified_dma_interleave(
    unsigned channel,std::uint32_t qwc,std::uint32_t sqwc)
{
    const unsigned count = qwc & 0xffffu;
    const unsigned transfer = (sqwc >> 16u) & 0xffu;
    const unsigned skip = sqwc & 0xffu;
    if ((channel != 8u && channel != 9u) || count == 0u ||
        transfer == 0u || count % transfer != 0u)
    {
        return {};
    }
    const auto rows = count / transfer;
    return s_specified_dma_interleave{transfer,skip,rows,std::uint64_t{count} * 16u,
        (std::uint64_t{count} + std::uint64_t{rows - 1u} * skip) * 16u};
}

// EE-HW p.52. Both addresses are byte addresses; compare eight qwords
// using wide arithmetic. Caller supplies a targeted drain-slice check.
constexpr std::optional<bool> specified_dma_stall_slice(
    unsigned source,unsigned drain,std::uint32_t madr,std::uint32_t stadr)
{
    if ((source != 3u && source != 5u && source != 8u) ||
        (drain != 1u && drain != 2u && drain != 6u) ||
        (source == 5u && drain == 6u) || ((madr | stadr) & 0x8000000fu) != 0u)
    {
        return {};
    }
    return std::uint64_t{madr} + 128u > stadr;
}

// EE-HW pp.55-56: event is observed by caller. No event generation,
// peripheral acceptance, timing or interrupt delivery is synthesized.
enum class e_specified_dma_event { terminal, stack_overflow, undefined_tag,
    tag_interrupt, bus_error, stall, mfifo_empty, resumed };
struct s_specified_dma_event_state
{
    std::uint32_t chcr, dstat;
};
constexpr std::optional<s_specified_dma_event_state> specified_dma_event(
    unsigned channel,s_specified_dma_event_state prior,e_specified_dma_event event)
{
    if (channel >= 10u || (prior.chcr & 0x100u) == 0u)
    {
        return {};
    }
    switch (event)
    {
    case e_specified_dma_event::terminal:
    case e_specified_dma_event::stack_overflow:
    case e_specified_dma_event::undefined_tag:
    case e_specified_dma_event::tag_interrupt:
    case e_specified_dma_event::bus_error:
        prior.chcr &= ~0x100u;
        prior.dstat |= 1u << channel;
        if (event == e_specified_dma_event::bus_error)
        {
            prior.dstat |= 0x8000u;
        }
        break;
    case e_specified_dma_event::stall:
        if (channel != 1u && channel != 2u && channel != 6u)
        {
            return {};
        }
        prior.dstat |= 0x2000u;
        break;
    case e_specified_dma_event::mfifo_empty:
        if (channel != 1u && channel != 2u)
        {
            return {};
        }
        prior.dstat |= 0x4000u;
        break;
    case e_specified_dma_event::resumed:
        break;
    default: return {};
    }
    return prior;
}

// EE-HW pp.62,74: check supplied checkpoints of the documented stop
// procedure. This is not proof that an actual DMA channel is quiescent.
constexpr bool specified_dma_stop_sequence(bool interrupts_disabled,
    std::uint32_t original_enabler,std::uint32_t hold_write,
    unsigned uncached_reads,std::uint32_t restored_enable)
{
    return interrupts_disabled && hold_write == (original_enabler | 0x10000u) &&
        uncached_reads >= 2u && restored_enable == original_enabler;
}

// EE-HW v6.0 pp.87-89,103-123. Availability and framing are
// independent of runtime handler support and execution acceptance.
enum class e_specified_vif_availability { documented, other_unit, conflicting, unspecified };

struct s_specified_vif_command
{
    e_specified_vif_availability availability;
    unsigned printed_page;
    unsigned immediate_used_mask;
    bool num_used;
    std::optional<unsigned> payload_words;
    unsigned payload_alignment_bytes;
    std::optional<bool> payload_aligned;
    std::optional<unsigned> micro_address_bytes;
    bool waits_for_micro_end, waits_for_path1_path2, waits_for_path3_request_end;
    bool waits_for_path3_image_end, continuation;
    bool irq_requested;
    std::optional<bool> irq_stalls;
    bool mode_documented;
};

constexpr std::optional<unsigned> specified_vif_unpack_source_bytes(unsigned format)
{
    if (format >= 16u)
    {
        return {};
    }
    if (format == 15u)
    {
        return 2u;
    }
    const unsigned vl = format & 3u;
    if (vl == 3u)
    {
        return {};
    }
    return ((format >> 2u) + 1u) * (4u >> vl);
}

constexpr std::optional<s_vif_payload> specified_vif_unpack_payload(
    unsigned format,unsigned raw_num,s_vif_cycle cycle)
{
    const auto bytes = specified_vif_unpack_source_bytes(format);
    // The ordinary nonzero-cycle case only. Do not generalize the
    // source-observed zero-cycle convention into primary evidence.
    if (!bytes || raw_num > 255u || cycle.cl == 0u || cycle.cl > 255u ||
        cycle.wl == 0u || cycle.wl > 255u)
    {
        return {};
    }
    const unsigned num = raw_num == 0u ? 256u : raw_num;
    const unsigned tail = num % cycle.wl;
    const unsigned consumed = cycle.cl >= cycle.wl ? num :
        num / cycle.wl * cycle.cl + (tail < cycle.cl ? tail : cycle.cl);
    return s_vif_payload{(consumed * *bytes + 3u) / 4u,consumed};
}

constexpr std::optional<s_specified_vif_command> specified_vif_command(
    unsigned unit,std::uint32_t word,std::optional<std::uint64_t> command_byte_offset = {},
    std::optional<s_vif_cycle> cycle = {})
{
    if (unit > 1u)
    {
        return {};
    }
    const auto code = decode_vif(word);
    using availability = e_specified_vif_availability;
    s_specified_vif_command result{};
    result.availability = availability::documented;
    result.payload_words = 0u;
    result.payload_alignment_bytes = 4u;
    result.irq_requested = code.irq;
    result.irq_stalls = code.irq;
    result.mode_documented = true;
    bool vif1_only = false;
    switch (code.command)
    {
    case 0x00u: result.printed_page = 103u; break;
    case 0x01u: result.printed_page = 104u; result.immediate_used_mask = 0xffffu; break;
    case 0x02u: result.printed_page = 105u; result.immediate_used_mask = 0x3ffu; vif1_only = true; break;
    case 0x03u: result.printed_page = 106u; result.immediate_used_mask = 0x3ffu; vif1_only = true; break;
    case 0x04u: result.printed_page = 107u; result.immediate_used_mask = 0x3ffu; break;
    case 0x05u:
        result.printed_page = 108u;
        result.immediate_used_mask = 3u;
        result.mode_documented = (code.immediate & 3u) != 3u;
        break;
    case 0x06u: result.printed_page = 109u; result.immediate_used_mask = 0x8000u; vif1_only = true; break;
    case 0x07u:
        result.printed_page = 110u;
        result.immediate_used_mask = 0xffffu;
        // MARK's table says no stall; the following boilerplate says
        // subsequent non-MARK processing stalls. Preserve the conflict.
        if (code.irq)
        {
            result.irq_stalls.reset();
        }
        break;
    case 0x10u: result.printed_page = 111u; result.waits_for_micro_end = true; break;
    case 0x11u:
        result.printed_page = 112u;
        vif1_only = true;
        result.waits_for_micro_end = result.waits_for_path1_path2 = true;
        break;
    case 0x13u:
        result.printed_page = 113u;
        vif1_only = true;
        result.waits_for_micro_end = result.waits_for_path1_path2 = result.waits_for_path3_request_end = true;
        break;
    case 0x14u:
    case 0x15u:
        result.printed_page = code.command == 0x14u ? 114u : 116u;
        result.immediate_used_mask = 0xffffu;
        result.micro_address_bytes = code.immediate * 8u;
        result.waits_for_micro_end = true;
        result.waits_for_path1_path2 = code.command == 0x15u;
        // The p.87 summary says VIF1 only; p.116 table says both.
        if (code.command == 0x15u && unit == 0u)
        {
            result.availability = availability::conflicting;
        }
        break;
    case 0x17u:
        result.printed_page = 115u;
        result.continuation = result.waits_for_micro_end = true;
        break;
    case 0x20u: result.printed_page = 117u; result.payload_words = 1u; break;
    case 0x30u: result.printed_page = 118u; result.payload_words = 4u; break;
    case 0x31u: result.printed_page = 119u; result.payload_words = 4u; break;
    case 0x4au:
        result.printed_page = 120u;
        result.immediate_used_mask = 0xffffu;
        result.num_used = true;
        result.payload_words = (code.num == 0u ? 256u : code.num) * 2u;
        result.payload_alignment_bytes = 8u;
        result.micro_address_bytes = code.immediate * 8u;
        result.waits_for_micro_end = true;
        break;
    case 0x50u:
    case 0x51u:
        result.printed_page = code.command == 0x50u ? 121u : 122u;
        result.immediate_used_mask = 0xffffu;
        result.payload_words = (code.immediate == 0u ? 65536u : code.immediate) * 4u;
        result.payload_alignment_bytes = 16u;
        result.waits_for_path3_image_end = code.command == 0x51u;
        vif1_only = true;
        break;
    default:
        if (code.is_unpack() && specified_vif_unpack_source_bytes(code.command & 15u))
        {
            result.printed_page = 123u;
            result.num_used = true;
            // USN applies to 8/16-bit formats; FLG belongs to VIF1.
            const auto vl = code.command & 3u;
            result.immediate_used_mask = 0x3ffu | (vl == 1u || vl == 2u ? 0x4000u : 0u) |
                (unit == 1u ? 0x8000u : 0u);
            const auto payload = cycle ? specified_vif_unpack_payload(code.command & 15u,code.num,*cycle) : std::nullopt;
            result.payload_words = payload ? std::optional<unsigned>{payload->words} : std::nullopt;
        }
        else
        {
            result.availability = availability::unspecified;
            result.payload_words.reset();
            result.irq_stalls.reset();
        }
        break;
    }
    if (vif1_only && unit == 0u)
    {
        result.availability = availability::other_unit;
    }
    if (result.availability != availability::unspecified && command_byte_offset)
    {
        // Modulo arithmetic avoids overflow at the end of uint64.
        const auto alignment = result.payload_alignment_bytes;
        result.payload_aligned = (*command_byte_offset % 4u == 0u) &&
            ((*command_byte_offset % alignment + 4u) % alignment == 0u);
    }
    return result;
}

// EE-HW pp.140,143-144. FQC is a field observation, not an estimate
// of a live FIFO. VIF1's FDR is writable; VIF0 has no such field.
struct s_specified_vif_status
{
    std::uint32_t fields,outside_fields,writable_mask;
    unsigned fifo_qwords,fifo_capacity;
    bool fifo_count_documented;
};

constexpr std::optional<s_specified_vif_status> specified_vif_status(unsigned unit,std::uint32_t word)
{
    if (unit > 1u)
    {
        return {};
    }
    const std::uint32_t mask = unit == 0u ? 0x0f003f47u : 0x1f803fcfu;
    const unsigned capacity = unit == 0u ? 8u : 16u;
    const unsigned count = (word >> 24u) & (unit == 0u ? 15u : 31u);
    return s_specified_vif_status{word & mask,word & ~mask,unit == 0u ? 0u : 0x800000u,
        count,capacity,count <= capacity};
}

// EE-HW pp.141,145. Observe requested actions independently.
// Simultaneous reset/break/stop/cancel priority is not established.
struct s_specified_vif_fbrst
{
    bool reset,force_break,stop,cancel;
    std::optional<std::uint32_t> status_after_cancel;
    std::uint32_t outside_fields;
};

constexpr s_specified_vif_fbrst specified_vif_fbrst(std::uint32_t prior_status,std::uint32_t word)
{
    const bool cancel = (word & 8u) != 0u;
    return {(word & 1u) != 0u,(word & 2u) != 0u,(word & 4u) != 0u,cancel,
        cancel && (word & 7u) == 0u ? std::optional<std::uint32_t>{prior_status & ~0x3f00u} : std::nullopt,
        word & ~15u};
}

// EE-HW pp.124-146. The stopped-state condition is an explicit
// prerequisite for EE access to the VIF data-register bank.
enum class e_specified_vif_register
{
    stat, fbrst, err, mark, cycle, mode, num, mask, code, itops,
    base, ofst, tops, itop, top, r0, r1, r2, r3, c0, c1, c2, c3
};
struct s_specified_vif_register
{
    std::uint32_t address, documented_mask, writable_mask;
    unsigned printed_page;
    e_specified_register_access access;
    bool requires_stopped;
    bool width_conflict;
};

constexpr std::optional<s_specified_vif_register> specified_vif_register(
    unsigned unit,e_specified_vif_register reg)
{
    if (unit > 1u)
    {
        return {};
    }
    using a = e_specified_register_access;
    const auto base = 0x10003800u + unit * 0x400u;
    const auto field = static_cast<unsigned>(reg);
    if (field >= 23u || (unit == 0u && (field == 10u || field == 11u ||
        field == 12u || field == 14u)))
    {
        return {};
    }
    constexpr unsigned offsets[] = {0x00u,0x10u,0x20u,0x30u,0x40u,0x50u,
        0x60u,0x70u,0x80u,0x90u,0xa0u,0xb0u,0xc0u,0xd0u,0xe0u,
        0x100u,0x110u,0x120u,0x130u,0x140u,0x150u,0x160u,0x170u};
    constexpr unsigned pages[] = {140u,141u,142u,136u,127u,129u,137u,128u,
        139u,131u,132u,133u,135u,130u,134u,125u,125u,125u,125u,
        126u,126u,126u,126u};
    constexpr std::uint32_t masks[] = {0x0f003f47u,15u,7u,0xffffu,0xffffu,
        3u,0xffu,0xffffffffu,0xffffffffu,0x3ffu,0x3ffu,0x3ffu,0x3ffu,
        0x3ffu,0x3ffu,0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,
        0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu};
    const auto mask = field == 0u && unit == 1u ? 0x1f803fcfu : masks[field];
    const auto writable = field == 0u ? (unit == 1u ? 0x800000u : 0u) :
        field <= 3u ? mask : 0u;
    const auto page = unit == 1u && field <= 2u ? (field == 0u ? 143u : pages[field] + 4u) :
        unit == 1u && field == 6u ? 138u : pages[field];
    return s_specified_vif_register{base + offsets[field],mask,writable,page,
        field == 1u ? a::write_only : writable != 0u ? a::read_write : a::read_only,
        field >= 3u,unit == 1u && field == 6u};
}

// Absent stopped-state context is not permission or a refusal.
constexpr std::optional<bool> specified_vif_register_access(
    const s_specified_vif_register& reg,bool write,std::optional<bool> stopped)
{
    if ((write && reg.access == e_specified_register_access::read_only) ||
        (!write && reg.access == e_specified_register_access::write_only))
    {
        return false;
    }
    return reg.requires_stopped ? stopped : std::optional<bool>{true};
}

// EE-HW pp.95-98,128. Write-cycle index is one-based.
// Select only the source, not the unknown decompressed lane value.
enum class e_specified_vif_mask_source { data, row, column, protect };
struct s_specified_vif_mask_lane
{
    e_specified_vif_mask_source source;
    unsigned register_index;
};

constexpr std::optional<s_specified_vif_mask_lane> specified_vif_mask_lane(
    std::uint32_t mask,bool enabled,unsigned write_cycle,unsigned lane)
{
    if (write_cycle == 0u || lane >= 4u)
    {
        return {};
    }
    const auto row = write_cycle >= 4u ? 3u : write_cycle - 1u;
    const auto source = static_cast<e_specified_vif_mask_source>(
        enabled ? (mask >> (8u * row + 2u * lane)) & 3u : 0u);
    return s_specified_vif_mask_lane{source,
        source == e_specified_vif_mask_source::column ? row : lane};
}

struct s_specified_vif_error_mask
{
    bool command_irq_masked, tag_mismatch_masked, undefined_code_as_nop;
    bool tag_mismatch_warning, v3_16_warning;
    std::uint32_t outside_fields;
};

// EE-HW pp.142,146: warnings are documented configuration advice,
// not an assertion that an error is currently present.
constexpr s_specified_vif_error_mask specified_vif_error_mask(std::uint32_t err,bool v3_16)
{
    return {(err & 1u) != 0u,(err & 2u) != 0u,(err & 4u) != 0u,
        (err & 2u) == 0u,v3_16 && (err & 4u) == 0u,err & ~7u};
}

struct s_specified_vif_mark
{
    std::uint32_t mark,status;
};

// EE-HW pp.110,136,140,144. An EE write requires stopped context;
// a caller-observed MARK detection is a distinct event.
constexpr std::optional<s_specified_vif_mark> specified_vif_mark(
    std::uint32_t status,std::uint32_t value,bool ee_write,std::optional<bool> stopped = {})
{
    if (ee_write && stopped != true)
    {
        return {};
    }
    return s_specified_vif_mark{value & 0xffffu,
        ee_write ? status & ~0x40u : status | 0x40u};
}

// EE-HW pp.99,130-135,143. The post-toggle DBF interpretation is
// supported by the DBF field table. Do not invent overflow wrapping.
struct s_specified_vif_launch
{
    unsigned itop,xitop,top;
    std::optional<unsigned> tops;
    bool dbf;
};

constexpr std::optional<s_specified_vif_launch> specified_vif_launch(
    unsigned unit,unsigned itops,unsigned base,unsigned offset,unsigned tops,bool dbf)
{
    if (unit > 1u || itops > 1023u || base > 1023u || offset > 1023u || tops > 1023u)
    {
        return {};
    }
    if (unit == 0u)
    {
        return s_specified_vif_launch{itops,itops & 0xffu,0u,std::nullopt,false};
    }
    const unsigned next = dbf ? base : base + offset;
    return s_specified_vif_launch{itops,itops,tops,
        next <= 1023u ? std::optional<unsigned>{next} : std::nullopt,!dbf};
}
}
