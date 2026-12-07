#pragma once

#include <ee_reference/mips_gp_relocations.hpp>

namespace ee_reference::elf
{
enum class e_field_model { local_section, external, pc16_scaled, pc16_unscaled };
enum class e_field_error { unsupported_type, unsupported_model, invalid_input };

struct s_field_terms
{
    std::uint32_t symbol, place, effective_address, got_offset, literal_delta;
    e_field_model model;
};

struct s_field_projection
{
    std::uint32_t value, projected, mask;
    bool aligned, fits_signed16, fits_unsigned16;
    std::optional<bool> jump_region_matches;
    std::optional<std::uint32_t> decoded_jump_target;
};

constexpr bool mips_fits_signed16(std::uint32_t value)
{
    return value <= 0x7fffu || value >= 0xffff8000u;
}

constexpr s_field_projection mips_field_result(std::uint32_t raw, std::uint32_t value,
    std::uint32_t mask, std::uint32_t field, bool aligned = true)
{
    return {value, (raw & ~mask) | (field & mask), mask, aligned,
        mips_fits_signed16(value), value <= 0xffffu, {}, {}};
}

// Single-field arithmetic only. The caller supplies all terms; local
// means STB_LOCAL/STT_SECTION, not any locally bound symbol.
// No guessed GOT, EA, literal map, section placement or symbol address.
// V/T checks are exposed separately from the projected field.
constexpr std::expected<s_field_projection, e_field_error> project_mips_field(
    unsigned type, std::uint32_t raw, s_field_terms terms)
{
    const bool local = terms.model == e_field_model::local_section;
    const bool external = terms.model == e_field_model::external;
    if (type == 10u)
    {
        // Historical BFD HOWTO has shift 0; modern branch-field model
        // uses the sign-extended 18-bit byte addend and divides by 4.
        if (terms.model != e_field_model::pc16_scaled && terms.model != e_field_model::pc16_unscaled)
        {
            return std::unexpected(e_field_error::unsupported_model);
        }
        const bool scaled = terms.model == e_field_model::pc16_scaled;
        const auto value = mips_signed_low(raw) * (scaled ? 4u : 1u) + terms.symbol - terms.place;
        const auto field = scaled ? (value >> 2u) : value;
        auto result = mips_field_result(raw, value, 0xffffu, field,
            !scaled || ((terms.place | value) & 3u) == 0);
        if (scaled)
        {
            result.fits_signed16 = value <= 0x1fffcu || value >= 0xfffe0000u;
            result.fits_unsigned16 = value <= 0x3fffcu;
        }
        return result;
    }
    if (!local && !external)
    {
        return std::unexpected(e_field_error::unsupported_model);
    }
    switch (type)
    {
    case 0u:
        return mips_field_result(raw, 0, 0, 0);
    case 1u:
        {
            // Historical BFD uses a two-byte storage unit. Accept only
            // its original 16-bit contents rather than an instruction.
            if (raw > 0xffffu)
            {
                return std::unexpected(e_field_error::invalid_input);
            }
            const auto value = mips_signed_low(raw) + terms.symbol;
            return mips_field_result(raw, value, 0xffffu, value);
        }
    case 2u:
        return mips_field_result(raw, raw + terms.symbol, 0xffffffffu, raw + terms.symbol);
    case 3u:
        return mips_field_result(raw, raw - terms.effective_address + terms.symbol,
            0xffffffffu, raw - terms.effective_address + terms.symbol);
    case 4u:
        {
            const auto index = (raw & 0x03ffffffu) << 2u;
            const auto addend = local ? index | (terms.place & 0xf0000000u) :
                index - ((index & 0x08000000u) != 0 ? 0x10000000u : 0u);
            const auto value = addend + terms.symbol;
            auto result = mips_field_result(raw, value, 0x03ffffffu, value >> 2u,
                ((terms.place | value) & 3u) == 0);
            const auto decoded = ((terms.place + 4u) & 0xf0000000u) |
                ((result.projected & 0x03ffffffu) << 2u);
            result.decoded_jump_target = decoded;
            result.jump_region_matches = (decoded & 0xf0000000u) == (value & 0xf0000000u);
            return result;
        }
    case 8u:
        {
            if (!local)
            {
                return std::unexpected(e_field_error::unsupported_model);
            }
            const auto value = mips_signed_low(raw) + terms.literal_delta;
            return mips_field_result(raw, value, 0xffffu, value);
        }
    case 9u:
    case 11u:
        if (!external)
        {
            return std::unexpected(e_field_error::unsupported_model);
        }
        return mips_field_result(raw, terms.got_offset, 0xffffu, terms.got_offset);
    case 21u:
    case 30u:
        {
            if (!external)
            {
                return std::unexpected(e_field_error::unsupported_model);
            }
            const auto high = static_cast<std::uint32_t>(
                (std::uint64_t{terms.got_offset} + 0x8000u) >> 16u);
            const auto value = high + (raw & 0xffffu);
            return mips_field_result(raw, value, 0xffffu, value);
        }
    case 22u:
    case 31u:
        if (!external)
        {
            return std::unexpected(e_field_error::unsupported_model);
        }
        return mips_field_result(raw, terms.got_offset, 0xffffu, terms.got_offset);
    default:
        return std::unexpected(e_field_error::unsupported_type);
    }
}
}
