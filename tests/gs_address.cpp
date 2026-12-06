#include <ee_reference/gs_address.hpp>

namespace d = ee_reference::devices;

static_assert(d::gs_page_pixel(0, 0, 0)->byte_offset == 0);
static_assert(d::gs_page_pixel(0, 8, 0)->byte_offset == 256);
static_assert(d::gs_page_pixel(0, 0, 8)->byte_offset == 512);
static_assert(d::gs_page_pixel(0, 63, 31)->byte_offset == 8188);
static_assert(d::gs_page_pixel(0x30, 0, 0)->byte_offset == 6144);
static_assert(d::gs_page_pixel(2, 8, 0)->byte_offset == 2);
static_assert(d::gs_page_pixel(0x0a, 32, 0)->byte_offset == 4096);
static_assert(d::gs_page_pixel(0x13, 0, 2)->byte_offset == 33);
static_assert(d::gs_page_pixel(0x14, 0, 2)->byte_offset == 32);
static_assert(d::gs_page_pixel(0x14, 0, 2)->bit_offset == 4);
static_assert(d::gs_page_pixel(0x1b, 0, 0)->byte_offset == 3);
static_assert(d::gs_page_pixel(0x24, 0, 0)->bit_offset == 0);
static_assert(d::gs_page_pixel(0x2c, 0, 0)->bit_offset == 4);
static_assert(!d::gs_page_pixel(0, 64, 0));
static_assert(!d::gs_page_pixel(0x12, 0, 0));

constexpr auto transfer = d::decode_gs_transfer(0x1401000200010001ULL,
    0x1804000300020001ULL, 0x0000000300000003ULL, 0);
static_assert(transfer.destination.psm == 0x14 && transfer.destination.base_block == 2);
static_assert(transfer.source.base_block == 1 && transfer.source.width_raw == 1);
static_assert(transfer.source_x == 1 && transfer.source_y == 2 &&
    transfer.destination_x == 3 && transfer.destination_y == 4 && transfer.order == 3);
static_assert(d::gs_host_transfer_extent(transfer)->pixels == 9);
static_assert(d::gs_host_transfer_extent(transfer)->payload_bits == 36);
static_assert(d::gs_host_transfer_extent(transfer)->rounded_bytes == 5);
static_assert(d::gs_host_transfer_extent(transfer)->rounded_qwords == 1);

int main()
{
    for (unsigned psm = 0; psm < 64; ++psm)
    {
        const auto g = d::gs_pixel_geometry(psm);
        if (!g)
        {
            continue;
        }
        // Verify each payload occupies a distinct set of bits in a page.
        std::array<bool, 65536> used{};
        unsigned count = 0;
        for (unsigned y = 0; y < g->page_height; ++y)
        {
            for (unsigned x = 0; x < g->page_width; ++x)
            {
                const auto pixel = d::gs_page_pixel(psm, x, y);
                if (!pixel || pixel->payload_bits != g->payload_bits)
                {
                    return 1;
                }
                const auto start = pixel->byte_offset * 8 + pixel->bit_offset;
                if (start + pixel->payload_bits > used.size())
                {
                    return 2;
                }
                for (unsigned i = start; i < start + pixel->payload_bits; ++i)
                {
                    if (used[i])
                    {
                        return 3;
                    }
                    used[i] = true;
                    ++count;
                }
            }
        }
        if (count != g->page_width * g->page_height * g->payload_bits)
        {
            return 4;
        }
    }
    auto source = transfer;
    source.direction = 1;
    source.source.psm = 1;
    if (d::gs_host_transfer_extent(source)->rounded_bytes != 27 ||
        d::gs_host_transfer_extent(source)->rounded_qwords != 2)
    {
        return 5;
    }
    source.direction = 2;
    if (d::gs_host_transfer_extent(source))
    {
        return 6;
    }
    source.direction = 0;
    source.width = 0;
    if (d::gs_host_transfer_extent(source))
    {
        return 7;
    }
    // Compare every supported format to its page-local query on
    // aligned bases, then independently exercise unaligned depth bases.
    for (unsigned psm = 0; psm < 64; ++psm)
    {
        const auto g = d::gs_pixel_geometry(psm);
        if (!g)
        {
            continue;
        }
        const unsigned stride = 4u * 64u / g->page_width;
        for (unsigned y = 0; y < g->page_height; ++y)
        {
            for (unsigned x = 0; x < g->page_width; ++x)
            {
                const auto local = d::gs_page_pixel(psm, x, y);
                const auto result = d::observe_gs_surface_pixel({32u, 4u, psm},
                    x + g->page_width, y + g->page_height);
                const auto expected = (2u + stride) * 8192u + local->byte_offset;
                if (!result || result->linear_byte_offset != expected ||
                    result->wrapped.byte_offset != expected ||
                    result->wrapped.bit_offset != local->bit_offset ||
                    result->wrapped.payload_bits != local->payload_bits)
                {
                    return 8;
                }
            }
        }
    }
    for (unsigned base = 0; base < 16384u; ++base)
    {
        const auto z = d::observe_gs_surface_pixel({base, 1, 0x30}, 0, 0);
        const auto color = d::observe_gs_surface_pixel({base, 1, 0}, 0, 0);
        if (!z || !color || z->linear_byte_offset != (base ^ 24u) * 256u ||
            color->linear_byte_offset != base * 256u)
        {
            return 9;
        }
    }
    const auto wrap = d::observe_gs_surface_pixel({16383u, 1, 0}, 64, 0);
    const auto odd = d::observe_gs_surface_pixel({0, 3, 0x14}, 0, 128);
    const auto high = d::observe_gs_surface_pixel({0, 1, 0x2c}, 0, 0);
    const auto zero_stride = d::observe_gs_surface_pixel({0, 0, 0}, 0, 32);
    if (!wrap || wrap->linear_byte_offset != 4202240u ||
        wrap->wrapped.byte_offset != 7936u ||
        !odd || odd->linear_byte_offset != 8192u ||
        !high || high->wrapped.byte_offset != 3u || high->wrapped.bit_offset != 4u ||
        !zero_stride || zero_stride->linear_byte_offset != 0u ||
        d::observe_gs_surface_pixel({16384u, 1, 0}, 0, 0) ||
        d::observe_gs_surface_pixel({0, 64, 0}, 0, 0) ||
        d::observe_gs_surface_pixel({0, 1, 0}, 2048u, 0) ||
        d::observe_gs_surface_pixel({0, 1, 0x12}, 0, 0))
    {
        return 10;
    }
    auto copy = transfer;
    copy.direction = 2;
    copy.source_x = 2047;
    copy.source_y = 2046;
    copy.destination_x = 10;
    copy.destination_y = 20;
    for (unsigned order = 0; order < 4; ++order)
    {
        copy.order = order;
        for (unsigned i = 0; i < 9; ++i)
        {
            const auto actual = d::observe_gs_copy_coordinates(copy, i);
            const auto x = order >= 2 ? 2u - i % 3u : i % 3u;
            const auto y = order % 2u == 1u ? 2u - i / 3u : i / 3u;
            if (!actual || actual->source_x != (2047u + x) % 2048u ||
                actual->source_y != (2046u + y) % 2048u ||
                actual->destination_x != 10u + x || actual->destination_y != 20u + y)
            {
                return 11;
            }
        }
    }
    if (d::observe_gs_copy_coordinates(copy, 9) ||
        d::observe_gs_copy_coordinates(transfer, 0))
    {
        return 12;
    }
    constexpr std::uint32_t storage = 0xa5c3e781u;
    for (unsigned psm = 0; psm < 64; ++psm)
    {
        const auto g = d::gs_pixel_geometry(psm);
        if (!g)
        {
            continue;
        }
        for (unsigned nibble = 0; nibble < (psm == 0x14u ? 2u : 1u); ++nibble)
        {
            const auto shift = g->payload_shift + nibble * 4u;
            for (unsigned bit = 0; bit < 32; ++bit)
            {
                const auto raw = std::uint32_t{1} << bit;
                const auto extracted = d::observe_gs_extract_payload(psm, raw, nibble);
                const auto expected = bit >= shift && bit - shift < g->payload_bits ?
                    raw >> shift : 0u;
                const auto merged = d::observe_gs_merge_payload(psm, storage, raw, nibble);
                if (!extracted || *extracted != expected || !merged)
                {
                    return 13;
                }
                for (unsigned target = 0; target < 32; ++target)
                {
                    const bool selected = target >= shift && target - shift < g->payload_bits;
                    const bool expected_bit = selected ? target - shift == bit :
                        ((storage >> target) & 1u) != 0;
                    if (((*merged >> target) & 1u) != (expected_bit ? 1u : 0u))
                    {
                        return 14;
                    }
                }
            }
        }
    }
    if (d::observe_gs_merge_payload(0x01, storage, 0x12345678u) != 0xa5345678u ||
        d::observe_gs_merge_payload(0x2c, storage, 2u) != 0x25c3e781u ||
        d::observe_gs_merge_payload(0x14, storage, 6u, 1) != 0xa5c3e761u ||
        d::observe_gs_extract_payload(0x00, storage, 1) ||
        d::observe_gs_merge_payload(0x12, storage, 0))
    {
        return 15;
    }
    return 0;
}
