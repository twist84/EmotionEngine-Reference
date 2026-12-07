#pragma once

#include <ee_reference/vu_local_execution.hpp>

namespace ee_reference
{
// Caller supplies an already evaluated raw qword address, if known.
// No assumption that two different VI base registers name disjoint storage.
struct s_vu_local_access
{
    std::optional<int> qword;
    unsigned mask;
    bool write;
};

enum class e_vu_local_overlap
{
    invalid,
    unresolved,
    disjoint,
    read_only_overlap,
    read_after_write,
    write_after_read,
    write_after_write
};

struct s_vu_local_overlap
{
    e_vu_local_overlap kind;
    std::optional<s_vu_memory_address> earlier;
    std::optional<s_vu_memory_address> later;
    std::optional<unsigned> overlapping_lanes;
};

// A storage-coordinate observation, not an instruction reordering verdict.
// Aperture, reserved and unresolved mappings stay unresolved. Physical
// publication/forwarding and address-register changes remain separate.
constexpr s_vu_local_overlap observe_vu_local_overlap(e_vu_unit unit,
    s_vu_local_access earlier, s_vu_local_access later,
    e_vu_address_policy policy = e_vu_address_policy::canonical)
{
    using k = e_vu_local_overlap;
    using region = e_vu_address_region;
    if ((unit != e_vu_unit::vu0 && unit != e_vu_unit::vu1) ||
        (policy != e_vu_address_policy::canonical && policy != e_vu_address_policy::observed_wrap) ||
        earlier.mask > 15u || later.mask > 15u)
    {
        return {k::invalid,{},{},{}};
    }
    s_vu_local_overlap result{k::unresolved,{},{},{}};
    if (earlier.qword)
    {
        result.earlier = project_vu_memory_address(unit,*earlier.qword,policy);
    }
    if (later.qword)
    {
        result.later = project_vu_memory_address(unit,*later.qword,policy);
    }
    if (!result.earlier || !result.later || result.earlier->region != region::local ||
        result.later->region != region::local)
    {
        return result;
    }
    const auto lanes = result.earlier->index == result.later->index ?
        earlier.mask & later.mask : 0u;
    result.overlapping_lanes = lanes;
    result.kind = lanes == 0u ? k::disjoint :
        earlier.write ? (later.write ? k::write_after_write : k::read_after_write) :
        (later.write ? k::write_after_read : k::read_only_overlap);
    return result;
}
}
