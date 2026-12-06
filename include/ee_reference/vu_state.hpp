#pragma once

#include <ee_reference/fpu_candidate.hpp>

#include <array>

namespace ee_reference
{
using s_vu_vector = std::array<std::uint32_t, 4>;

inline constexpr s_vu_vector specified_vf0{0, 0, 0, 0x3f800000u};

enum class e_vu_integer_op { add, sub, bit_and, bit_or, addi, addiu, subiu };

// Inputs are actual VI register values and decoded immediate values,
// not source-language labels or encoded five-bit immediate fields.
constexpr std::optional<std::uint16_t> specified_vu_integer(e_vu_integer_op op,
    std::uint16_t a, int b, unsigned destination)
{
    if (destination >= 16)
    {
        return {};
    }
    const bool valid = op == e_vu_integer_op::addi ? b >= -16 && b <= 15 :
        op == e_vu_integer_op::addiu || op == e_vu_integer_op::subiu ?
            b >= 0 && b <= 32767 : b >= 0 && b <= 65535;
    if (!valid)
    {
        return {};
    }
    unsigned result = 0;
    switch (op)
    {
    case e_vu_integer_op::add: case e_vu_integer_op::addi: case e_vu_integer_op::addiu:
        result = static_cast<unsigned>(a) + static_cast<unsigned>(b);
        break;
    case e_vu_integer_op::sub: case e_vu_integer_op::subiu:
        result = static_cast<unsigned>(a) - static_cast<unsigned>(b);
        break;
    case e_vu_integer_op::bit_and: result = a & static_cast<unsigned>(b); break;
    case e_vu_integer_op::bit_or: result = a | static_cast<unsigned>(b); break;
    default: return {};
    }
    return destination == 0 ? std::uint16_t{0} : static_cast<std::uint16_t>(result);
}

// All selected write lanes use architectural x/y/z/w array order.
// A zero destination discards the complete vector write.
constexpr s_vu_vector specified_vu_vector_write(s_vu_vector previous,
    const s_vu_vector& result, unsigned mask, unsigned destination)
{
    if (destination == 0)
    {
        return specified_vf0;
    }
    for (unsigned lane = 0; lane < 4; ++lane)
    {
        if ((mask & (8u >> lane)) != 0)
        {
            previous[lane] = result[lane];
        }
    }
    return previous;
}

// EE-VU pp.39–41. Caller supplies per-component arithmetic outcomes.
// Explicit sign/zero permit separate investigation of signed-zero rules.
struct s_vu_lane_flags
{
    bool zero, sign, underflow, overflow;
};

constexpr unsigned vu_flag_bits(s_vu_lane_flags flags)
{
    return (flags.zero ? 1u : 0u) | (flags.sign ? 2u : 0u) |
        (flags.underflow ? 4u : 0u) | (flags.overflow ? 8u : 0u);
}

struct s_vu_arithmetic_flags
{
    unsigned mac, status;
};

constexpr s_vu_arithmetic_flags specified_vu_fmac_flags(unsigned mask,
    const std::array<s_vu_lane_flags, 4>& final_flags, unsigned previous_status,
    const std::array<s_vu_lane_flags, 4>& product_flags = {})
{
    unsigned mac = 0, summary = 0, product = 0;
    for (unsigned lane = 0; lane < 4; ++lane)
    {
        if ((mask & (8u >> lane)) == 0)
        {
            continue;
        }
        const auto bits = vu_flag_bits(final_flags[lane]);
        summary |= bits;
        product |= vu_flag_bits(product_flags[lane]);
        for (unsigned flag = 0; flag < 4; ++flag)
        {
            if ((bits & (1u << flag)) != 0)
            {
                mac |= (8u >> lane) << (4u * flag);
            }
        }
    }
    return {mac, ((previous_status & 0xff0u) | summary | ((summary | product) << 6u))};
}

constexpr unsigned specified_vu_fdiv_flags(unsigned previous, bool invalid, bool zero_division)
{
    const auto current = (invalid ? 0x10u : 0u) | (zero_division ? 0x20u : 0u);
    return (previous & 0xfcfu) | current | (current << 6u);
}

constexpr unsigned specified_vu_fsset(unsigned previous, unsigned immediate)
{
    return (previous & 0x3fu) | (immediate & 0xfc0u);
}

// CLIP uses strict comparisons against absolute W and retains four
// six-bit results. Exponent-zero input is treated as zero.
constexpr unsigned specified_vu_clip(unsigned history, const s_vu_vector& xyz, std::uint32_t w)
{
    const auto magnitude = [](std::uint32_t bits)
    {
        return specified_fpu_zero(bits) ? 0u : bits & 0x7fffffffu;
    };
    unsigned result = 0;
    for (unsigned lane = 0; lane < 3; ++lane)
    {
        if (magnitude(xyz[lane]) > magnitude(w))
        {
            result |= 1u << (lane * 2u + (xyz[lane] >> 31u));
        }
    }
    return ((history << 6u) | result) & 0xffffffu;
}

constexpr unsigned specified_vu_fcget(unsigned clip)
{
    return clip & 0xfffu;
}

// Polynomial x^23+x^5+1. R holds only the mantissa; RGET adds
// the exponent/sign constant. RNEXT advances even for zero lane mask.
constexpr std::uint32_t specified_vu_rinit(std::uint32_t source)
{
    return source & 0x7fffffu;
}

constexpr std::uint32_t specified_vu_rxor(std::uint32_t r, std::uint32_t source)
{
    return (r ^ source) & 0x7fffffu;
}

constexpr std::uint32_t specified_vu_rnext(std::uint32_t r)
{
    return ((r << 1u) | (((r >> 22u) ^ (r >> 4u)) & 1u)) & 0x7fffffu;
}

constexpr std::uint32_t specified_vu_rget(std::uint32_t r)
{
    return 0x3f800000u | (r & 0x7fffffu);
}

// Fixed-point conversions use the exact mathematical truncation
// candidate; no claim of complete internal FMAC rounding.
constexpr std::optional<std::uint32_t> evaluate_vu_fixed_candidate(
    bool to_float, std::uint32_t bits, unsigned fractional)
{
    if (fractional != 0 && fractional != 4 && fractional != 12 && fractional != 15)
    {
        return {};
    }
    if (to_float)
    {
        return fpu_candidate_detail::pack({(bits >> 31u) != 0 ? 0u - bits : bits,
            -static_cast<int>(fractional), (bits >> 31u) != 0}).bits;
    }
    const auto exp = (bits >> 23u) & 255u;
    if (exp == 0 || exp + fractional < 127u)
    {
        return 0u;
    }
    if (exp + fractional > 157u)
    {
        return (bits >> 31u) != 0 ? 0x80000000u : 0x7fffffffu;
    }
    return specified_cvt_w_s((bits & 0x807fffffu) | ((exp + fractional) << 23u));
}

// Arithmetic candidate for explicit operand snapshots. The caller
// chooses vector, broadcast, I or Q input and supplies prior ACC.
// No decode, timing, hidden accumulator state or register mutation.
enum class e_vu_vector_op { add, sub, mul, madd, msub, abs, max, mini };
enum class e_vu_operand { vector, x, y, z, w, scalar };
struct s_vu_vector_result
{
    s_vu_vector value;
    unsigned mac, status;
};

constexpr std::optional<s_vu_vector_result> evaluate_vu_vector_candidate(
    e_vu_vector_op op, e_vu_operand operand, const s_vu_vector& source,
    const s_vu_vector& other, std::uint32_t scalar, const s_vu_vector& acc,
    s_vu_vector previous, unsigned mask, unsigned destination,
    unsigned prior_mac, unsigned prior_status, bool to_acc = false)
{
    using namespace fpu_candidate_detail;
    using o = e_vu_vector_op;
    if (mask > 15 || destination >= 32 ||
        static_cast<unsigned>(op) > static_cast<unsigned>(o::mini) ||
        static_cast<unsigned>(operand) > static_cast<unsigned>(e_vu_operand::scalar) ||
        (to_acc && (op == o::abs || op == o::max || op == o::mini)))
    {
        return {};
    }
    const auto flags_for = [](s_packed p)
    {
        return s_vu_lane_flags{specified_fpu_zero(p.bits), (p.bits >> 31u) != 0,
            (p.cause & 0x4000u) != 0, (p.cause & 0x8000u) != 0};
    };
    s_vu_vector values{};
    std::array<s_vu_lane_flags, 4> final_flags{}, product_flags{};
    for (unsigned lane = 0; lane < 4; ++lane)
    {
        if ((mask & (8u >> lane)) == 0)
        {
            continue;
        }
        const auto a = source[lane];
        const auto b = operand == e_vu_operand::scalar ? scalar :
            operand == e_vu_operand::vector ? other[lane] :
            other[static_cast<unsigned>(operand) - 1u];
        const auto x = unpack(a);
        auto y = unpack(b);
        s_packed result{};
        switch (op)
        {
        case o::abs: result.bits = a & 0x7fffffffu; break;
        case o::max: result.bits = raw_order(a) >= raw_order(b) ? a : b; break;
        case o::mini: result.bits = raw_order(a) <= raw_order(b) ? a : b; break;
        case o::sub:
            y.negative = !y.negative;
            [[fallthrough]];
        case o::add:
            result = add(x, y);
            break;
        case o::mul: case o::madd: case o::msub:
        {
            const auto product = pack({x.significand * y.significand,
                x.exponent + y.exponent, x.negative != y.negative});
            if (op == o::mul)
            {
                result = product;
                break;
            }
            product_flags[lane] = flags_for(product);
            auto staged = unpack(product.bits);
            if (op == o::msub)
            {
                staged.negative = !staged.negative;
            }
            result = add(unpack(acc[lane]), staged);
            break;
        }
        }
        values[lane] = result.bits;
        final_flags[lane] = flags_for(result);
    }
    const bool changes_flags = op != o::abs && op != o::max && op != o::mini;
    const auto flags = changes_flags ? specified_vu_fmac_flags(mask, final_flags, prior_status, product_flags) :
        s_vu_arithmetic_flags{prior_mac, prior_status};
    // ACC is a four-lane destination, not VF0. Its prior value is
    // the explicit accumulator snapshot, not the VF writeback operand.
    const auto value = to_acc ? specified_vu_vector_write(acc, values, mask, 1) :
        specified_vu_vector_write(previous, values, mask, destination);
    return s_vu_vector_result{value, flags.mac, flags.status};
}

// EE-VU pp.116–117: both instructions use the same cyclic operands.
// OPMSUB reverses the source order only when constructing a cross product.
// Reuse the existing staged FMAC candidate, retaining its rounding limits.
constexpr std::optional<s_vu_vector_result> evaluate_vu_outer_candidate(
    bool subtract, const s_vu_vector& source, const s_vu_vector& other,
    const s_vu_vector& acc, const s_vu_vector& previous, unsigned mask,
    unsigned destination, unsigned prior_mac, unsigned prior_status)
{
    if (mask != 14u || destination >= 32)
    {
        return {};
    }
    const s_vu_vector a{source[1], source[2], source[0], source[3]};
    const s_vu_vector b{other[2], other[0], other[1], other[3]};
    return evaluate_vu_vector_candidate(
        subtract ? e_vu_vector_op::msub : e_vu_vector_op::mul,
        e_vu_operand::vector, a, b, 0, acc, previous, mask,
        destination, prior_mac, prior_status, !subtract);
}

enum class e_vu_fdiv_op { div, sqrt, rsqrt };

struct s_vu_fdiv_result
{
    std::uint32_t bits;
    bool invalid, zero_division;
    unsigned latency;
};

// Operand a is fsf, b is ftf (SQRT ignores a). The VU exception
// classification is separate from COP1. Root/quotient rounding is
// the existing mathematical candidate, not the hardware algorithm.
constexpr std::optional<s_vu_fdiv_result> evaluate_vu_fdiv_candidate(
    e_vu_fdiv_op op, std::uint32_t a, std::uint32_t b)
{
    using namespace fpu_candidate_detail;
    if (op != e_vu_fdiv_op::div && op != e_vu_fdiv_op::sqrt &&
        op != e_vu_fdiv_op::rsqrt)
    {
        return {};
    }
    const auto x = unpack(a);
    const auto y = unpack(b);
    const unsigned latency = op == e_vu_fdiv_op::rsqrt ? 13u : 7u;
    if (op == e_vu_fdiv_op::sqrt)
    {
        return s_vu_fdiv_result{square_root(y).bits,
            y.negative && y.significand != 0, false, latency};
    }
    if (y.significand == 0)
    {
        const bool negative = op == e_vu_fdiv_op::div ?
            x.negative != y.negative : x.negative;
        return s_vu_fdiv_result{negative ? 0xffffffffu : 0x7fffffffu,
            x.significand == 0, x.significand != 0, latency};
    }
    const auto divisor = op == e_vu_fdiv_op::rsqrt ?
        unpack(square_root(y).bits) : y;
    const auto result = pack({(x.significand << 32u) / divisor.significand,
        x.exponent - divisor.exponent - 32, x.negative != divisor.negative});
    return s_vu_fdiv_result{result.bits,
        op == e_vu_fdiv_op::rsqrt && y.negative, false, latency};
}

// T-stage-relative Q state. Advance by actual elapsed cycles, not
// instruction count. No VF scoreboard, flag pipeline or E-stop engine
// is implied. STATUS is merged at publication, not captured at issue.
struct s_vu_q_pipeline
{
    std::uint32_t q{};
    unsigned status{};
    std::optional<s_vu_fdiv_result> pending{};
    unsigned remaining{};
};

constexpr void advance_vu_q(s_vu_q_pipeline& state, unsigned elapsed)
{
    if (state.pending)
    {
        if (elapsed >= state.remaining)
        {
            state.q = state.pending->bits;
            state.status = specified_vu_fdiv_flags(state.status,
                state.pending->invalid, state.pending->zero_division);
            state.pending.reset();
            state.remaining = 0;
        }
        else
        {
            state.remaining -= elapsed;
        }
    }
}

enum class e_vu_q_lower { other, waitq, div, sqrt, rsqrt };

struct s_vu_q_pair_result
{
    unsigned stall;
    std::uint32_t upper_q;
};

// Evaluate just the Q-dependent portion of a pair. Both halves share
// the stalled T stage; an ordinary Q read alone causes no stall.
// Caller supplies other hazard delay and actual operand snapshots.
constexpr std::optional<s_vu_q_pair_result> issue_vu_q_pair(
    s_vu_q_pipeline& state, e_vu_q_lower lower,
    std::uint32_t a, std::uint32_t b, unsigned other_stall = 0)
{
    std::optional<s_vu_fdiv_result> next;
    switch (lower)
    {
    case e_vu_q_lower::other: case e_vu_q_lower::waitq: break;
    case e_vu_q_lower::div: next = evaluate_vu_fdiv_candidate(e_vu_fdiv_op::div, a, b); break;
    case e_vu_q_lower::sqrt: next = evaluate_vu_fdiv_candidate(e_vu_fdiv_op::sqrt, a, b); break;
    case e_vu_q_lower::rsqrt: next = evaluate_vu_fdiv_candidate(e_vu_fdiv_op::rsqrt, a, b); break;
    default: return {};
    }
    unsigned stall = other_stall;
    if (lower != e_vu_q_lower::other && state.pending && state.remaining > stall)
    {
        stall = state.remaining;
    }
    advance_vu_q(state, stall);
    const auto upper_q = state.q;
    if (next)
    {
        state.pending = next;
        state.remaining = next->latency;
    }
    return s_vu_q_pair_result{stall, upper_q};
}
}
