#pragma once

#include <ee_reference/gif_execution.hpp>
#include <ee_reference/primary_gif_constraints.hpp>

namespace ee_reference::devices
{
// Apply only the primary tag PRE emission rule to the existing
// caller-ordered batch candidate. Preserve its boundary, mask,
// descriptor, context, acceptance and error semantics. In particular
// this is not a primary-complete GIF/GS arbitration model.
inline std::expected<s_gif_batch,e_gif_batch_error> plan_gif_batch_primary_pre(
    s_gif_context context,std::span<const s_gif_segment> segments,
    e_gif_boundary boundary=e_gif_boundary::tag,std::size_t max_qwords=65536u)
{
    auto result=plan_gif_batch(context,segments,boundary,max_qwords);
    if (result)
    {
        auto& events=result->events;
        bool emit_prim=false;
        std::size_t out=0u;
        for (const auto& event : events)
        {
            if (event.kind==e_gif_event::tag)
            {
                emit_prim=specified_gif_tag({event.low,event.high}).emit_prim;
            }
            if (event.kind!=e_gif_event::primitive || emit_prim)
            {
                events[out++]=event;
            }
        }
        events.resize(out);
    }
    return result;
}
}
