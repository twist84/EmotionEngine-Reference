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
    return 0;
}
