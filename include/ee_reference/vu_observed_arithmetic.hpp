#pragma once

#include <ee_reference/vu_state.hpp>
#include <ee_reference/vu_observed_fp.hpp>

namespace ee_reference
{
// Source-observed arithmetic only, not a physical ACC representation.
// Keep the overflow latch explicit rather than inferring it from a
// saturated word, which can also be an ordinary representable value.
struct s_vu_observed_acc_lane
{
    std::uint32_t bits{};
    bool overflow{};
};

struct s_vu_observed_mac_lane
{
    vu_observed_fp::s_fmac_word final;
    unsigned product_sticky;
};

constexpr s_vu_observed_mac_lane evaluate_vu_observed_mac_lane(
    s_vu_observed_acc_lane acc,std::uint32_t a,std::uint32_t b,bool subtract)
{
    const auto product = vu_observed_fp::multiply_word(a,b);
    const auto signed_product = product.bits ^ (subtract ? 0x80000000u : 0u);
    auto result = vu_observed_fp::add_word(acc.bits,signed_product);
    if (product.overflow)
    {
        result = {signed_product,true,false};
    }
    else if (acc.overflow)
    {
        result = {(acc.bits & 0x80000000u)|0x7fffffffu,true,false};
    }
    unsigned sticky = product.underflow ? 0x100u : 0u;
    if (!product.overflow && (acc.overflow || result.overflow || result.underflow))
    {
        if (vu_observed_fp::exponent(product.bits) == 0)
        {
            sticky |= 0x40u;
        }
        if ((product.bits & 0x80000000u) != 0)
        {
            sticky |= 0x80u;
        }
    }
    return {result,sticky};
}

// The source model uses raw denominator sign for I even on -0
// and can raise I and D together. This is not a normative exception
// rule or a replacement for the original mathematical candidate.
constexpr std::optional<s_vu_fdiv_result> evaluate_vu_observed_fdiv(
    e_vu_fdiv_op op,std::uint32_t a,std::uint32_t b)
{
    if (op != e_vu_fdiv_op::div && op != e_vu_fdiv_op::sqrt &&
        op != e_vu_fdiv_op::rsqrt)
    {
        return {};
    }
    const bool root = op != e_vu_fdiv_op::div;
    const bool division = op != e_vu_fdiv_op::sqrt;
    const bool zero_a = vu_observed_fp::exponent(a) == 0;
    const bool zero_b = vu_observed_fp::exponent(b) == 0;
    const auto denominator = root ? vu_observed_fp::root(b) : b;
    return s_vu_fdiv_result{
        division ? vu_observed_fp::quotient(a,denominator) : denominator,
        (root && (b>>31u)!=0) || (division && zero_b && zero_a),
        division && zero_b && !zero_a,op == e_vu_fdiv_op::rsqrt ? 13u : 7u};
}
}
