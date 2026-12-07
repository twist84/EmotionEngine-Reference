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
}
