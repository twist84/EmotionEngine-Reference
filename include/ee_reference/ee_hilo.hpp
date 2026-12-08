#pragma once

#include <ee_reference/integer_candidate.hpp>

#include <expected>
#include <optional>

namespace ee_reference
{
enum class e_scalar_hilo_error { unsupported, invalid_fields, non_word_input, zero_divisor };

struct s_scalar_hilo_result
{
    s_integer_gpr hi, lo;
    std::optional<unsigned> destination;
    std::optional<std::uint64_t> destination_low;
};

// Numerical projection only: limbs 0/1 are logical banks 0/1. No timing,
// raw register retirement, arithmetic exception, or undefined result guessed.
constexpr std::expected<s_scalar_hilo_result, e_scalar_hilo_error> specified_scalar_hilo(
    std::uint32_t word, std::uint64_t rs, std::uint64_t rt,
    s_integer_gpr hi, s_integer_gpr lo)
{
    using error = e_scalar_hilo_error;
    const auto selector = word & 0xfc00003fu;
    unsigned bank = 0u;
    bool accumulate = false, divide = false, unsigned_inputs = false;
    switch (selector)
    {
        case 0x00000018u: break;
        case 0x00000019u: unsigned_inputs = true; break;
        case 0x0000001au: divide = true; break;
        case 0x0000001bu: divide = true; unsigned_inputs = true; break;
        case 0x70000018u: bank = 1u; break;
        case 0x70000019u: bank = 1u; unsigned_inputs = true; break;
        case 0x7000001au: bank = 1u; divide = true; break;
        case 0x7000001bu: bank = 1u; divide = true; unsigned_inputs = true; break;
        case 0x70000000u: accumulate = true; break;
        case 0x70000001u: accumulate = true; unsigned_inputs = true; break;
        case 0x70000020u: bank = 1u; accumulate = true; break;
        case 0x70000021u: bank = 1u; accumulate = true; unsigned_inputs = true; break;
        default: return std::unexpected(error::unsupported);
    }
    if ((word & (divide ? 0x0000ffc0u : 0x000007c0u)) != 0u)
    {
        return std::unexpected(error::invalid_fields);
    }
    const auto sign_extend = [](std::uint32_t value) -> std::uint64_t
    {
        return std::uint64_t{value} | ((value & 0x80000000u) ? 0xffffffff00000000ULL : 0ULL);
    };
    rs = ((word >> 21u) & 31u) == 0u ? 0u : rs;
    rt = ((word >> 16u) & 31u) == 0u ? 0u : rt;
    const auto a = static_cast<std::uint32_t>(rs), b = static_cast<std::uint32_t>(rt);
    if (rs != sign_extend(a) || rt != sign_extend(b))
    {
        return std::unexpected(error::non_word_input);
    }
    const auto signed_word = [](std::uint32_t value) -> std::int64_t
    {
        return static_cast<std::int64_t>(value) - ((value & 0x80000000u) ? 0x100000000LL : 0LL);
    };
    if (divide)
    {
        if (b == 0u)
        {
            return std::unexpected(error::zero_divisor);
        }
        if (unsigned_inputs)
        {
            lo[bank] = sign_extend(a / b);
            hi[bank] = sign_extend(a % b);
        }
        else
        {
            // Widen first, including the signed minimum / -1 case.
            lo[bank] = sign_extend(static_cast<std::uint32_t>(signed_word(a) / signed_word(b)));
            hi[bank] = sign_extend(static_cast<std::uint32_t>(signed_word(a) % signed_word(b)));
        }
    }
    else
    {
        auto product = unsigned_inputs ? std::uint64_t{a} * b :
            static_cast<std::uint64_t>(signed_word(a) * signed_word(b));
        if (accumulate)
        {
            product += (hi[bank] << 32u) | static_cast<std::uint32_t>(lo[bank]);
        }
        hi[bank] = sign_extend(static_cast<std::uint32_t>(product >> 32u));
        lo[bank] = sign_extend(static_cast<std::uint32_t>(product));
    }
    const auto rd = (word >> 11u) & 31u;
    const bool writes_destination = !divide && rd != 0u;
    return s_scalar_hilo_result{hi, lo,
        writes_destination ? std::optional{rd} : std::nullopt,
        writes_destination ? std::optional{lo[bank]} : std::nullopt};
}
}
