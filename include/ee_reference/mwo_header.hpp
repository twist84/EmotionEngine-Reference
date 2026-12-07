#pragma once

#include <ee_reference/mwo3.hpp>

namespace ee_reference::elf
{
enum class e_mwo_header_error { short_header, bad_identifier };
enum class e_mwo_payload_extent { shorter, equal, longer };

struct s_mwo_header_observation
{
    std::uint8_t version_raw;
    std::uint32_t number, load, text_size, data_size, bss_size;
    std::uint32_t word_18, word_1c;
    std::span<const std::uint8_t> raw_header;
    std::size_t file_size;
    std::uint64_t candidate_file_size;
    e_mwo_payload_extent extent;

    constexpr std::span<const std::uint8_t> raw_name() const
    {
        return raw_header.subspan(32u,32u);
    }

    // Candidate interval only. Neither the address space nor the
    // initialization entry stride is established by the secondary report.
    constexpr bool initializer_ordered() const
    {
        return word_18 <= word_1c;
    }

    constexpr std::optional<std::uint32_t> initializer_extent() const
    {
        if (!initializer_ordered())
        {
            return {};
        }
        return word_1c - word_18;
    }
};

// Inspect common raw fields without asserting the version's semantics,
// file-length validity, or loader placement. Version is a raw byte,
// not a decoded release number. Source hypotheses stay separate.
constexpr std::expected<s_mwo_header_observation,e_mwo_header_error> observe_mwo_header(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < mwo3_header_size)
    {
        return std::unexpected(e_mwo_header_error::short_header);
    }
    if (bytes[0] != 'M' || bytes[1] != 'W' || bytes[2] != 'o')
    {
        return std::unexpected(e_mwo_header_error::bad_identifier);
    }
    const auto text = detail::u32(bytes,12u);
    const auto data = detail::u32(bytes,16u);
    const auto candidate = mwo3_header_size + std::uint64_t{text} + data;
    const auto extent = bytes.size() < candidate ? e_mwo_payload_extent::shorter :
        bytes.size() == candidate ? e_mwo_payload_extent::equal : e_mwo_payload_extent::longer;
    return s_mwo_header_observation{bytes[3],detail::u32(bytes,4u),
        detail::u32(bytes,8u),text,data,detail::u32(bytes,20u),
        detail::u32(bytes,24u),detail::u32(bytes,28u),
        bytes.first(mwo3_header_size),bytes.size(),candidate,extent};
}
}
