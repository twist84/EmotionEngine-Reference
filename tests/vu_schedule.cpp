#include <ee_reference/vu_schedule.hpp>

#include <array>

namespace a = ee_reference::analysis;
using e = a::e_vu_schedule_error;
using s = a::e_vu_schedule_slot;
using op = a::s_vu_schedule_operation;

int main()
{
    // Independent expected outcomes; resource 4 and 5 represent distinct lanes.
    std::array<op,2> pair{op{0,0,s::upper,1,1,false,{},{{4,4}}},
        op{0,0,s::lower,2,1,false,{5},{}}};
    if (!a::check_vu_schedule(pair).valid())
    {
        return 1;
    }
    pair[1].reads={4};
    for (std::uint32_t cycle=0u; cycle<8u; ++cycle)
    {
        pair[1].row=cycle;
        pair[1].cycle=cycle;
        const auto expected=cycle<4u?e::read_before_available:e::none;
        if (a::check_vu_schedule(pair).error!=expected)
        {
            return 2;
        }
    }
    // A one-cycle forwarded integer value versus a four-cycle load.
    pair[1].row=1;pair[1].cycle=1;
    pair[0].writes[0].availability=1;
    if (!a::check_vu_schedule(pair).valid())
    {
        return 3;
    }
    pair[0].writes[0].availability=4;
    if (a::check_vu_schedule(pair).error!=e::read_before_available)
    {
        return 4;
    }
    // Caller-specified Q/P availability and throughput are separate.
    pair[0].writes[0].availability=7;
    pair[1].row=1;pair[1].cycle=7;
    pair[1].reads.clear();pair[1].units=1;
    pair[0].throughput=8;
    if (a::check_vu_schedule(pair).error!=e::unit_collision)
    {
        return 5;
    }
    pair[0].throughput=1;pair[1].reads={4};
    if (!a::check_vu_schedule(pair).valid())
    {
        return 6;
    }
    // Same-pair prior-value read, but reversed source WAR is not allowed.
    pair={op{0,0,s::upper,1,1,false,{4},{}},
        op{0,0,s::lower,2,1,false,{},{{4,4}}}};
    if (!a::check_vu_schedule(pair).valid())
    {
        return 7;
    }
    pair[0].row=1;pair[0].cycle=1;
    if (a::check_vu_schedule(pair).error!=e::antidependency)
    {
        return 8;
    }
    pair[0].reads.clear();pair[0].writes={{4,1}};
    if (a::check_vu_schedule(pair).error!=e::write_order)
    {
        return 9;
    }
    pair[0].writes.clear();pair[0].fence=true;
    if (a::check_vu_schedule(pair).error!=e::fence_order)
    {
        return 10;
    }
    pair[0].fence=false;pair[0].cycle=0;
    if (a::check_vu_schedule(pair).error!=e::row_cycle_order)
    {
        return 11;
    }
    pair[0].row=0;pair[0].slot=s::lower;
    if (a::check_vu_schedule(pair).error!=e::slot_collision ||
        a::check_vu_schedule(pair,1u).error!=e::work_limit)
    {
        return 12;
    }
    pair[0].slot=s::upper;pair[1].writes={{4,0}};
    if (a::check_vu_schedule(pair).error!=e::invalid_operation)
    {
        return 13;
    }
    // A killed definition is not the reader's producer.
    std::array<op,3> overwritten{op{0,0,s::upper,1,1,false,{},{{4,4}}},
        op{1,3,s::upper,1,1,false,{},{{4,2}}},
        op{2,5,s::lower,2,1,false,{4},{}}};
    if (!a::check_vu_schedule(overwritten).valid())
    {
        return 14;
    }
    overwritten[1].writes[0].availability=1;
    if (a::check_vu_schedule(overwritten).error!=e::write_order)
    {
        return 15;
    }
    overwritten[1].writes[0].availability=2;
    overwritten[2].row=9;
    if (a::check_vu_schedule(overwritten).error!=e::row_cycle_order)
    {
        return 16;
    }
    return 0;
}
