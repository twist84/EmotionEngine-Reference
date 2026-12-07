#pragma once

#include <ee_reference/primary_vu_control.hpp>

namespace ee_reference
{
// EE-VU pp.18-19,55. Canonical EE windows; no mirror or arbitrary
// bus transaction acceptance inferred from the address map.
struct s_primary_vu_memory
{
    e_vu_unit unit;
    bool micro;
    std::uint32_t base,size_bytes;
    unsigned element_bytes;
};

constexpr std::optional<s_primary_vu_memory> primary_vu_memory(e_vu_unit unit,bool micro)
{
    if (unit != e_vu_unit::vu0 && unit != e_vu_unit::vu1)
    {
        return {};
    }
    const bool vu1 = unit == e_vu_unit::vu1;
    return s_primary_vu_memory{unit,micro,0x11000000u + (vu1 ? 0x8000u : 0u) +
        (micro ? 0u : 0x4000u),vu1 ? 16384u : 4096u,micro ? 8u : 16u};
}

struct s_primary_vu_memory_location
{
    s_primary_vu_memory memory;
    std::uint32_t offset;
    bool element_aligned;
    std::optional<bool> direct_access_documented;
};

constexpr std::optional<s_primary_vu_memory_location> primary_vu_memory_location(
    std::uint32_t address,std::optional<bool> vpu_operating)
{
    for (auto unit : {e_vu_unit::vu0,e_vu_unit::vu1})
    {
        for (bool micro : {false,true})
        {
            const auto memory = *primary_vu_memory(unit,micro);
            if (address >= memory.base && address - memory.base < memory.size_bytes)
            {
                const auto offset = address - memory.base;
                return s_primary_vu_memory_location{memory,offset,offset % memory.element_bytes == 0u,
                    vpu_operating ? std::optional<bool>{!*vpu_operating} : std::nullopt};
            }
        }
    }
    return {};
}

// EE-VU pp.53-54,204,249-250. VIF launch addresses are supplied
// in bytes by the caller (the VIF command parser owns scaling).
enum class e_primary_vu_launch { vcallms,vcallmsr,cmsar1,vif };
struct s_primary_vu_launch
{
    e_primary_vu_event_disposition disposition;
    std::optional<std::uint32_t> byte_address;
    std::optional<bool> address_in_range;
    bool concurrent_ee_vif_conflict;
    std::optional<e_primary_vu_state> next;
};

constexpr s_primary_vu_launch primary_vu_launch(e_vu_unit unit,e_primary_vu_state state,
    e_primary_vu_launch source,std::optional<std::uint32_t> value,bool concurrent_ee_vif = false)
{
    using d = e_primary_vu_event_disposition;
    using e = e_primary_vu_event;
    using l = e_primary_vu_launch;
    s_primary_vu_launch result{d::not_documented,{},{},false,{}};
    const auto memory = primary_vu_memory(unit,true);
    if (!memory)
    {
        return result;
    }
    e event{};
    bool pair_units = false;
    switch (source)
    {
    case l::vcallms:
    case l::vcallmsr:
        if (unit != e_vu_unit::vu0)
        {
            return result;
        }
        event = e::ee_call;
        pair_units = true;
        break;
    case l::cmsar1:
        if (unit != e_vu_unit::vu1)
        {
            return result;
        }
        event = e::cmsar1_write;
        break;
    case l::vif:
        event = e::vif_call;
        break;
    default: return result;
    }
    if (value)
    {
        const auto limit = source == l::vcallms ? 0x7fffu : 0xffffu;
        const bool raw_fits = source == l::vif || *value <= limit;
        const bool in_range = raw_fits && (pair_units ? *value < memory->size_bytes / 8u :
            *value < memory->size_bytes && (*value & 7u) == 0u);
        result.address_in_range = in_range;
        if (in_range)
        {
            result.byte_address = pair_units ? *value * 8u : *value;
        }
    }
    if (unit == e_vu_unit::vu0 && concurrent_ee_vif)
    {
        result.concurrent_ee_vif_conflict = true;
        result.disposition = d::indeterminate;
        return result;
    }
    const auto transition = primary_vu_transition(unit,state,event);
    result.disposition = transition.disposition;
    result.next = transition.next;
    if (transition.disposition == d::transition && !result.byte_address)
    {
        result.disposition = d::indeterminate;
        result.next.reset();
    }
    return result;
}

// EE-VU pp.53-54,61-64. Do not treat a literal lower word as an
// instruction. Report E-delay rules separately from unit/encoding.
struct s_primary_vu_placement
{
    s_spec_vu_pair_control control;
    s_vu_encoding_audit upper;
    std::optional<s_vu_encoding_audit> lower;
    bool nested_end_outside,lower_e_delay_outside;
};

constexpr s_primary_vu_placement primary_vu_placement(e_vu_unit unit,
    std::uint32_t lower,std::uint32_t upper,bool e_delay)
{
    const auto control = specified_vu_pair_control(upper);
    s_primary_vu_placement result{control,audit_vu_encoding(e_domain::vu_upper,upper,unit),
        {},e_delay && control.end,false};
    if (!control.literal)
    {
        result.lower = audit_vu_encoding(e_domain::vu_lower,lower,unit,e_delay);
        result.lower_e_delay_outside = result.lower->e_delay == e_spec_constraint::outside;
    }
    return result;
}

// EE-VU pp.53-54,127-128,175-176. Byte coordinates without a
// speculative physical wrap or indirect VI representation choice.
struct s_primary_vu_delay_coordinates
{
    std::uint32_t delay_byte,after_delay_byte;
    bool delay_in_range,after_delay_in_range;
    std::optional<std::int64_t> relative_target_byte;
    std::optional<bool> target_in_range;
};

constexpr std::optional<s_primary_vu_delay_coordinates> primary_vu_delay_coordinates(
    e_vu_unit unit,std::uint32_t pc,std::optional<unsigned> imm11 = {})
{
    const auto memory = primary_vu_memory(unit,true);
    if (!memory || pc >= memory->size_bytes || pc % 8u != 0u || (imm11 && *imm11 >= 2048u))
    {
        return {};
    }
    s_primary_vu_delay_coordinates result{pc + 8u,pc + 16u,pc + 8u < memory->size_bytes,
        pc + 16u < memory->size_bytes,{},{}};
    if (imm11)
    {
        result.relative_target_byte = static_cast<std::int64_t>(pc) + 8 + sign_extend(*imm11,11u) * 8;
        result.target_in_range = *result.relative_target_byte >= 0 &&
            *result.relative_target_byte < memory->size_bytes;
    }
    return result;
}
}
