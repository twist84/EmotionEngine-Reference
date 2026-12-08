#include <ee_reference/vu_modulo.hpp>

#include <array>

namespace a = ee_reference::analysis;
using e = a::e_vu_modulo_error;
using slot = a::e_vu_schedule_slot;
using op = a::s_vu_modulo_operation;
using edge = a::s_vu_modulo_edge;

int main()
{
    std::array ops{op{0,slot::upper,1,2},op{3,slot::lower,2,1}};
    std::array edges{edge{0,1,0,3},edge{1,0,1,1}};
    if (!a::check_vu_modulo_schedule(4,ops,edges).valid())
    {
        return 1;
    }
    edges[1].delay=2;
    if (a::check_vu_modulo_schedule(4,ops,edges).error!=e::dependence)
    {
        return 2;
    }
    edges[1].delay=1;edges[0].consumer=2;
    if (a::check_vu_modulo_schedule(4,ops,edges).error!=e::invalid_edge)
    {
        return 3;
    }
    if (a::check_vu_modulo_schedule(0,ops,{}).error!=e::invalid_period ||
        a::check_vu_modulo_schedule(4097,ops,{}).error!=e::work_limit)
    {
        return 4;
    }
    ops[1]={4,slot::upper,2,1};
    if (a::check_vu_modulo_schedule(4,ops,{}).error!=e::slot_collision)
    {
        return 5;
    }
    ops[1]={3,slot::lower,1,2};
    if (a::check_vu_modulo_schedule(4,ops,{}).error!=e::unit_collision)
    {
        return 6;
    }
    ops[1].duration=5;
    if (a::check_vu_modulo_schedule(4,ops,{}).error!=e::self_overlap)
    {
        return 7;
    }
    ops[1].duration=0;
    if (a::check_vu_modulo_schedule(4,ops,{}).error!=e::invalid_operation)
    {
        return 8;
    }
    // Independently expand consecutive iterations on an absolute timeline.
    // Examine the central period after both previous iterations can overlap.
    for (std::uint32_t period=1;period<=8;++period)
    {
        for (std::uint32_t p=0;p<period;++p)
        {
            for (std::uint32_t q=0;q<period;++q)
            {
                for (std::uint32_t x=1;x<=period;++x)
                {
                    for (std::uint32_t y=1;y<=period;++y)
                    {
                        ops={op{p,slot::upper,1,x},op{q,slot::lower,1,y}};
                        bool collision=false;
                        for (std::uint32_t t=period;t<2u*period;++t)
                        {
                            unsigned owners=0;
                            for (std::uint32_t k=0;k<3;++k)
                            {
                                const auto start_a=k*period+p;
                                const auto start_b=k*period+q;
                                owners+=start_a<=t && t<start_a+x ? 1u : 0u;
                                owners+=start_b<=t && t<start_b+y ? 1u : 0u;
                            }
                            collision=collision || owners>1u;
                        }
                        const auto expected=collision?e::unit_collision:e::none;
                        if (a::check_vu_modulo_schedule(period,ops,{}).error!=expected)
                        {
                            return 9;
                        }
                    }
                }
            }
        }
    }
    for (std::uint32_t trips=0;trips<=8;++trips)
    {
        const auto w=a::vu_modulo_issue_window(4,11,trips);
        if (w.has_value()!=(trips!=0u) ||
            (w && (w->first!=11u || w->last!=11u+4u*(trips-1u))))
        {
            return 10;
        }
    }
    constexpr auto max=std::numeric_limits<std::uint32_t>::max();
    const auto big=a::vu_modulo_issue_window(max,max,max);
    if (!big || big->last!=std::uint64_t{max}*max ||
        a::vu_modulo_issue_window(0,1,1))
    {
        return 11;
    }
    return 0;
}
