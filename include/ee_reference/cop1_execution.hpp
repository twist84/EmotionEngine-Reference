#pragma once

#include <ee_reference/fpu_candidate.hpp>

#include <array>
#include <optional>

namespace ee_reference
{
struct s_cop1_local_state
{
    std::array<std::uint32_t,32> fpr{};
    std::uint32_t acc{}, fcr31{0x01000001u};
    std::uint8_t revision{};
    // Engaged only for the explicit independent overflow-latch model.
    // Empty retains the historical raw-maximum candidate.
    std::optional<bool> acc_overflow{};
    constexpr bool operator==(const s_cop1_local_state&) const = default;
};

enum class e_cop1_local_status { completed, unsupported, invalid_fields, unusable, need_gpr, external_memory, branch_boundary };

struct s_cop1_gpr_write
{
    unsigned index;
    std::uint64_t low64;
};

struct s_cop1_branch
{
    bool taken, execute_delay;
    std::uint32_t successor;
};

struct s_cop1_local_result
{
    e_cop1_local_status status;
    std::optional<s_cop1_gpr_write> gpr{};
    std::optional<s_cop1_branch> branch{};
};

namespace cop1_local_detail
{
enum class e_kind { arithmetic, accumulate, compare };
struct s_entry
{
    std::uint32_t mask, value;
    e_kind kind;
    unsigned operation;
};

inline constexpr s_entry entries[] =
{
    {0xffe0003fu, 0x46000000u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::add)},
    {0xffe0003fu, 0x46000001u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::sub)},
    {0xffe0003fu, 0x46000002u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::mul)},
    {0xffe0003fu, 0x46000003u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::div)},
    {0xffe0f83fu, 0x46000004u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::sqrt)},
    {0xffff003fu, 0x46000005u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::abs)},
    {0xffff003fu, 0x46000006u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::mov)},
    {0xffff003fu, 0x46000007u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::neg)},
    {0xffe0003fu, 0x46000016u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::rsqrt)},
    {0xffe007ffu, 0x46000018u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::adda)},
    {0xffe007ffu, 0x46000019u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::suba)},
    {0xffe007ffu, 0x4600001au, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::mula)},
    {0xffe0003fu, 0x4600001cu, e_kind::accumulate, static_cast<unsigned>(e_fpu_acc_candidate_op::madd)},
    {0xffe0003fu, 0x4600001du, e_kind::accumulate, static_cast<unsigned>(e_fpu_acc_candidate_op::msub)},
    {0xffe007ffu, 0x4600001eu, e_kind::accumulate, static_cast<unsigned>(e_fpu_acc_candidate_op::madda)},
    {0xffe007ffu, 0x4600001fu, e_kind::accumulate, static_cast<unsigned>(e_fpu_acc_candidate_op::msuba)},
    {0xffff003fu, 0x46000024u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::cvt_w_s)},
    {0xffe0003fu, 0x46000028u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::max)},
    {0xffe0003fu, 0x46000029u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::min)},
    {0xffe007ffu, 0x46000030u, e_kind::compare, static_cast<unsigned>(e_spec_fpu_compare::always_false)},
    {0xffe007ffu, 0x46000032u, e_kind::compare, static_cast<unsigned>(e_spec_fpu_compare::equal)},
    {0xffe007ffu, 0x46000034u, e_kind::compare, static_cast<unsigned>(e_spec_fpu_compare::less)},
    {0xffe007ffu, 0x46000036u, e_kind::compare, static_cast<unsigned>(e_spec_fpu_compare::less_equal)},
    {0xffff003fu, 0x46800020u, e_kind::arithmetic, static_cast<unsigned>(e_fpu_candidate_op::cvt_s_w)},
};

constexpr std::uint64_t sign_extend(std::uint32_t value)
{
    return std::uint64_t{value} | ((value & 0x80000000u) != 0u ? 0xffffffff00000000ull : 0ull);
}
}

// Explicitly retire one local word using the existing numerical
// candidate (including raw-maximum ACC proxy). No pipeline, memory
// access, exception delivery or branch delay execution. Caller supplies
// usable context, GPR operand and PC. FPR zero is ordinary storage.
constexpr s_cop1_local_result retire_cop1_candidate(s_cop1_local_state& state,
    std::uint32_t word, bool usable, std::optional<std::uint64_t> gpr_low64 = {},
    std::uint32_t pc = 0u, bool in_delay = false)
{
    using status = e_cop1_local_status;
    const auto opcode = word >> 26u;
    if (opcode != 17u && opcode != 49u && opcode != 57u)
    {
        return {status::unsupported};
    }
    if (!usable)
    {
        return {status::unusable};
    }
    if (opcode == 49u || opcode == 57u)
    {
        return {status::external_memory};
    }
    const auto rs = (word >> 21u) & 31u;
    const auto ft = (word >> 16u) & 31u;
    const auto fs = (word >> 11u) & 31u;
    const auto fd = (word >> 6u) & 31u;
    if (rs == 0u || rs == 2u || rs == 4u || rs == 6u)
    {
        if ((word & 2047u) != 0u || (rs == 2u && fs != 0u && fs != 31u) ||
            (rs == 6u && fs != 31u))
        {
            return {status::invalid_fields};
        }
        if (rs == 0u || rs == 2u)
        {
            if (ft == 0u)
            {
                return {status::completed};
            }
            const auto value = rs == 0u ? state.fpr[fs] : fs == 0u ?
                specified_fcr0(state.revision) : specified_fcr31_readback(state.fcr31);
            return {status::completed, s_cop1_gpr_write{ft,cop1_local_detail::sign_extend(value)}};
        }
        if (ft != 0u && !gpr_low64)
        {
            return {status::need_gpr};
        }
        const auto value = ft == 0u ? 0u : static_cast<std::uint32_t>(*gpr_low64);
        if (rs == 4u)
        {
            state.fpr[fs] = value;
        }
        else
        {
            state.fcr31 = specified_fcr31_readback(value);
        }
        return {status::completed};
    }
    if (rs == 8u)
    {
        if (ft > 3u || (pc & 3u) != 0u || in_delay)
        {
            return {status::invalid_fields};
        }
        const bool condition = (state.fcr31 & 0x00800000u) != 0u;
        const bool taken = condition == ((ft & 1u) != 0u);
        const auto immediate = word & 0xffffu;
        const auto displacement = (immediate | ((immediate & 0x8000u) != 0u ? 0xffff0000u : 0u)) << 2u;
        return {status::branch_boundary, {}, s_cop1_branch{
            taken, taken || (ft & 2u) == 0u, taken ? pc + 4u + displacement : pc + 8u}};
    }
    for (const auto& entry : cop1_local_detail::entries)
    {
        if ((word & 0xffe0003fu) != entry.value)
        {
            continue;
        }
        if ((word & entry.mask) != entry.value)
        {
            return {status::invalid_fields};
        }
        if (entry.kind == cop1_local_detail::e_kind::compare)
        {
            state.fcr31 = *specified_fpu_compare(static_cast<e_spec_fpu_compare>(entry.operation),
                state.fpr[fs],state.fpr[ft],state.fcr31);
            return {status::completed};
        }
        const auto operation = static_cast<e_fpu_candidate_op>(entry.operation);
        const auto result = entry.kind == cop1_local_detail::e_kind::accumulate ?
            evaluate_fpu_acc_latched_candidate(static_cast<e_fpu_acc_candidate_op>(entry.operation),
                state.acc,state.acc_overflow.value_or((state.acc & 0x7fffffffu) == 0x7fffffffu),
                state.fpr[fs],state.fpr[ft],state.fcr31) :
            evaluate_fpu_candidate(operation,operation == e_fpu_candidate_op::sqrt ?
                state.fpr[ft] : state.fpr[fs],state.fpr[ft],state.fcr31);
        if (!result)
        {
            return {status::unsupported};
        }
        if (result->destination == e_fpu_candidate_destination::acc)
        {
            state.acc = result->bits;
            if (state.acc_overflow.has_value())
            {
                state.acc_overflow = (result->fcr31 & 0x8000u) != 0u;
            }
        }
        else
        {
            state.fpr[fd] = result->bits;
        }
        state.fcr31 = result->fcr31;
        return {status::completed};
    }
    return {status::unsupported};
}
}
