#pragma once

#include <ee_reference/elf.hpp>

namespace ee_reference::elf
{
inline constexpr std::size_t mwo3_header_size = 64u;

enum class e_mwo3_error { short_header, bad_magic, payload_size };

struct s_mwo3_header
{
    std::uint32_t number, load, text_size, data_size, bss_size, bss_start, bss_start_repeat;
};

struct s_mwo3_range
{
    std::uint64_t begin, end; // half-open, without uint32 wrap
    constexpr bool fits_address_space() const
    {
        return begin < 0x100000000ULL && end <= 0x100000000ULL;
    }
};

// Peer-described placement: header included at load address. Keep all
// raw metadata independently of whether this placement is usable.
struct s_mwo3_placement
{
    s_mwo3_range header, text, data, bss;
    bool bss_starts_agree;
    bool bss_aligned_128;
    bool bss_after_image;
    bool address_space_fits;
    bool text_word_aligned;
};

struct s_mwo3_image
{
    s_mwo3_header header;
    std::span<const std::uint8_t> raw_name;
    std::span<const std::uint8_t> text;
    std::span<const std::uint8_t> data;

    // A full 32-byte name need not contain a NUL. Preserve the raw field
    // and expose the bounded prefix without assuming a character encoding.
    constexpr std::span<const std::uint8_t> name_bytes() const
    {
        std::size_t length = 0;
        for (; length < raw_name.size() && raw_name[length] != 0u; ++length)
        {
        }
        return raw_name.first(length);
    }

    constexpr s_mwo3_placement placement() const
    {
        const std::uint64_t load = header.load;
        const std::uint64_t text_start = load + mwo3_header_size;
        const std::uint64_t data_start = text_start + header.text_size;
        const std::uint64_t data_end = data_start + header.data_size;
        const std::uint64_t bss_start = header.bss_start;
        const s_mwo3_range h{load,text_start}, t{text_start,data_start},
            d{data_start,data_end}, b{bss_start,bss_start + header.bss_size};
        return {h,t,d,b,header.bss_start == header.bss_start_repeat,
            (header.bss_start & 127u) == 0u,bss_start >= data_end,
            h.fits_address_space() && t.fits_address_space() &&
                d.fits_address_space() && b.fits_address_space(),
            (text_start & 3u) == 0u && (header.text_size & 3u) == 0u};
    }
};

// Bounded source-observed CodeWarrior MWo3 profile, not a universal
// overlay format specification or a loader. Do not discard conflicting
// BSS words or overflowing placement merely because file bytes fit.
constexpr std::expected<s_mwo3_image,e_mwo3_error> read_mwo3(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < mwo3_header_size)
    {
        return std::unexpected(e_mwo3_error::short_header);
    }
    if (bytes[0] != 'M' || bytes[1] != 'W' || bytes[2] != 'o' || bytes[3] != '3')
    {
        return std::unexpected(e_mwo3_error::bad_magic);
    }
    const s_mwo3_header header{detail::u32(bytes,4u),detail::u32(bytes,8u),
        detail::u32(bytes,12u),detail::u32(bytes,16u),detail::u32(bytes,20u),
        detail::u32(bytes,24u),detail::u32(bytes,28u)};
    const std::uint64_t expected_size = mwo3_header_size +
        std::uint64_t{header.text_size} + header.data_size;
    if (expected_size != bytes.size())
    {
        return std::unexpected(e_mwo3_error::payload_size);
    }
    return s_mwo3_image{header,bytes.subspan(32u,32u),
        bytes.subspan(mwo3_header_size,header.text_size),
        bytes.subspan(mwo3_header_size + std::size_t{header.text_size},header.data_size)};
}
}
