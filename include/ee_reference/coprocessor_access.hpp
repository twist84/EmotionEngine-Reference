#pragma once

#include <ee_reference/reference.hpp>

namespace ee_reference
{
// Scoped source models, not architectural writable masks or privilege rules.
enum class e_cop0_write_policy
{
    invalid_index, ignored, assign, assign_ack_timer, assign_wired
};

constexpr e_cop0_write_policy observed_cop0_write_policy(unsigned index)
{
    switch (index)
    {
    case 1:
    case 8:
    case 13:
    case 15:
        return e_cop0_write_policy::ignored;
    case 11:
        return e_cop0_write_policy::assign_ack_timer;
    case 6:
        return e_cop0_write_policy::assign_wired;
    default:
        return index < 32 ? e_cop0_write_policy::assign : e_cop0_write_policy::invalid_index;
    }
}

// Only the direct register update and its local side effects. No scheduler
// synchronization, interrupt delivery, register selection or TLB operation.
struct s_cop0_write_observation
{
    e_cop0_write_policy policy;
    std::optional<std::uint32_t> register_value;
    std::uint32_t cause_clear_mask;
    std::optional<std::uint32_t> random_value;
};

constexpr s_cop0_write_observation observe_cop0_write(unsigned index, std::uint32_t value)
{
    const auto policy = observed_cop0_write_policy(index);
    s_cop0_write_observation result{policy, {}, 0, {}};
    if (policy != e_cop0_write_policy::ignored && policy != e_cop0_write_policy::invalid_index)
    {
        result.register_value = value;
        if (policy == e_cop0_write_policy::assign_ack_timer)
        {
            result.cause_clear_mask = 1u << 15u;
        }
        else if (policy == e_cop0_write_policy::assign_wired && value < 48u)
        {
            result.random_value = 47u;
        }
    }
    return result;
}

enum class e_fcr_read_policy { invalid_index, revision_alias, masked_fcr31_alias };
enum class e_fcr_write_policy { invalid_index, ignored, assign_fcr31 };

struct s_fcr_access_observation
{
    e_fcr_read_policy read;
    e_fcr_write_policy write;
    std::optional<std::uint32_t> read_mask;
    std::optional<std::uint32_t> read_or;
};

// Pinned PCSX2 interpreter access paths. Aliasing is an implementation
// observation, not evidence that every encoded control index is legal.
constexpr s_fcr_access_observation observed_fcr_access(unsigned index)
{
    if (index >= 32)
    {
        return {e_fcr_read_policy::invalid_index, e_fcr_write_policy::invalid_index, {}, {}};
    }
    if (index < 16)
    {
        return {e_fcr_read_policy::revision_alias, e_fcr_write_policy::ignored, {}, {}};
    }
    return {e_fcr_read_policy::masked_fcr31_alias,
        index == 31 ? e_fcr_write_policy::assign_fcr31 : e_fcr_write_policy::ignored,
        0x0083c078u, 0x01000001u};
}

// Revision is caller-supplied: no assumed hardware revision value.
constexpr std::optional<std::uint32_t> observe_cfc1(unsigned index, unsigned target_gpr,
    std::uint32_t fcr31, std::uint32_t revision)
{
    const auto policy = observed_fcr_access(index);
    if (target_gpr == 0 || target_gpr >= 32 || policy.read == e_fcr_read_policy::invalid_index)
    {
        return {};
    }
    if (policy.read == e_fcr_read_policy::revision_alias)
    {
        return revision;
    }
    return (fcr31 & *policy.read_mask) | *policy.read_or;
}

constexpr std::optional<std::uint32_t> observe_ctc1(unsigned index, std::uint32_t value)
{
    return observed_fcr_access(index).write == e_fcr_write_policy::assign_fcr31
        ? std::optional<std::uint32_t>{value} : std::nullopt;
}
}
