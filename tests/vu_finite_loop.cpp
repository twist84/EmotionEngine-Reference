#include <ee_reference/vu_finite_loop.hpp>

namespace a = ee_reference::analysis;
using e = a::e_vu_finite_error;
using slot = a::e_vu_schedule_slot;
using op = a::s_vu_modulo_operation;
using event = a::s_vu_finite_event;
using edge = a::s_vu_finite_edge;

std::vector<event> unfold(std::span<const op> ops,std::uint32_t period,std::uint32_t trips)
{
    std::vector<event> events;
    for (std::size_t i=0u;i<ops.size();++i)
    {
        for (std::uint32_t j=0u;j<trips;++j)
        {
            events.push_back({i,j,std::uint64_t{period}*j+ops[i].offset});
        }
    }
    return events;
}

int main()
{
    const std::array ops{op{0,slot::lower,1,1},op{4,slot::upper,2,1},
        op{8,slot::lower,1,1}};
    std::array edges{edge{{0,1,0,4},{}},edge{{1,2,0,4},{}},edge{{1,1,1,4},0u}};
    for (std::uint32_t trips=0u;trips<=12u;++trips)
    {
        auto events=unfold(ops,5,trips);
        if (!a::check_vu_finite_loop(5,trips,ops,edges,events).valid())
        {
            return 1;
        }
        std::sort(events.begin(),events.end(),[](const event& x,const event& y)
        {
            return x.cycle<y.cycle;
        });
        // Original recurrence: load input, add previous sum, store result.
        // Values are logical iteration values, not a physical register allocation.
        std::vector<int> input(trips),sums(trips),output(trips);
        for (std::uint32_t i=0u;i<trips;++i)
        {
            input[i]=static_cast<int>(i)*2-5;
        }
        for (const auto& item:events)
        {
            const auto i=item.iteration;
            if (item.operation==1u)
            {
                sums[i]=input[i]+(i==0u?7:sums[i-1u]);
            }
            else if (item.operation==2u)
            {
                output[i]=sums[i];
            }
        }
        int expected=7;
        for (std::uint32_t i=0u;i<trips;++i)
        {
            expected+=input[i];
            if (output[i]!=expected)
            {
                return 2;
            }
        }
    }
    auto events=unfold(ops,5,2);
    events.pop_back();
    if (a::check_vu_finite_loop(5,2,ops,edges,events).error!=e::missing_event)
    {
        return 3;
    }
    events=unfold(ops,5,2);events.push_back(events.front());
    if (a::check_vu_finite_loop(5,2,ops,edges,events).error!=e::duplicate_event)
    {
        return 4;
    }
    events.pop_back();++events[0].cycle;
    if (a::check_vu_finite_loop(5,2,ops,edges,events).error!=e::wrong_cycle)
    {
        return 5;
    }
    --events[0].cycle;edges[2].live_in_ready.reset();
    if (a::check_vu_finite_loop(5,2,ops,edges,events).error!=e::missing_live_in)
    {
        return 6;
    }
    edges[2].live_in_ready=5u;
    if (a::check_vu_finite_loop(5,2,ops,edges,events).error!=e::dependence)
    {
        return 7;
    }
    const std::array long_unit{op{0,slot::lower,1,6}};
    const auto one=unfold(long_unit,5,1),two=unfold(long_unit,5,2);
    if (!a::check_vu_finite_loop(5,1,long_unit,{},one).valid() ||
        a::check_vu_finite_loop(5,2,long_unit,{},two).error!=e::unit_collision ||
        a::check_vu_modulo_schedule(5,long_unit,{}).error!=a::e_vu_modulo_error::self_overlap)
    {
        return 8;
    }
    if (a::check_vu_finite_loop(0,0,ops,{},{}).error!=e::invalid_period ||
        a::check_vu_finite_loop(5,65537u,ops,{},{}).error!=e::work_limit ||
        a::check_vu_finite_loop(5,0,ops,{},one).error!=e::invalid_event)
    {
        return 9;
    }
    return 0;
}
