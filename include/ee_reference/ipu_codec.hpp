#pragma once

#include <ee_reference/ipu_observations.hpp>

#include <optional>

namespace ee_reference::devices
{
struct s_ipu_vlc_entry
{
    unsigned length;
    std::uint32_t code, value;
};

enum class e_ipu_vlc_status { ready, need_data, invalid_code, invalid_input };

struct s_ipu_vlc_result
{
    e_ipu_vlc_status status;
    std::size_t next_bit;
    std::uint32_t value{};
};

namespace ipu_codec_detail
{
constexpr std::uint32_t read(std::span<const std::uint8_t> bytes,
    std::size_t bit, unsigned count)
{
    std::uint32_t result = 0u;
    for (unsigned i = 0u; i < count; ++i)
    {
        const auto index = bit + i;
        result = (result << 1u) | ((bytes[index / 8u] >> (7u - index % 8u)) & 1u);
    }
    return result;
}

constexpr bool valid_range(std::span<const std::uint8_t> bytes, std::size_t bit)
{
    return bytes.size() <= std::numeric_limits<std::size_t>::max() / 8u &&
        bit <= bytes.size() * 8u;
}
}

// Caller-owned prefix-free table. No MPEG codebooks imported.
// Invalid and incomplete prefixes leave the cursor unchanged.
constexpr s_ipu_vlc_result observe_ipu_vlc(std::span<const std::uint8_t> bytes,
    std::size_t bit, std::span<const s_ipu_vlc_entry> entries)
{
    if (!ipu_codec_detail::valid_range(bytes, bit) || entries.empty() || entries.size() > 256u)
    {
        return {e_ipu_vlc_status::invalid_input, bit};
    }
    for (const auto& entry : entries)
    {
        if (entry.length == 0u || entry.length > 24u || entry.code >= (1u << entry.length))
        {
            return {e_ipu_vlc_status::invalid_input, bit};
        }
    }
    for (std::size_t a = 0u; a < entries.size(); ++a)
    {
        for (std::size_t b = a + 1u; b < entries.size(); ++b)
        {
            const auto& x = entries[a];
            const auto& y = entries[b];
            if (x.length <= y.length ? x.code == (y.code >> (y.length - x.length)) :
                y.code == (x.code >> (x.length - y.length)))
            {
                return {e_ipu_vlc_status::invalid_input, bit};
            }
        }
    }
    const auto available = bytes.size() * 8u - bit;
    bool possible = false;
    for (const auto& entry : entries)
    {
        const unsigned count = available < entry.length ?
            static_cast<unsigned>(available) : entry.length;
        if (ipu_codec_detail::read(bytes, bit, count) == (entry.code >> (entry.length - count)))
        {
            if (count == entry.length)
            {
                return {e_ipu_vlc_status::ready, bit + count, entry.value};
            }
            possible = true;
        }
    }
    return {possible ? e_ipu_vlc_status::need_data : e_ipu_vlc_status::invalid_code, bit};
}

constexpr std::optional<int> ipu_dc_difference(unsigned width, std::uint32_t bits)
{
    if (width > 16u || bits >= (1u << width))
    {
        return {};
    }
    if (width == 0u || bits >= (1u << (width - 1u)))
    {
        return static_cast<int>(bits);
    }
    return static_cast<int>(bits) + 1 - static_cast<int>(1u << width);
}

struct s_ipu_escape
{
    unsigned run;
    int level;
    std::size_t next_bit;
};

// Fields following an explicitly recognized escape. Raw level zero
// is retained; this query is not a coefficient legality verdict.
constexpr std::optional<s_ipu_escape> observe_ipu_escape(
    std::span<const std::uint8_t> bytes, std::size_t bit, bool mpeg1)
{
    if (!ipu_codec_detail::valid_range(bytes, bit) ||
        bytes.size() * 8u - bit < (mpeg1 ? 14u : 18u))
    {
        return {};
    }
    const auto run = ipu_codec_detail::read(bytes, bit, 6u);
    bit += 6u;
    const auto raw = ipu_codec_detail::read(bytes, bit, mpeg1 ? 8u : 12u);
    bit += mpeg1 ? 8u : 12u;
    int level = static_cast<int>(raw);
    if (mpeg1 && (raw == 0u || raw == 128u))
    {
        if (bytes.size() * 8u - bit < 8u)
        {
            return {};
        }
        level = static_cast<int>(ipu_codec_detail::read(bytes, bit, 8u)) - (raw == 128u ? 256 : 0);
        bit += 8u;
    }
    else if (raw >= (mpeg1 ? 128u : 2048u))
    {
        level -= mpeg1 ? 256 : 4096;
    }
    return s_ipu_escape{run, level, bit};
}

struct s_ipu_rgb
{
    unsigned r, g, b, a;
    constexpr bool operator==(const s_ipu_rgb&) const = default;
};

namespace ipu_codec_detail
{
constexpr unsigned channel(int numerator)
{
    const int shifted = numerator >= 0 ? numerator / 128 : (numerator - 127) / 128;
    return shifted < 0 ? 0u : shifted > 255 ? 255u : static_cast<unsigned>(shifted);
}
}

// Integer source-model CSC candidate, not a hardware/dither oracle.
constexpr std::optional<s_ipu_rgb> observe_ipu_csc_pixel(
    unsigned y, unsigned cb, unsigned cr, unsigned th0, unsigned th1)
{
    if (y > 255u || cb > 255u || cr > 255u || th0 > 511u || th1 > 511u)
    {
        return {};
    }
    const int lum = y > 16u ? static_cast<int>(y - 16u) * 149 : 0;
    const int u = static_cast<int>(cb) - 128, v = static_cast<int>(cr) - 128;
    const auto r = ipu_codec_detail::channel(lum + 204 * v + 64);
    const auto g = ipu_codec_detail::channel(lum - 50 * u - 104 * v + 64);
    const auto b = ipu_codec_detail::channel(lum + 258 * u + 64);
    const auto largest = r > g ? (r > b ? r : b) : (g > b ? g : b);
    return s_ipu_rgb{r, g, b, largest < th0 ? 0u : largest < th1 ? 64u : 128u};
}

constexpr std::optional<std::uint16_t> observe_ipu_rgb16(s_ipu_rgb pixel)
{
    if (pixel.r > 255u || pixel.g > 255u || pixel.b > 255u ||
        (pixel.a != 0u && pixel.a != 64u && pixel.a != 128u))
    {
        return {};
    }
    return static_cast<std::uint16_t>((pixel.r / 8u) | ((pixel.g / 8u) << 5u) |
        ((pixel.b / 8u) << 10u) | (pixel.a == 128u ? 0x8000u : 0u));
}
}
