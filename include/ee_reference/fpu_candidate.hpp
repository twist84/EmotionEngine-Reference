#pragma once

#include <ee_reference/primary_constraints.hpp>

#include <bit>

namespace ee_reference
{
// Integer-only mathematical candidate, not a bit-accurate hardware FPU.
// In particular, alignment, multiply rounding and accumulator internals
// may differ from this exact-value / truncation baseline.
enum class e_fpu_candidate_op
{
    abs, mov, neg, min, max, cvt_s_w, cvt_w_s, add, sub, mul, div,
    adda, suba, mula, sqrt, rsqrt
};

enum class e_fpu_candidate_destination { fpr, acc };

struct s_fpu_candidate
{
    std::uint32_t bits, fcr31;
    e_fpu_candidate_destination destination;
};

namespace fpu_candidate_detail
{
struct s_number
{
    std::uint64_t significand;
    int exponent;
    bool negative;
};

struct s_packed
{
    std::uint32_t bits, cause;
};

constexpr s_number unpack(std::uint32_t bits)
{
    const auto exp = (bits >> 23u) & 255u;
    return {exp == 0 ? 0u : (bits & 0x7fffffu) | 0x800000u,
        static_cast<int>(exp) - 150, (bits >> 31u) != 0};
}

constexpr s_packed pack(s_number value)
{
    const std::uint32_t sign = value.negative ? 0x80000000u : 0u;
    if (value.significand == 0)
    {
        return {sign, 0};
    }
    const int high = static_cast<int>(std::bit_width(value.significand)) - 1;
    const int exp = value.exponent + high + 127;
    if (exp < 1)
    {
        return {sign, 0x4000u};
    }
    if (exp > 255)
    {
        return {sign | 0x7fffffffu, 0x8000u};
    }
    const auto mantissa = high >= 23 ? value.significand >> (high - 23) :
        value.significand << (23 - high);
    return {sign | (static_cast<std::uint32_t>(exp) << 23u) |
        (static_cast<std::uint32_t>(mantissa) & 0x7fffffu), 0};
}

// A nonzero discarded tail is represented by one low bit. The 32
// extra bits leave sufficient precision for truncation after cancellation
// of two 24-bit operands, including a borrow from a very small operand.
constexpr std::uint64_t align(std::uint64_t value, unsigned distance)
{
    if (distance == 0)
    {
        return value;
    }
    if (distance >= 64)
    {
        return value != 0 ? 1u : 0u;
    }
    return (value >> distance) | ((value & ((std::uint64_t{1} << distance) - 1u)) != 0 ? 1u : 0u);
}

constexpr s_packed add(s_number a, s_number b)
{
    const int exp = a.exponent > b.exponent ? a.exponent : b.exponent;
    const auto x = align(a.significand << 32u, static_cast<unsigned>(exp - a.exponent));
    const auto y = align(b.significand << 32u, static_cast<unsigned>(exp - b.exponent));
    if (a.negative == b.negative)
    {
        return pack({x + y, exp - 32, a.negative});
    }
    return pack({x >= y ? x - y : y - x, exp - 32,
        x == y ? false : x > y ? a.negative : b.negative});
}

constexpr std::uint32_t raw_order(std::uint32_t bits)
{
    return (bits >> 31u) != 0 ? ~bits : bits ^ 0x80000000u;
}

// Integer square root of a 48-bit radicand. Nearest rounding is an
// observed candidate, not an assertion about the physical FDIV unit.
constexpr s_packed square_root(s_number value)
{
    if (value.significand == 0)
    {
        return {0, 0}; // historical SQRT(-0) gives +0; manual differs
    }
    const int exp = value.exponent + 23;
    const unsigned odd = exp % 2 != 0 ? 1u : 0u;
    const auto radicand = value.significand << (23u + odd);
    std::uint64_t lo = 0, hi = 0x1000000u;
    for (; hi - lo > 1u;)
    {
        const auto mid = (lo + hi) / 2u;
        if (mid * mid <= radicand)
        {
            lo = mid;
        }
        else
        {
            hi = mid;
        }
    }
    if (radicand - lo * lo > lo)
    {
        ++lo;
    }
    auto result = pack({lo, (exp - static_cast<int>(odd)) / 2 - 23, false});
    result.cause = value.negative ? 0x20000u : 0u;
    return result;
}
}

// Operand order is semantic: SQRT takes its sole operand in a.
// FPR/ACC designation is explicit; no guest register is mutated.
// Result flags describe this candidate's rounded arithmetic only.
constexpr std::optional<s_fpu_candidate> evaluate_fpu_candidate(e_fpu_candidate_op op,
    std::uint32_t a, std::uint32_t b, std::uint32_t prior)
{
    using namespace fpu_candidate_detail;
    using o = e_fpu_candidate_op;
    const auto x = unpack(a);
    auto y = unpack(b);
    s_packed result{};
    unsigned affected = 0xc000u;
    auto destination = e_fpu_candidate_destination::fpr;
    switch (op)
    {
    case o::abs: result.bits = a & 0x7fffffffu; break;
    case o::neg: result.bits = a ^ 0x80000000u; break;
    case o::mov: result.bits = a; affected = 0; break;
    case o::min: result.bits = raw_order(a) <= raw_order(b) ? a : b; break;
    case o::max: result.bits = raw_order(a) >= raw_order(b) ? a : b; break;
    case o::cvt_w_s: result.bits = specified_cvt_w_s(a); affected = 0; break;
    case o::cvt_s_w:
        result = pack({(a >> 31u) != 0 ? 0u - a : a, 0, (a >> 31u) != 0});
        affected = 0;
        break;
    case o::adda: case o::suba:
        destination = e_fpu_candidate_destination::acc;
        [[fallthrough]];
    case o::add: case o::sub:
        if (op == o::sub || op == o::suba)
        {
            y.negative = !y.negative;
        }
        result = add(x, y);
        break;
    case o::mula:
        destination = e_fpu_candidate_destination::acc;
        [[fallthrough]];
    case o::mul:
        result = pack({x.significand * y.significand, x.exponent + y.exponent,
            x.negative != y.negative});
        break;
    case o::div:
        affected = 0x30000u;
        if (y.significand == 0)
        {
            const auto zero = *specified_div_zero(a, b, prior);
            return s_fpu_candidate{zero.bits, zero.fcr31, destination};
        }
        result = pack({(x.significand << 32u) / y.significand,
            x.exponent - y.exponent - 32, x.negative != y.negative});
        result.cause = 0; // DIV does not update O/U on saturation/flush
        break;
    case o::sqrt:
        affected = 0x30000u;
        result = square_root(x);
        break;
    case o::rsqrt:
    {
        affected = 0x30000u;
        // Staged rounded root then truncating division, not the actual
        // combined FDIV algorithm. ISA p.375 zero-divisor flag choice;
        // CORE p.163 conflicts on 0/0 and negative-zero sign.
        if (y.significand == 0)
        {
            result = {(a & 0x80000000u) | 0x7fffffffu, 0x10000u};
            break;
        }
        const auto root = unpack(square_root(y).bits);
        result = pack({(x.significand << 32u) / root.significand,
            x.exponent - root.exponent - 32, x.negative});
        result.cause = y.negative ? 0x20000u : 0u;
        break;
    }
    default: return {};
    }
    return s_fpu_candidate{result.bits, specified_fpu_flags(prior, affected, result.cause),
        destination};
}

// ACC raw maximum is a saturation candidate, not a reconstruction of
// the hidden overflow state. Product saturation takes precedence.
// The staged candidate retains independent multiply underflow sticky
// state; exact internal precision and all flag effects remain research.
enum class e_fpu_acc_candidate_op { madd, msub, madda, msuba };

// Explicit overflow-latch candidate. Keep the mathematical product
// and sum baseline; the independent latch models the distinction
// observed in the pinned PCSX2 recompiler, not hidden silicon state.
constexpr std::optional<s_fpu_candidate> evaluate_fpu_acc_latched_candidate(
    e_fpu_acc_candidate_op op, std::uint32_t acc, bool acc_overflow,
    std::uint32_t a, std::uint32_t b, std::uint32_t prior)
{
    using namespace fpu_candidate_detail;
    using o = e_fpu_acc_candidate_op;
    if ((op != o::madd && op != o::msub && op != o::madda && op != o::msuba) ||
        (acc_overflow && (acc & 0x7fffffffu) != 0x7fffffffu))
    {
        return {};
    }
    const auto x = unpack(a);
    const auto y = unpack(b);
    const bool subtract = op == o::msub || op == o::msuba;
    const auto product = pack({x.significand * y.significand,
        x.exponent + y.exponent, (x.negative != y.negative) != subtract});
    s_packed result{};
    if ((product.cause & 0x8000u) != 0)
    {
        result = product;
    }
    else if (acc_overflow)
    {
        result = {acc, 0x8000u};
    }
    else
    {
        result = add(unpack(acc), unpack(product.bits));
    }
    const auto sticky = (product.cause & 0x4000u) >> 11u;
    const auto destination = op == o::madda || op == o::msuba ?
        e_fpu_candidate_destination::acc : e_fpu_candidate_destination::fpr;
    return s_fpu_candidate{result.bits,
        specified_fpu_flags(prior | sticky, 0xc000u, result.cause), destination};
}

// Retain the existing raw-maximum proxy for historical comparisons.
// A true finite maximum can differ from a saturated maximum.
constexpr std::optional<s_fpu_candidate> evaluate_fpu_acc_candidate(
    e_fpu_acc_candidate_op op, std::uint32_t acc, std::uint32_t a,
    std::uint32_t b, std::uint32_t prior)
{
    return evaluate_fpu_acc_latched_candidate(op,acc,
        (acc & 0x7fffffffu) == 0x7fffffffu,a,b,prior);
}
}
