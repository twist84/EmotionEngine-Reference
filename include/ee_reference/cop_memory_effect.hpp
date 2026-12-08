#pragma once

#include <ee_reference/ee_encoding_audit.hpp>
#include <ee_reference/vu_state.hpp>

#include <expected>

namespace ee_reference
{
enum class e_cop_memory_bank { fpr, vu0_vf };
enum class e_cop_memory_error { unsupported, alignment };

struct s_cop_memory_effect
{
    s_ee_memory_address address;
    std::uint32_t window_base;
    e_cop_memory_bank bank;
    unsigned reg, width_bytes;
    bool store;
    std::uint16_t memory_mask;
    // Numerical low-to-high words; FPR occupies only word zero.
    std::optional<s_vu_vector> destination;
    std::array<std::uint8_t,16> store_bytes;
};

// Pure little-endian projection at a successful access boundary. The
// caller establishes usability, translation, memory and register readiness.
// No GPR data write, arithmetic conversion, interlock or command delivery.
constexpr std::expected<s_cop_memory_effect, e_cop_memory_error>
specified_coprocessor_memory_effect(std::uint32_t word, std::uint32_t base_low32,
    s_vu_vector source, const std::array<std::uint8_t,16>& memory)
{
    const auto address = specified_coprocessor_memory_address(word, base_low32);
    if (!address)
    {
        return std::unexpected(e_cop_memory_error::unsupported);
    }
    if (address->alignment_fault)
    {
        return std::unexpected(e_cop_memory_error::alignment);
    }
    const auto op = word >> 26u;
    const bool vector = op == 54u || op == 62u;
    const bool store = op == 57u || op == 62u;
    const auto reg = (word >> 16u) & 31u;
    const unsigned width = vector ? 16u : 4u;
    const auto offset = address->effective & 15u;
    s_cop_memory_effect result{*address, address->effective & ~15u,
        vector ? e_cop_memory_bank::vu0_vf : e_cop_memory_bank::fpr,
        reg, width, store, 0u, {}, {}};
    if (vector && reg == 0u)
    {
        source = specified_vf0;
    }
    s_vu_vector value{};
    for (unsigned i = 0u; i < width; ++i)
    {
        const auto m = offset + i;
        const auto shift = (i % 4u) * 8u;
        result.memory_mask |= static_cast<std::uint16_t>(1u << m);
        if (store)
        {
            result.store_bytes[m] = static_cast<std::uint8_t>(source[i / 4u] >> shift);
        }
        else
        {
            value[i / 4u] |= std::uint32_t{memory[m]} << shift;
        }
    }
    // FPR0 is ordinary storage. VF0 discards the load destination, not
    // the selected memory bytes. The other bank is never changed here.
    if (!store && (!vector || reg != 0u))
    {
        result.destination = value;
    }
    return result;
}
}
