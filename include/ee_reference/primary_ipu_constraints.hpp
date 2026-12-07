#pragma once

#include <ee_reference/primary_device_constraints.hpp>

namespace ee_reference::devices
{
// EE-HW v6.0 pp.21,182-186. Register width is the documented
// register size, not proof of acceptance of arbitrary bus accesses.
enum class e_specified_ipu_register { cmd,ctrl,bp,top };
struct s_specified_ipu_register
{
    std::uint32_t address;
    unsigned width_bits;
    std::uint64_t read_mask,write_mask;
    e_specified_register_access access;
    unsigned printed_page;
};

constexpr std::optional<s_specified_ipu_register> specified_ipu_register(e_specified_ipu_register reg)
{
    using a = e_specified_register_access;
    switch (reg)
    {
    case e_specified_ipu_register::cmd:
        return s_specified_ipu_register{0x10002000u,64u,0x80000000ffffffffull,0xffffffffull,a::read_write,183u};
    case e_specified_ipu_register::ctrl:
        return s_specified_ipu_register{0x10002010u,32u,0x87f3ffffull,0x47f30000ull,a::read_write,185u};
    case e_specified_ipu_register::bp:
        return s_specified_ipu_register{0x10002020u,32u,0x30f7full,0ull,a::read_only,186u};
    case e_specified_ipu_register::top:
        return s_specified_ipu_register{0x10002030u,64u,0x80000000ffffffffull,0ull,a::read_only,184u};
    }
    return {};
}

struct s_specified_ipu_data_read
{
    bool busy;
    std::uint32_t raw_data;
    std::optional<std::uint32_t> data;
    std::uint64_t outside_fields;
};

// CMD and TOP each have their own busy observation. The caller
// establishes whether the previous command supplies the result.
constexpr s_specified_ipu_data_read specified_ipu_data_read(std::uint64_t word,bool result_context)
{
    const bool busy = (word >> 63u) != 0ull;
    const auto data = static_cast<std::uint32_t>(word);
    return {busy,data,!busy && result_context ? std::optional<std::uint32_t>{data} : std::nullopt,
        word & ~0x80000000ffffffffull};
}

struct s_specified_ipu_ctrl
{
    unsigned input_qwords,output_qwords,cbp,idp,picture_type;
    bool error_code,start_code,alternate_scan,intra_vlc,nonlinear_scale,mpeg1,busy;
    bool input_count_documented,output_count_documented,picture_type_documented;
    std::optional<unsigned> dc_precision;
    std::uint32_t outside_fields;
};

constexpr s_specified_ipu_ctrl specified_ipu_ctrl(std::uint32_t word)
{
    const unsigned input = word & 15u;
    const unsigned output = (word >> 4u) & 15u;
    const unsigned idp = (word >> 16u) & 3u;
    const unsigned picture = (word >> 24u) & 7u;
    return {input,output,(word >> 8u) & 63u,idp,picture,
        (word & 0x4000u) != 0u,(word & 0x8000u) != 0u,(word & 0x100000u) != 0u,
        (word & 0x200000u) != 0u,(word & 0x400000u) != 0u,(word & 0x800000u) != 0u,
        (word & 0x80000000u) != 0u,input <= 8u,output <= 8u,picture >= 1u && picture <= 4u,
        idp < 3u ? std::optional<unsigned>{8u + idp} : std::nullopt,word & ~0x87f3ffffu};
}

struct s_specified_ipu_ctrl_write
{
    std::uint32_t configuration,outside_fields;
    bool reset_requested;
};

constexpr s_specified_ipu_ctrl_write specified_ipu_ctrl_write(std::uint32_t word)
{
    return {word & 0x07f30000u,word & ~0x47f30000u,(word & 0x40000000u) != 0u};
}

struct s_specified_ipu_bp
{
    unsigned bit_position,input_qwords,internal_qwords;
    std::uint32_t outside_fields;
    std::optional<unsigned> remaining_bits;
};

// Only for an observed suspended state. FP's encoding is known,
// not a proof that every encoded internal count occurs in silicon.
constexpr s_specified_ipu_bp specified_ipu_bp(std::uint32_t word,bool suspended)
{
    const unsigned bp = word & 127u;
    const unsigned input = (word >> 8u) & 15u;
    const unsigned internal = (word >> 16u) & 3u;
    const unsigned bits = (input + internal) * 128u;
    return {bp,input,internal,word & ~0x30f7fu,
        suspended && input <= 8u && bits >= bp ? std::optional<unsigned>{bits - bp} : std::nullopt};
}

struct s_specified_ipu_restart
{
    std::uint32_t madr,bclr_word;
};

constexpr std::optional<s_specified_ipu_restart> specified_ipu_restart(
    std::uint32_t madr,std::uint32_t bp_word,bool suspended)
{
    const auto bp = specified_ipu_bp(bp_word,suspended);
    const auto bytes = (bp.input_qwords + bp.internal_qwords) * 16u;
    if (!bp.remaining_bits || (madr & 15u) != 0u || madr < bytes)
    {
        return {};
    }
    return s_specified_ipu_restart{madr - bytes,bp.bit_position};
}

struct s_specified_ipu_command
{
    unsigned selector,printed_page;
    std::uint32_t option_mask,options,outside_options;
    std::optional<unsigned> forward_bits,minimum_input_bits,macroblocks,bit_position;
    std::optional<bool> forward_documented;
};

// EE-HW pp.188-199: option masks are not zero-bit requirements.
// Minimum input bits measure the supplied stream from its present
// position, including FB. Zero macroblock behavior is not inferred.
constexpr std::optional<s_specified_ipu_command> specified_ipu_command(std::uint32_t word)
{
    constexpr std::uint32_t masks[] = {0x7fu,0x0f1f003fu,0x0e1f003fu,0x0c00003fu,
        0x3fu,0x0800003fu,0u,0x0c0007ffu,0x0c0007ffu,0x01ff01ffu};
    constexpr unsigned pages[] = {188u,189u,191u,193u,194u,195u,196u,197u,198u,199u};
    const unsigned code = word >> 28u;
    if (code >= 10u)
    {
        return {};
    }
    s_specified_ipu_command result{};
    result.selector = code;
    result.printed_page = pages[code];
    result.option_mask = masks[code];
    result.options = word & masks[code];
    result.outside_options = (word & 0x0fffffffu) & ~masks[code];
    if (code == 0u)
    {
        result.bit_position = word & 127u;
    }
    if (code >= 1u && code <= 5u)
    {
        const unsigned fb = word & 63u;
        result.forward_bits = fb;
        result.forward_documented = fb <= 32u;
        if (fb <= 32u && (code == 3u || code == 4u || code == 5u))
        {
            result.minimum_input_bits = fb + (code == 5u ? 512u : 32u);
        }
    }
    if (code == 6u)
    {
        result.minimum_input_bits = 256u;
    }
    if (code == 7u || code == 8u)
    {
        result.macroblocks = word & 2047u;
    }
    return result;
}

// BCLR must be issued after the input DMA channel has stopped.
constexpr bool specified_ipu_bclr_context(bool toipu_active)
{
    return !toipu_active;
}

// EE-HW pp.175-176,185. Only caller-observed boundaries are
 // projected. Unmentioned register fields have no assigned value.
enum class e_specified_ipu_event { command_issued,ready_for_next,reset_completed,error_detected,start_detected };
struct s_specified_ipu_event
{
    std::uint32_t ctrl_set,ctrl_clear;
    bool abandon_decoding;
    std::optional<unsigned> interrupt_source;
};

constexpr std::optional<s_specified_ipu_event> specified_ipu_event(e_specified_ipu_event event)
{
    switch (event)
    {
    case e_specified_ipu_event::command_issued:
        return s_specified_ipu_event{0x80000000u,0xc000u,false,{}};
    case e_specified_ipu_event::ready_for_next:
        return s_specified_ipu_event{0u,0x80000000u,false,8u};
    case e_specified_ipu_event::reset_completed:
        return s_specified_ipu_event{0u,0x800000ffu,true,{}};
    case e_specified_ipu_event::error_detected:
        return s_specified_ipu_event{0x4000u,0u,false,{}};
    case e_specified_ipu_event::start_detected:
        return s_specified_ipu_event{0x8000u,0u,false,{}};
    }
    return {};
}

// EE-HW pp.23,175,182. Canonical addresses, not alias decoding.
struct s_specified_ipu_fifo
{
    std::uint32_t address;
    unsigned width_bits,capacity_qwords,dma_channel;
    e_specified_register_access access;
};

constexpr s_specified_ipu_fifo specified_ipu_fifo(bool input)
{
    return {input ? 0x10007010u : 0x10007000u,128u,8u,input ? 4u : 3u,
        input ? e_specified_register_access::write_only : e_specified_register_access::read_only};
}

// EE-HW pp.177-181,197-198. Logical complete macroblock sizes,
// not DMA chunking, FIFO occupancy, or a zero-MBC policy.
struct s_specified_ipu_conversion_size
{
    unsigned macroblocks,input_qwords,output_qwords;
    bool dither_requested,indexed_output;
    std::optional<bool> dither_effective;
};

constexpr std::optional<s_specified_ipu_conversion_size> specified_ipu_conversion_size(std::uint32_t word)
{
    const unsigned selector = word >> 28u;
    const unsigned count = word & 2047u;
    if ((selector != 7u && selector != 8u) || count == 0u)
    {
        return {};
    }
    const bool rgb16 = (word & 0x08000000u) != 0u;
    const bool dither = (word & 0x04000000u) != 0u;
    const bool indexed = selector == 8u && !rgb16;
    const unsigned input = selector == 7u ? 24u : 64u;
    const unsigned output = rgb16 ? 32u : indexed ? 8u : 64u;
    // CSC explicitly limits dithering to RGB16. PACK's INDX4
    // diagram includes the dither stage; do not infer its effect.
    return s_specified_ipu_conversion_size{count,count * input,count * output,dither,indexed,
        indexed && dither ? std::nullopt : std::optional<bool>{dither && rgb16}};
}
}
