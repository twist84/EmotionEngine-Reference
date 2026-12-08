#include <ee_reference/execution_feedback.hpp>

#include <array>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;
using e = a::e_feedback_status;
using t_bytes = std::array<std::uint8_t,256>;

void put(t_bytes& bytes,std::size_t at,std::uint32_t value,unsigned width = 4u)
{
    for (unsigned i=0u;i<width;++i)
    {
        bytes[at+i]=static_cast<std::uint8_t>(value>>(8u*i));
    }
}

t_bytes fixture(std::uint32_t tail,bool overlap = false)
{
    t_bytes b{};
    b[0]=0x7fu;b[1]='E';b[2]='L';b[3]='F';
    b[4]=1u;b[5]=1u;b[6]=1u;
    put(b,16,2,2);put(b,18,8,2);put(b,20,1);
    put(b,24,0x1000);put(b,28,52);
    put(b,40,52,2);put(b,42,32,2);put(b,44,overlap?2u:1u,2);
    put(b,52,1);put(b,56,128);put(b,60,0x1000);
    put(b,68,16);put(b,72,32);put(b,76,5);put(b,80,4);
    if (overlap)
    {
        put(b,84,1);put(b,92,0x1008);put(b,104,4);put(b,108,6);
    }
    put(b,128,0x24020001);put(b,132,0x03e00008);
    put(b,136,tail);put(b,140,0);
    return b;
}

int main()
{
    const auto first=fixture(0u),second=fixture(0x24420001u),ambiguous=fixture(0u,true);
    const auto a_file=elf::c_file::open(first),b_file=elf::c_file::open(second),
        overlap_file=elf::c_file::open(ambiguous);
    if (!a_file || !b_file || !overlap_file)
    {
        return 1;
    }
    const std::array bindings{a::s_feedback_binding{1,3,&*a_file},
        a::s_feedback_binding{1,4,&*b_file},a::s_feedback_binding{2,3,&*b_file},
        a::s_feedback_binding{3,3,&*overlap_file}};
    a::s_execution_feedback event{1,3,0x1004,0x1000,std::span(first).subspan(128,16)};
    const auto check=[&](e expected)
    {
        return a::match_execution_feedback(bindings,event).status==expected;
    };
    const auto matched=a::match_execution_feedback(bindings,event);
    if (matched.status!=e::matched_window || matched.file_offset!=132u)
    {
        return 2;
    }
    event.generation=4;
    if (!check(e::byte_mismatch))
    {
        return 3;
    }
    event.captured_code=std::span(second).subspan(128,16);
    if (!check(e::matched_window))
    {
        return 4;
    }
    event.generation=2;
    if (!check(e::stale_generation))
    {
        return 5;
    }
    event.image_key=99;
    if (!check(e::missing_identity))
    {
        return 6;
    }
    event.image_key=2;event.generation=3;
    if (!check(e::matched_window))
    {
        return 7;
    }
    event.image_key=3;
    const auto overlap=a::match_execution_feedback(bindings,event);
    if (overlap.status!=e::mapping_failed || overlap.mapping_error!=a::e_mapping_error::ambiguous)
    {
        return 8;
    }
    event.image_key=1;event.generation=4;
    event.pc=0x1010;event.captured_base=0x1010;
    event.captured_code=std::span(second).subspan(144,4);
    if (!check(e::mapping_failed))
    {
        return 9;
    }
    event.pc=0x1001;
    if (!check(e::invalid_window))
    {
        return 10;
    }
    event.pc=0x1000;event.captured_base=0x1000;
    event.captured_code=std::span(second).subspan(128,16);
    const std::array duplicate{bindings[1],bindings[1]};
    if (a::match_execution_feedback(duplicate,event).status!=e::ambiguous_binding)
    {
        return 11;
    }
    event.captured_code={};
    if (!check(e::invalid_window))
    {
        return 12;
    }
    return 0;
}
