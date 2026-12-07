#pragma once

#include <ee_reference/gs_address.hpp>
#include <ee_reference/primary_device_constraints.hpp>

namespace ee_reference::devices
{
// GS-HW v6.0 pp.73-77,101. Independent transfer-format fields;
// not a new swizzle, VRAM allocation or transfer-execution model.
struct s_specified_gs_transfer_format
{
    unsigned pixel_bits,start_x_multiple,width_multiple;
    bool download_documented;
};

constexpr std::optional<s_specified_gs_transfer_format> specified_gs_transfer_format(unsigned psm)
{
    switch (psm)
    {
    case 0x00u: case 0x30u: return s_specified_gs_transfer_format{32u,1u,2u,true};
    case 0x01u: case 0x31u: return s_specified_gs_transfer_format{24u,1u,8u,true};
    case 0x02u: case 0x0au: case 0x32u: case 0x3au:
        return s_specified_gs_transfer_format{16u,1u,4u,true};
    case 0x13u: case 0x1bu: return s_specified_gs_transfer_format{8u,2u,8u,true};
    case 0x14u: case 0x24u: case 0x2cu: return s_specified_gs_transfer_format{4u,4u,8u,false};
    default: return {};
    }
}

struct s_specified_gs_transfer
{
    bool source_used,destination_used,deactivated;
    std::optional<bool> source_format_documented,destination_format_documented;
    std::optional<bool> matching_depth,source_x_aligned,destination_x_aligned,width_aligned;
    std::optional<std::uint64_t> payload_bits;
    std::optional<bool> download_dma_size_aligned,download_io_size_aligned;
};

constexpr std::optional<s_specified_gs_transfer> specified_gs_transfer(
    const s_gs_transfer_descriptor& transfer)
{
    if (transfer.direction > 3u || transfer.width > 4095u || transfer.height > 4095u ||
        transfer.order > 3u)
    {
        return {};
    }
    s_specified_gs_transfer result{};
    result.deactivated = transfer.direction == 3u;
    if (result.deactivated)
    {
        return result;
    }
    result.source_used = transfer.direction != 0u;
    result.destination_used = transfer.direction != 1u;
    const auto source = specified_gs_transfer_format(transfer.source.psm);
    const auto destination = specified_gs_transfer_format(transfer.destination.psm);
    if ((result.source_used && (transfer.source_x >= 2048u || transfer.source_y >= 2048u ||
        transfer.source.base_block >= 16384u || transfer.source.width_raw >= 64u)) ||
        (result.destination_used && (transfer.destination_x >= 2048u || transfer.destination_y >= 2048u ||
        transfer.destination.base_block >= 16384u || transfer.destination.width_raw >= 64u)))
    {
        return {};
    }
    if (result.source_used)
    {
        result.source_format_documented = source.has_value() &&
            (transfer.direction != 1u || source->download_documented);
    }
    if (result.destination_used)
    {
        result.destination_format_documented = destination.has_value();
    }
    if (transfer.direction == 2u && source && destination)
    {
        result.matching_depth = source->pixel_bits == destination->pixel_bits;
        result.source_x_aligned = transfer.source_x % source->start_x_multiple == 0u;
    }
    if (result.destination_used && destination)
    {
        result.destination_x_aligned = transfer.destination_x % destination->start_x_multiple == 0u;
        result.width_aligned = transfer.width % destination->width_multiple == 0u;
        if (transfer.direction == 2u && source)
        {
            result.width_aligned = *result.width_aligned &&
                transfer.width % source->width_multiple == 0u;
        }
    }
    const auto format = transfer.direction == 1u ? source : destination;
    // Zero-size behavior is not inferred. Keep size separate from
    // format restrictions, and never interpret rounded padding as data.
    if (format && transfer.width != 0u && transfer.height != 0u &&
        (transfer.direction != 2u || result.matching_depth == true))
    {
        result.payload_bits = std::uint64_t{transfer.width} * transfer.height * format->pixel_bits;
        if (transfer.direction == 1u)
        {
            result.download_dma_size_aligned = *result.payload_bits % 1024u == 0u;
            result.download_io_size_aligned = *result.payload_bits % 128u == 0u;
        }
    }
    return result;
}

// GS-HW pp.74-75. Upper-left coordinate plus explicit scan index;
// host transfers always use forward order. No physical pixel address.
constexpr std::optional<unsigned> specified_gs_transfer_coordinate(unsigned start,unsigned offset)
{
    if (start >= 2048u || offset >= 4096u)
    {
        return {};
    }
    return (start + offset) % 2048u;
}

enum class e_specified_gs_transfer_register { bitbltbuf,trxpos,trxreg,trxdir,hwreg };
struct s_specified_gs_register
{
    unsigned address;
    std::uint64_t documented_mask;
    e_specified_register_access access;
    unsigned printed_page;
};

constexpr std::optional<s_specified_gs_register> specified_gs_transfer_register(
    e_specified_gs_transfer_register reg)
{
    using a = e_specified_register_access;
    switch (reg)
    {
    case e_specified_gs_transfer_register::bitbltbuf:
        return s_specified_gs_register{0x50u,0x3f3f3fff3f3f3fffull,a::write_only,101u};
    case e_specified_gs_transfer_register::trxpos:
        return s_specified_gs_register{0x51u,0x1fff07ff07ff07ffull,a::write_only,133u};
    case e_specified_gs_transfer_register::trxreg:
        return s_specified_gs_register{0x52u,0x00000fff00000fffull,a::write_only,134u};
    case e_specified_gs_transfer_register::trxdir:
        return s_specified_gs_register{0x53u,3ull,a::write_only,132u};
    case e_specified_gs_transfer_register::hwreg:
        return s_specified_gs_register{0x54u,0xffffffffffffffffull,a::write_only,111u};
    }
    return {};
}

// Caller supplies the effective configuration and actual activation,
// not inferred from raw TRXDIR alone.
constexpr bool specified_gs_hwreg_enabled(unsigned direction,bool active,bool effective_configuration)
{
    return direction == 0u && active && effective_configuration;
}

struct s_specified_gs_trxdir_write
{
    bool ends_prior_transfer,requests_start,deactivates;
    unsigned direction;
};
constexpr s_specified_gs_trxdir_write specified_gs_trxdir_write(std::uint64_t word,bool active)
{
    const unsigned direction = static_cast<unsigned>(word & 3u);
    return {active,direction != 3u,direction == 3u,direction};
}

// GS-HW pp.77,144. Switching requires an empty FIFO; read/write of
// the privileged port remains distinct from the general-purpose port.
constexpr std::optional<bool> specified_gs_busdir_switch(
    bool current_reverse,bool requested_reverse,std::optional<bool> fifo_empty)
{
    return current_reverse == requested_reverse ? std::optional<bool>{true} : fifo_empty;
}
constexpr bool specified_gs_general_port_available(bool reverse)
{
    return !reverse;
}

// GS-HW pp.94-95,112,122,145-146,154,156.
// Pure mask and request projections. No second-SIGNAL scheduling,
// event generation, CSR reset/flush ordering or IRQ delivery inferred.
constexpr std::uint32_t specified_gs_pending(std::uint32_t csr,std::uint32_t imr)
{
    return (csr & 31u) & ~(imr >> 8u);
}

constexpr std::uint32_t specified_gs_id_update(std::uint32_t prior,std::uint64_t word)
{
    const auto mask = static_cast<std::uint32_t>(word >> 32u);
    return (prior & ~mask) | (static_cast<std::uint32_t>(word) & mask);
}

struct s_specified_gs_csr_write
{
    std::uint32_t acknowledge_requested;
    bool flush_requested,reset_requested;
    std::uint64_t outside_fields;
};
constexpr s_specified_gs_csr_write specified_gs_csr_write(std::uint64_t word)
{
    return {static_cast<std::uint32_t>(word & 31u),(word & 0x100u) != 0u,
        (word & 0x200u) != 0u,word & ~0x31full};
}
}
