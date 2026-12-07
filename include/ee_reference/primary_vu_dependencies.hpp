#pragma once

#include <ee_reference/primary_vu_placement.hpp>

namespace ee_reference
{
// EE-VU pp.44-46,49-50,211. The caller identifies an actual
// pending destination and candidate operand, not an opcode guess.
enum class e_primary_vu_bank { vf, vi, special };
enum class e_primary_vu_producer { fmac, integer_calculation, integer_load, other };
enum class e_primary_vu_dependency { no_wait, wait_writeback, unspecified };

struct s_primary_vu_operand
{
    e_primary_vu_bank bank;
    unsigned index,lanes;
};

constexpr bool primary_vu_operand_valid(s_primary_vu_operand operand)
{
    switch (operand.bank)
    {
    case e_primary_vu_bank::vf: return operand.index < 32u && operand.lanes < 16u;
    case e_primary_vu_bank::vi: return operand.index < 16u && operand.lanes == 0u;
    case e_primary_vu_bank::special: return operand.lanes == 0u;
    }
    return false;
}

constexpr e_primary_vu_dependency primary_vu_dependency(
    bool macro,bool same_pair,s_primary_vu_operand pending,s_primary_vu_operand next,
    e_primary_vu_producer producer,bool next_write)
{
    using d = e_primary_vu_dependency;
    using b = e_primary_vu_bank;
    using p = e_primary_vu_producer;
    if (!primary_vu_operand_valid(pending) || !primary_vu_operand_valid(next) ||
        (producer != p::fmac && producer != p::integer_calculation &&
         producer != p::integer_load && producer != p::other) || (macro && same_pair))
    {
        return d::unspecified;
    }
    if (pending.bank == b::special || next.bank == b::special)
    {
        // Special-resource synchronization is a separate query.
        return d::unspecified;
    }
    if (pending.index == 0u || next.index == 0u || pending.index != next.index ||
        (pending.bank == b::vf && pending.lanes == 0u) ||
        (next.bank == b::vf && next.lanes == 0u))
    {
        return d::no_wait;
    }
    if (macro)
    {
        return d::wait_writeback;
    }
    if (same_pair || pending.bank != next.bank)
    {
        return d::no_wait;
    }
    if (pending.bank == b::vf && (pending.lanes & next.lanes) == 0u)
    {
        return d::no_wait;
    }
    if (next_write)
    {
        // Micro WAW and younger VI writes are not settled by the RAW rule.
        return d::unspecified;
    }
    if (pending.bank == b::vf)
    {
        return d::wait_writeback;
    }
    return producer == p::integer_load ? d::wait_writeback :
        producer == p::integer_calculation ? d::no_wait : d::unspecified;
}

// EE-VU pp.44-45. Inputs are nonempty ordinary writes to the
// SAME nonconstant register at an already observed S boundary.
// Whole-register priority, not component-wise merging.
enum class e_primary_vu_writer { lower, upper, cop2 };
constexpr std::optional<e_primary_vu_writer> primary_vu_write_priority(
    bool lower,bool upper,bool cop2)
{
    using w = e_primary_vu_writer;
    if (cop2)
    {
        return w::cop2;
    }
    if (upper)
    {
        return w::upper;
    }
    return lower ? std::optional<w>{w::lower} : std::nullopt;
}

// EE-VU pp.40-41. Masks denote affected flag classes, not
// numeric flag values or a choice of masked-lane behavior.
enum class e_primary_vu_flag_effect { none, fmac, product_sum, clip, div, sqrt, rsqrt, fcset, fsset };
struct s_primary_vu_flag_fields
{
    std::uint32_t mac,status_result,status_sticky,status_clear,clip;
    bool sticky_replace,clip_replace,product_sticky;
};

constexpr std::optional<s_primary_vu_flag_fields> primary_vu_flag_fields(e_primary_vu_flag_effect effect)
{
    using e = e_primary_vu_flag_effect;
    using f = s_primary_vu_flag_fields;
    switch (effect)
    {
    case e::none: return f{};
    case e::fmac: return f{0xffffu,0xfu,0x3c0u,0u,0u,false,false,false};
    case e::product_sum: return f{0xffffu,0xfu,0x3c0u,0u,0u,false,false,true};
    case e::clip: return f{0u,0u,0u,0u,0xffffffu,false,false,false};
    case e::div:
    case e::rsqrt: return f{0u,0x30u,0xc00u,0u,0u,false,false,false};
    case e::sqrt: return f{0u,0x10u,0x400u,0x20u,0u,false,false,false};
    case e::fcset: return f{0u,0u,0u,0u,0xffffffu,false,true,false};
    case e::fsset: return f{0u,0u,0xfc0u,0u,0u,true,false,false};
    }
    return {};
}

enum class e_primary_vu_flag_collision { independent, lower_clip_replaces, unresolved_status, unspecified };

// Only simultaneous flag writes from an upper/lower pair, not
// independent FDIV and FSSET retirements. pp.40-41,157 conflict
// on general flag-set priority versus FSSET sticky-only effects.
constexpr e_primary_vu_flag_collision primary_vu_flag_collision(
    e_primary_vu_flag_effect upper,e_primary_vu_flag_effect lower)
{
    using e = e_primary_vu_flag_effect;
    using c = e_primary_vu_flag_collision;
    if ((upper != e::none && upper != e::fmac && upper != e::product_sum && upper != e::clip) ||
        (lower != e::none && lower != e::div && lower != e::sqrt && lower != e::rsqrt &&
         lower != e::fcset && lower != e::fsset))
    {
        return c::unspecified;
    }
    if (upper == e::clip && lower == e::fcset)
    {
        return c::lower_clip_replaces;
    }
    if ((upper == e::fmac || upper == e::product_sum) && lower == e::fsset)
    {
        return c::unresolved_status;
    }
    return c::independent;
}

enum class e_primary_vu_publication { fmac, integer_calculation, integer_load, div, sqrt, rsqrt };
struct s_primary_vu_publication
{
    unsigned t_to_writeback,t_to_ordinary_operand;
};

// Nominal cycles measured from T, assuming no external stalls.
// Ordinary operand bypass is not physical CCR readback.
constexpr std::optional<s_primary_vu_publication> primary_vu_publication(e_primary_vu_publication op)
{
    using e = e_primary_vu_publication;
    using s = s_primary_vu_publication;
    switch (op)
    {
    case e::fmac:
    case e::integer_load: return s{4u,4u};
    case e::integer_calculation: return s{4u,1u};
    case e::div:
    case e::sqrt: return s{7u,7u};
    case e::rsqrt: return s{13u,13u};
    }
    return {};
}
}
