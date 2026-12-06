#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace ee_reference::devices
{
enum class e_gs_page_layout { word32, half16, half16s, byte8, nibble4 };

struct s_gs_pixel_geometry
{
    e_gs_page_layout layout;
    unsigned page_width, page_height;
    unsigned storage_bits, payload_bits, payload_shift;
    bool depth;
};

// Scoped layouts and transfer widths from the pinned local-memory model.
// PSGPU24 is intentionally excluded: its addressing and transfer format
// differ from the ordinary 24-bit colour mode.
constexpr std::optional<s_gs_pixel_geometry> gs_pixel_geometry(unsigned psm)
{
    using l = e_gs_page_layout;
    switch (psm)
    {
    case 0x00: return s_gs_pixel_geometry{l::word32, 64, 32, 32, 32, 0, false};
    case 0x01: return s_gs_pixel_geometry{l::word32, 64, 32, 32, 24, 0, false};
    case 0x02: return s_gs_pixel_geometry{l::half16, 64, 64, 16, 16, 0, false};
    case 0x0a: return s_gs_pixel_geometry{l::half16s, 64, 64, 16, 16, 0, false};
    case 0x13: return s_gs_pixel_geometry{l::byte8, 128, 64, 8, 8, 0, false};
    case 0x14: return s_gs_pixel_geometry{l::nibble4, 128, 128, 4, 4, 0, false};
    case 0x1b: return s_gs_pixel_geometry{l::word32, 64, 32, 32, 8, 24, false};
    case 0x24: return s_gs_pixel_geometry{l::word32, 64, 32, 32, 4, 24, false};
    case 0x2c: return s_gs_pixel_geometry{l::word32, 64, 32, 32, 4, 28, false};
    case 0x30: return s_gs_pixel_geometry{l::word32, 64, 32, 32, 32, 0, true};
    case 0x31: return s_gs_pixel_geometry{l::word32, 64, 32, 32, 24, 0, true};
    case 0x32: return s_gs_pixel_geometry{l::half16, 64, 64, 16, 16, 0, true};
    case 0x3a: return s_gs_pixel_geometry{l::half16s, 64, 64, 16, 16, 0, true};
    default: return {};
    }
}

namespace gs_address_detail
{
constexpr unsigned bit(unsigned value, unsigned index)
{
    return (value >> index) & 1u;
}

template<std::size_t t_count>
constexpr unsigned pack(const std::array<unsigned, t_count>& bits)
{
    unsigned value = 0;
    for (std::size_t i = 0; i < bits.size(); ++i)
    {
        value |= bits[i] << i;
    }
    return value;
}

// Independent bit permutation inferred from the pinned block/column
// address observations. No source implementation or swizzle tables copied.
constexpr unsigned pixel_index(e_gs_page_layout layout, unsigned x, unsigned y)
{
    const auto xb = [x](unsigned n) { return bit(x, n); };
    const auto yb = [y](unsigned n) { return bit(y, n); };
    switch (layout)
    {
    case e_gs_page_layout::word32:
        return pack(std::array{xb(0), yb(0), xb(1), xb(2), yb(1), yb(2),
            xb(3), yb(3), xb(4), yb(4), xb(5)});
    case e_gs_page_layout::half16:
        return pack(std::array{xb(3), xb(0), yb(0), xb(1), xb(2), yb(1), yb(2),
            yb(3), xb(4), yb(4), xb(5), yb(5)});
    case e_gs_page_layout::half16s:
        return pack(std::array{xb(3), xb(0), yb(0), xb(1), xb(2), yb(1), yb(2),
            yb(3), xb(4), yb(5), yb(4), xb(5)});
    case e_gs_page_layout::byte8:
        return pack(std::array{yb(1), xb(3), xb(0), yb(0), xb(1), xb(2) ^ yb(1) ^ yb(2),
            yb(2), yb(3), xb(4), yb(4), xb(5), yb(5), xb(6)});
    case e_gs_page_layout::nibble4:
        return pack(std::array{yb(1), xb(3), xb(4), xb(0), yb(0), xb(1),
            xb(2) ^ yb(1) ^ yb(2), yb(2), yb(3), yb(4), xb(5), yb(5), xb(6), yb(6)});
    }
    return 0;
}
}

struct s_gs_pixel_location
{
    unsigned byte_offset;
    unsigned bit_offset;
    unsigned payload_bits;
};

// Offsets in one 8192-byte page with an aligned page origin. This is
// deliberately not a general surface/base-pointer/VRAM-wrap calculation.
constexpr std::optional<s_gs_pixel_location> gs_page_pixel(unsigned psm, unsigned x, unsigned y)
{
    const auto g = gs_pixel_geometry(psm);
    if (!g || x >= g->page_width || y >= g->page_height)
    {
        return {};
    }
    unsigned bits = gs_address_detail::pixel_index(g->layout, x, y) * g->storage_bits;
    if (g->depth)
    {
        // The peer XORs the final block address; with page alignment the
        // effect is XOR 24 blocks within this page.
        bits ^= 0x1800u * 8u;
    }
    bits += g->payload_shift;
    return s_gs_pixel_location{bits / 8u, bits % 8u, g->payload_bits};
}

struct s_gs_transfer_buffer
{
    unsigned base_block, width_raw, psm;
};

// Source-model surface projection for raw BITBLTBUF fields. Coordinate
// inputs are already in the 11-bit transfer-coordinate domain.
// Neither odd/zero stride acceptance nor normalized VRAM wrap proves
// hardware legality. Preserve the unwrapped location for comparison.
struct s_gs_surface_location
{
    std::uint64_t linear_byte_offset;
    s_gs_pixel_location wrapped;
};

constexpr std::optional<s_gs_surface_location> observe_gs_surface_pixel(
    const s_gs_transfer_buffer& buffer, unsigned x, unsigned y)
{
    const auto g = gs_pixel_geometry(buffer.psm);
    if (!g || buffer.base_block >= 16384u || buffer.width_raw >= 64u ||
        x >= 2048u || y >= 2048u)
    {
        return {};
    }
    const auto stride_pages = buffer.width_raw * 64u / g->page_width;
    const auto page = std::uint64_t{y / g->page_height} * stride_pages + x / g->page_width;
    const auto local = gs_address_detail::pixel_index(g->layout,
        x % g->page_width, y % g->page_height);
    auto bits = (std::uint64_t{buffer.base_block} * 256u + page * 8192u) * 8u +
        std::uint64_t{local} * g->storage_bits;
    // Depth XOR acts on the combined address, not the local page
    // permutation alone: an unaligned base can carry into block bits.
    if (g->depth)
    {
        bits ^= 0x1800u * 8u;
    }
    bits += g->payload_shift;
    constexpr unsigned vram_bytes = 4u * 1024u * 1024u;
    return s_gs_surface_location{bits / 8u,
        {static_cast<unsigned>((bits / 8u) % vram_bytes),
         static_cast<unsigned>(bits % 8u), g->payload_bits}};
}

struct s_gs_transfer_descriptor
{
    s_gs_transfer_buffer source, destination;
    unsigned source_x, source_y, destination_x, destination_y;
    unsigned order, width, height, direction;
};

constexpr unsigned gs_field(std::uint64_t raw, unsigned shift, unsigned width)
{
    return shift < 64u && width <= 32u && width <= 64u - shift
        ? static_cast<unsigned>((raw >> shift) & ((std::uint64_t{1} << width) - 1u)) : 0u;
}

constexpr s_gs_transfer_descriptor decode_gs_transfer(std::uint64_t bitbltbuf,
    std::uint64_t trxpos, std::uint64_t trxreg, std::uint64_t trxdir)
{
    return {
        {gs_field(bitbltbuf, 0, 14), gs_field(bitbltbuf, 16, 6), gs_field(bitbltbuf, 24, 6)},
        {gs_field(bitbltbuf, 32, 14), gs_field(bitbltbuf, 48, 6), gs_field(bitbltbuf, 56, 6)},
        gs_field(trxpos, 0, 11), gs_field(trxpos, 16, 11),
        gs_field(trxpos, 32, 11), gs_field(trxpos, 48, 11),
        gs_field(trxpos, 59, 2), gs_field(trxreg, 0, 12),
        gs_field(trxreg, 32, 12), gs_field(trxdir, 0, 2)};
}

struct s_gs_transfer_extent
{
    std::uint64_t pixels, payload_bits, rounded_bytes, rounded_qwords;
};

// Logical host payload size only. No FIFO, packet padding, rectangle
// wrap, zero-size hardware semantics or local-copy conversion modeled.
constexpr std::optional<s_gs_transfer_extent> gs_host_transfer_extent(const s_gs_transfer_descriptor& transfer)
{
    if (transfer.direction > 1u || transfer.width > 4095u || transfer.height > 4095u ||
        transfer.width == 0 || transfer.height == 0)
    {
        return {};
    }
    const auto g = gs_pixel_geometry(transfer.direction == 0 ? transfer.destination.psm : transfer.source.psm);
    if (!g)
    {
        return {};
    }
    const auto pixels = std::uint64_t{transfer.width} * transfer.height;
    const auto bits = pixels * g->payload_bits;
    return s_gs_transfer_extent{pixels, bits, (bits + 7u) / 8u, (bits + 127u) / 128u};
}
}
