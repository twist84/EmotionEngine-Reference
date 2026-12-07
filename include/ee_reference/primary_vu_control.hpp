#pragma once

#include <ee_reference/primary_constraints.hpp>

namespace ee_reference
{
// EE-VU v6.0 pp.200-204. Masks identify meaningful fields,
// not physical readback or arbitrary asynchronous access permission.
struct s_primary_vu_ccr
{
    unsigned index,printed_page;
    std::string_view name;
    std::optional<std::uint32_t> read_mask;
    std::uint32_t write_mask;
    std::optional<std::uint32_t> initial_value;
    bool constant_zero;
};

constexpr std::optional<s_primary_vu_ccr> primary_vu_ccr(unsigned index)
{
    using row = s_primary_vu_ccr;
    constexpr std::string_view vi_names[] = {"VI0","VI1","VI2","VI3","VI4","VI5","VI6","VI7",
        "VI8","VI9","VI10","VI11","VI12","VI13","VI14","VI15"};
    if (index < 16u)
    {
        return row{index,200u,vi_names[index],0xffffu,index == 0u ? 0u : 0xffffu,
            index == 0u ? std::optional<std::uint32_t>{0u} : std::nullopt,index == 0u};
    }
    const auto read = specified_vu_control_read_mask(index);
    switch (index)
    {
    case 16u: return row{index,201u,"STATUS",read,0xfc0u,0u,false};
    case 17u: return row{index,202u,"MAC",read,0u,0u,false};
    case 18u: return row{index,202u,"CLIP",read,0xffffffu,0u,false};
    case 20u: return row{index,202u,"R",read,0x7fffffu,{},false};
    case 21u: return row{index,202u,"I",read,0xffffffffu,{},false};
    case 22u: return row{index,202u,"Q",read,0xffffffffu,{},false};
    case 26u: return row{index,202u,"TPC",read,0u,{},false};
    case 27u: return row{index,202u,"CMSAR0",read,0xffffu,{},false};
    case 28u: return row{index,203u,"FBRST",read,0xf0fu,0u,false};
    case 29u: return row{index,203u,"VPU-STAT",read,0u,0u,false};
    case 31u: return row{index,204u,"CMSAR1",{},0xffffu,{},false};
    default: return {};
    }
}

struct s_primary_vpu_status
{
    bool vbs0,vds0,vts0,vfs0,div0,ibs0;
    bool vbs1,vds1,vts1,vfs1,vgw1,div1,efu1;
    std::uint32_t outside_fields;
};

constexpr s_primary_vpu_status primary_vpu_status(std::uint32_t word)
{
    return {(word & 1u) != 0u,(word & 2u) != 0u,(word & 4u) != 0u,(word & 8u) != 0u,
        (word & 0x20u) != 0u,(word & 0x80u) != 0u,(word & 0x100u) != 0u,
        (word & 0x200u) != 0u,(word & 0x400u) != 0u,(word & 0x800u) != 0u,
        (word & 0x1000u) != 0u,(word & 0x2000u) != 0u,(word & 0x4000u) != 0u,
        word & ~0x7fafu};
}

// EE-VU pp.20-22,201,204,250. Caller supplies an already observed
// event boundary. No inference from VPU-STAT bits alone or raw D/T
// requests; no pipeline, flag, IRQ, or memory side effects.
enum class e_primary_vu_state { ready,run,stop };
enum class e_primary_vu_event
{
    reset_completed,force_break_observed,d_stop_observed,t_stop_observed,
    micro_e_completed,macro_completed,ee_call,vif_call,cmsar1_write,macro_issue
};
enum class e_primary_vu_event_disposition
{
    transition,unchanged,ee_stall,vif_unavailable,ignored,indeterminate,not_documented
};

struct s_primary_vu_transition
{
    e_primary_vu_event_disposition disposition;
    std::optional<e_primary_vu_state> next;
};

constexpr s_primary_vu_transition primary_vu_transition(e_vu_unit unit,
    e_primary_vu_state prior,e_primary_vu_event event)
{
    using s = e_primary_vu_state;
    using e = e_primary_vu_event;
    using d = e_primary_vu_event_disposition;
    if ((unit != e_vu_unit::vu0 && unit != e_vu_unit::vu1) ||
        (prior != s::ready && prior != s::run && prior != s::stop))
    {
        return {d::not_documented,{}};
    }
    switch (event)
    {
    case e::reset_completed:
        return {prior == s::ready ? d::unchanged : d::transition,s::ready};
    case e::force_break_observed:
        return {prior == s::stop ? d::unchanged : d::transition,s::stop};
    case e::d_stop_observed:
    case e::t_stop_observed:
        return prior == s::run ? s_primary_vu_transition{d::transition,s::stop} :
            s_primary_vu_transition{d::not_documented,{}};
    case e::micro_e_completed:
    case e::macro_completed:
        return prior == s::run && (event != e::macro_completed || unit == e_vu_unit::vu0) ?
            s_primary_vu_transition{d::transition,s::ready} : s_primary_vu_transition{d::not_documented,{}};
    case e::ee_call:
    case e::macro_issue:
        if (unit != e_vu_unit::vu0)
        {
            return {d::not_documented,{}};
        }
        if (prior == s::run)
        {
            return {d::ee_stall,prior};
        }
        if (prior == s::stop && event == e::macro_issue)
        {
            return {d::indeterminate,{}};
        }
        return {d::transition,s::run};
    case e::vif_call:
        return prior == s::ready ? s_primary_vu_transition{d::transition,s::run} :
            s_primary_vu_transition{d::vif_unavailable,prior};
    case e::cmsar1_write:
        if (unit != e_vu_unit::vu1)
        {
            return {d::not_documented,{}};
        }
        return prior == s::run ? s_primary_vu_transition{d::ignored,prior} :
            s_primary_vu_transition{d::transition,s::run};
    }
    return {d::not_documented,{}};
}
}
