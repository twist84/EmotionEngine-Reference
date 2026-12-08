#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include "timers.h"

struct s_state
{
    std::uint16_t count, mode, comp, irq;
    int divider;
    bool operator==(const s_state&) const = default;
};

bool run(std::string_view name,int id,s_state before,s_state expected)
{
    Timer timer;
    auto irq=before.irq;
    timer.id=id;
    timer.intc_stat=&irq;
    timer.counter=before.count;
    timer.mode=before.mode;
    timer.comp=before.comp;
    timer.internal_counter=before.divider;
    timer.step();
    const s_state observed{timer.counter,timer.mode,timer.comp,irq,timer.internal_counter};
    const auto print=[](const s_state& s)
    {
        std::cout << '[' << s.count << ',' << s.mode << ',' << s.comp << ','
            << s.irq << ',' << s.divider << ']';
    };
    const bool ok=observed==expected;
    std::cout << "{\"case\":\"" << name << "\",\"id\":" << id << ",\"before\":";
    print(before);std::cout << ",\"expected\":";print(expected);
    std::cout << ",\"observed\":";print(observed);
    std::cout << ",\"passed\":" << (ok?"true":"false") << "}\n";
    return ok;
}

int main()
{
    bool passed=true;
    unsigned checks=0;
    const auto check=[&](std::string_view name,int id,s_state before,s_state expected)
    {
        passed=run(name,id,before,expected)&&passed;
        ++checks;
    };
    constexpr std::uint16_t en=0x80,cmp=0x100,ov=0x200,z=0x40,cflag=0x400,oflag=0x800;
    for (int id=0;id<4;++id)
    {
        const auto irq=static_cast<std::uint16_t>(1u<<(9+id));
        check("disabled",id,{5,cmp|cflag,5,1,9370},{5,cmp|cflag,5,1,9370});
        check("divider_before",id,{5,en,9,0,9369},{5,en,9,0,9370});
        check("divider_tick",id,{5,en,9,0,9370},{6,en,9,0,0});
        check("compare_disabled",id,{5,en,6,0,9370},{6,en,6,0,0});
        check("compare_tick",id,{5,en|cmp,6,0,9370},{6,en|cmp|cflag,6,irq,0});
        check("compare_no_tick",id,{5,en|cmp,5,0,0},{5,en|cmp|cflag,5,irq,1});
        check("zero_return_disabled_irq",id,{5,en|z,6,0,9370},{6,en|z,6,0,0});
        check("clear_compare",id,{5,en|cmp|z,6,0,9370},{0,en|cmp|z|cflag,6,irq,0});
        check("clear_looks_like_wrap",id,{5,en|cmp|ov|z,6,0,9370},
            {0,en|cmp|ov|z|cflag|oflag,6,irq,0});
        check("wrap",id,{65535,en|ov,17,0,9370},{0,en|ov|oflag,17,irq,0});
        check("wrap_disabled_irq",id,{65535,en,17,0,9370},{0,en,17,0,0});
        check("sticky",id,{5,en|cflag,17,1,0},
            {5,en|cflag,17,static_cast<std::uint16_t>(irq|1u),1});
        check("clock_selector_ignored",id,{5,en|3,9,0,9370},{6,en|3,9,0,0});
    }
    std::cout << "{\"case\":\"summary\",\"checks\":" << checks
        << ",\"passed\":" << (passed?"true":"false") << "}\n";
    return passed?0:1;
}
