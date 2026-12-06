#pragma once

#include <cstdint>

namespace ee_reference
{
enum class e_cop0_transfer_bank { ordinary, debug, performance_control, performance_counter };
enum class e_cop0_transfer_status { outside_family, outside_fields, recognized };

struct s_cop0_transfer
{
    e_cop0_transfer_status status;
    e_cop0_transfer_bank bank;
    unsigned rt, index;
    bool write;
};

// EE-ISA v6.0 pp.317–336. The generic MFC0/MTC0 selector also
// contains the specialized debug/performance encodings. Distinguish
// canonical field forms without changing the broad instruction decoder.
// Ordinary register index recognition does not establish register legality.
constexpr s_cop0_transfer classify_cop0_transfer(std::uint32_t word)
{
    s_cop0_transfer result{e_cop0_transfer_status::outside_family,
        e_cop0_transfer_bank::ordinary, (word >> 16u) & 31u,
        (word >> 11u) & 31u, (word & 0x00800000u) != 0u};
    if ((word & 0xff600000u) != 0x40000000u)
    {
        return result;
    }
    const unsigned low = word & 2047u;
    result.status = e_cop0_transfer_status::outside_fields;
    if (result.index == 24u)
    {
        result.bank = e_cop0_transfer_bank::debug;
        result.index = low;
        if (low == 0u || (low >= 2u && low <= 7u))
        {
            result.status = e_cop0_transfer_status::recognized;
        }
    }
    else if (result.index == 25u)
    {
        result.index = (low >> 1u) & 31u;
        result.bank = (low & 1u) != 0u ?
            e_cop0_transfer_bank::performance_counter : e_cop0_transfer_bank::performance_control;
        if (low == 0u || low == 1u || low == 3u)
        {
            result.status = e_cop0_transfer_status::recognized;
        }
    }
    else if (low == 0u)
    {
        result.status = e_cop0_transfer_status::recognized;
    }
    return result;
}

enum class e_cop0_transfer_value_status
{
    unavailable, suppressed, read_low64, write_low32, counter_value_undefined
};

struct s_cop0_transfer_value
{
    e_cop0_transfer_value_status status;
    std::uint64_t value;
    bool sync_p_for_guaranteed_update;
};

// A local data projection only: caller supplies the register read value
// or GPR source and explicit coprocessor usability/counter activity.
// Writes are requested values, not writable masks or committed storage.
// No timing, cache effects, exception delivery or GPR upper-half write.
constexpr s_cop0_transfer_value project_cop0_transfer_value(
    std::uint32_t word, bool usable, std::uint32_t register_value,
    std::uint64_t gpr_low64, bool counter_active)
{
    const auto transfer = classify_cop0_transfer(word);
    if (!usable || transfer.status != e_cop0_transfer_status::recognized)
    {
        return {e_cop0_transfer_value_status::unavailable, 0u, false};
    }
    if (!transfer.write)
    {
        if (transfer.rt == 0u)
        {
            return {e_cop0_transfer_value_status::suppressed, 0u, false};
        }
        const auto high = (register_value & 0x80000000u) != 0u ? 0xffffffff00000000ull : 0ull;
        return {e_cop0_transfer_value_status::read_low64, high | register_value, false};
    }
    if (transfer.bank == e_cop0_transfer_bank::performance_counter && counter_active)
    {
        return {e_cop0_transfer_value_status::counter_value_undefined, 0u, true};
    }
    return {e_cop0_transfer_value_status::write_low32,
        transfer.rt == 0u ? 0u : static_cast<std::uint32_t>(gpr_low64), true};
}
}
