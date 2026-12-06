#include <ee_reference/gs_transfer.hpp>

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
    // Exact little-endian field operations, including shared bytes.
    std::vector<std::uint8_t> vram(d::gs_vram_bytes,0xa5u);
    for (unsigned psm = 0; psm < 64u; ++psm)
    {
        const auto geometry = d::gs_pixel_geometry(psm);
        if (!geometry)
        {
            continue;
        }
        const auto location = d::observe_gs_surface_pixel({0u,2u,psm},0u,0u)->wrapped;
        const auto first = location.byte_offset * 8u + location.bit_offset;
        const auto mask = static_cast<std::uint32_t>(
            (std::uint64_t{1} << location.payload_bits) - 1u);
        if (!d::write_gs_payload(vram,location,0x12345678u) ||
            d::read_gs_payload(vram,location) != (0x12345678u & mask))
        {
            return 16;
        }
        const unsigned begin_byte = location.byte_offset > 0u ? location.byte_offset - 1u : 0u;
        for (unsigned bit = begin_byte * 8u; bit < (location.byte_offset + 5u) * 8u; ++bit)
        {
            const bool selected = bit >= first && bit - first < location.payload_bits;
            const unsigned expected = selected ? (0x12345678u >> (bit - first)) & 1u :
                (0xa5u >> (bit % 8u)) & 1u;
            if (((vram[bit / 8u] >> (bit % 8u)) & 1u) != expected)
            {
                return 17;
            }
        }
        // Restore only changed bits before the next format.
        if (!d::write_gs_payload(vram,location,
            (location.bit_offset == 4u ? 0xau : 0xa5a5a5a5u)))
        {
            return 18;
        }
    }
    if (d::write_gs_payload(vram,{0u,1u,4u},0) ||
        d::read_gs_payload(vram,{static_cast<unsigned>(d::gs_vram_bytes - 1u),0u,32u}) ||
        d::write_gs_payload(std::span(vram).first(1),{0u,0u,4u},0))
    {
        return 19;
    }
    using policy = d::e_gs_copy_policy;
    d::s_gs_transfer_descriptor blit{{0u,1u,0u},{0u,1u,0u},
        0u,0u,1u,0u,0u,3u,1u,2u};
    const auto pixel = [&](unsigned x)
    {
        return d::observe_gs_surface_pixel(blit.source,x,0u)->wrapped;
    };
    const auto seed = [&]()
    {
        for (unsigned x = 0; x < 4u; ++x)
        {
            d::write_gs_payload(vram,pixel(x),x+1u);
        }
    };
    seed();
    const auto forward = d::plan_gs_local_copy(blit);
    const auto before = vram;
    if (!forward || !forward->overlap || !forward->read_after_write ||
        forward->repeated_destination || d::execute_gs_local_copy(vram,blit) ||
        vram != before || !d::execute_gs_local_copy(vram,blit,policy::nominal_order) ||
        d::read_gs_payload(vram,pixel(3u)) != 1u)
    {
        return 20;
    }
    seed();
    if (!d::execute_gs_local_copy(vram,blit,policy::source_snapshot) ||
        d::read_gs_payload(vram,pixel(1u)) != 1u ||
        d::read_gs_payload(vram,pixel(2u)) != 2u ||
        d::read_gs_payload(vram,pixel(3u)) != 3u)
    {
        return 21;
    }
    seed();
    blit.order = 2u;
    const auto reverse = d::plan_gs_local_copy(blit);
    if (!reverse || !reverse->overlap || reverse->read_after_write ||
        !d::execute_gs_local_copy(vram,blit,policy::nominal_order) ||
        d::read_gs_payload(vram,pixel(3u)) != 3u)
    {
        return 22;
    }
    // High nibbles can alias the same byte without sharing payload
    // bits. Equal coordinate/base does not imply a transfer conflict.
    blit = {{0u,1u,0x24u},{0u,1u,0x2cu},0u,0u,0u,0u,0u,1u,1u,2u};
    vram[3] = 0xabu;
    const auto nibbles = d::plan_gs_local_copy(blit);
    if (!nibbles || nibbles->overlap ||
        !d::execute_gs_local_copy(vram,blit) || vram[3] != 0xbbu)
    {
        return 23;
    }
    // Distinct bases/coordinates can project the same physical bits
    // through VRAM wrap. Test the actual addresses, not rectangles.
    blit = {{16352u,1u,0u},{0u,1u,0u},64u,0u,0u,0u,0u,1u,1u,2u};
    const auto alias = d::plan_gs_local_copy(blit);
    if (!alias || !alias->overlap || alias->read_after_write ||
        d::execute_gs_local_copy(vram,blit) || d::plan_gs_local_copy(blit,0u))
    {
        return 24;
    }
    blit.destination.psm = 0x01u;
    if (d::plan_gs_local_copy(blit))
    {
        return 25;
    }
    blit.destination = {0u,1u,0u};
    blit.source = {0u,1u,0u};
    blit.source_x = 0u;
    blit.width = 2049u; // repeats normalized destination coordinate 0
    const auto repeated = d::plan_gs_local_copy(blit);
    if (!repeated || !repeated->repeated_destination ||
        d::execute_gs_local_copy(vram,blit,policy::source_snapshot))
    {
        return 26;
    }
    // Exact host stream across every format, with odd nibble count,
    // split pixels and a row boundary. Inactive-side fields are ignored.
    d::c_gs_host_transfer host{};
    for (unsigned psm = 0; psm < 64u; ++psm)
    {
        const auto geometry = d::gs_pixel_geometry(psm);
        if (!geometry)
        {
            continue;
        }
        d::s_gs_transfer_descriptor upload{{99999u,99u,99u},{32u,2u,psm},
            9999u,9999u,1u,1u,3u,3u,3u,0u};
        const auto extent = d::gs_host_transfer_extent(upload);
        std::vector<std::uint8_t> payload(static_cast<std::size_t>(extent->rounded_bytes));
        for (std::size_t n = 0; n < payload.size(); ++n)
        {
            payload[n] = static_cast<std::uint8_t>(0x9du + n * 37u);
        }
        const auto original = vram;
        if (!host.begin(upload,vram) || host.direction() != 0u ||
            host.remaining_bytes() != payload.size() || host.begin(upload,vram) ||
            host.pull(1u) || host.push(vram,std::span<const std::uint8_t>{}) ||
            !host.push(vram,std::span(payload).first(1u)) || vram != original)
        {
            return 27;
        }
        const auto remainder = std::span(payload).subspan(1u);
        if (!host.push(vram,remainder) || host.direction() != 3u ||
            host.remaining_bytes() != 0u || host.push(vram,payload))
        {
            return 28;
        }
        // Independent bit-indexed host unpack oracle for each pixel.
        for (unsigned n = 0; n < 9u; ++n)
        {
            const auto location = d::observe_gs_surface_pixel(upload.destination,
                1u + n % 3u,1u + n / 3u)->wrapped;
            std::uint32_t expected = 0;
            for (unsigned bit = 0; bit < geometry->payload_bits; ++bit)
            {
                const unsigned source_bit = n * geometry->payload_bits + bit;
                expected |= std::uint32_t{(payload[source_bit / 8u] >>
                    (source_bit % 8u)) & 1u} << bit;
            }
            if (d::read_gs_payload(vram,location) != expected)
            {
                return 29;
            }
        }
        auto download = upload;
        download.direction = 1u;
        download.source = upload.destination;
        download.source_x = upload.destination_x;
        download.source_y = upload.destination_y;
        if (!host.begin(download,vram) || host.direction() != 1u ||
            host.push(vram,payload) || host.pull(payload.size()+1u))
        {
            return 30;
        }
        const auto first_chunk = host.pull(1u);
        // Download is an explicit snapshot candidate: later caller
        // mutation cannot change bytes already captured by begin.
        const auto changed = d::observe_gs_surface_pixel(upload.destination,1u,1u)->wrapped;
        d::write_gs_payload(vram,changed,0u);
        const auto last_chunk = host.pull(payload.size()-1u);
        if (!first_chunk || !last_chunk || first_chunk->size() != 1u ||
            host.direction() != 3u || host.remaining_bytes() != 0u)
        {
            return 31;
        }
        auto actual = *first_chunk;
        actual.insert(actual.end(),last_chunk->begin(),last_chunk->end());
        if (geometry->payload_bits == 4u)
        {
            payload.back() &= 0x0fu; // logical high padding is zero on read
        }
        if (actual != payload)
        {
            return 32;
        }
    }
    // A 24-bit stream has no per-pixel or row padding. Reject
    // oversize chunks without consuming data or modifying VRAM.
    d::s_gs_transfer_descriptor host24{{},{0u,1u,1u},0u,0u,0u,0u,0u,2u,1u,0u};
    constexpr std::array<std::uint8_t,6> packed24{1,2,3,4,5,6};
    const auto alpha = vram[3];
    const auto prior = vram;
    if (!host.begin(host24,vram) || !host.push(vram,std::span(packed24).first(2u)) ||
        host.remaining_bytes() != 4u || host.push(vram,packed24) ||
        host.push(std::span(vram).first(1u),std::span(packed24).subspan(2u)) ||
        host.remaining_bytes() != 4u || vram != prior)
    {
        return 33;
    }
    host.cancel();
    if (host.direction() != 3u || host.remaining_bytes() != 0u || vram != prior ||
        !host.begin(host24,vram) || !host.push(vram,packed24) ||
        vram[0] != 1u || vram[1] != 2u || vram[2] != 3u || vram[3] != alpha ||
        vram[4] != 4u || vram[5] != 5u || vram[6] != 6u)
    {
        return 34;
    }
    // Invalid size/direction/stride and repeated normalized destination
    // remain transactional. Direction 3 is explicit idle/cancel, not data.
    host24.direction = 3u;
    if (host.begin(host24,vram))
    {
        return 35;
    }
    host24.direction = 0u;
    host24.width = 2049u;
    if (host.begin(host24,vram) || host.direction() != 3u)
    {
        return 36;
    }
    host24.width = 2u;
    host24.destination = {0u,1u,0x14u};
    if (host.begin(host24,vram) || host.begin(host24,vram,0u))
    {
        return 37;
    }
    // Direction-sensitive vertical overlap; destination aliases
    // physical source bits even when colour/depth base fields differ.
    blit = {{0u,1u,0u},{0u,1u,0u},0u,0u,0u,1u,0u,2u,2u,2u};
    for (unsigned order = 0u; order < 4u; ++order)
    {
        blit.order = order;
        const auto plan = d::plan_gs_local_copy(blit);
        if (!plan || !plan->overlap || plan->repeated_destination ||
            plan->read_after_write != ((order & 1u) == 0u))
        {
            return 38;
        }
        // An independent interval oracle compares all source/dest
        // pairs, not the planner's accumulated byte masks.
        bool any = false, hazard = false, repeated_dst = false;
        const auto intersect = [](d::s_gs_pixel_location a,d::s_gs_pixel_location b)
        {
            const auto begin_a = std::uint64_t{a.byte_offset} * 8u + a.bit_offset;
            const auto begin_b = std::uint64_t{b.byte_offset} * 8u + b.bit_offset;
            return begin_a < begin_b + b.payload_bits &&
                begin_b < begin_a + a.payload_bits;
        };
        for (std::size_t a = 0; a < plan->pixels.size(); ++a)
        {
            for (std::size_t b = 0; b < plan->pixels.size(); ++b)
            {
                const bool same = intersect(plan->pixels[a].destination,plan->pixels[b].source);
                any |= same;
                hazard |= same && a < b;
                repeated_dst |= a < b &&
                    intersect(plan->pixels[a].destination,plan->pixels[b].destination);
            }
        }
        if (any != plan->overlap || hazard != plan->read_after_write ||
            repeated_dst != plan->repeated_destination)
        {
            return 39;
        }
    }
    blit = {{0u,1u,0u},{24u,1u,0x30u},0u,0u,0u,0u,0u,1u,1u,2u};
    const auto depth_alias = d::plan_gs_local_copy(blit);
    if (!depth_alias || !depth_alias->overlap || depth_alias->read_after_write ||
        depth_alias->pixels[0].source.byte_offset != depth_alias->pixels[0].destination.byte_offset)
    {
        return 40;
    }
    // Ownership transfer of a partially staged upload must not leave
    // a second active stream or duplicate a commit.
    host24.destination = {0u,1u,1u};
    if (!host.begin(host24,vram) || !host.push(vram,std::span(packed24).first(1u)))
    {
        return 41;
    }
    d::c_gs_host_transfer moved(std::move(host));
    if (host.direction() != 3u || host.remaining_bytes() != 0u ||
        moved.direction() != 0u || moved.remaining_bytes() != 5u ||
        host.push(vram,std::span(packed24).subspan(1u)))
    {
        return 42;
    }
    host = std::move(moved);
    if (moved.direction() != 3u || !host.push(vram,std::span(packed24).subspan(1u)) ||
        host.direction() != 3u || vram[4] != 4u || vram[5] != 5u || vram[6] != 6u)
    {
        return 43;
    }
    return 0;
}
