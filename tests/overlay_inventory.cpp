#include <ee_reference/overlay_inventory.hpp>

#include <array>
#include <vector>

namespace a = ee_reference::analysis;
using e = a::e_overlay_inventory_error;
using t_bytes = std::vector<std::uint8_t>;

t_bytes fixture(std::uint32_t load,std::uint32_t bss,std::uint32_t repeat)
{
    t_bytes b(76u);
    b[0]='M'; b[1]='W'; b[2]='o'; b[3]='3';
    const std::array fields{2u,load,8u,4u,64u,bss,repeat};
    for (std::size_t i=0u;i<fields.size();++i)
    {
        for (unsigned j=0u;j<4u;++j)
        {
            b[4u+i*4u+j]=static_cast<std::uint8_t>(fields[i]>>(8u*j));
        }
    }
    b[32]=0xffu;
    return b;
}

int main()
{
    const auto x=fixture(0x1000,0x1080,0x1080);
    auto y=x;
    y[64]=1u; // metadata identical, bytes different
    const auto z=fixture(0x1040,0x10c0,0x10c4);
    const auto w=fixture(0xffffffc0u,0xfffffff0u,0xfffffff0u);
    std::array inputs{a::s_overlay_input{0xffffffffffffffffULL,x},
        a::s_overlay_input{2u,y},a::s_overlay_input{3u,z},a::s_overlay_input{4u,w}};
    const auto report=a::observe_overlay_inventory(inputs);
    if (!report || report->instances.size()!=4u || report->relations.size()!=6u ||
        report->instances[0].key==report->instances[1].key)
    {
        return 1;
    }
    const auto& same=report->relations[0];
    if (!same.same_number || !same.same_raw_name || !same.same_load ||
        same.comparable_mask!=0xffffu || same.overlap_mask!=0x8421u)
    {
        return 2;
    }
    const auto& shift=report->relations[1];
    // First text/data overlap second header, first BSS overlaps second
    // text/data, and second BSS is unknown because its copies disagree.
    if (shift.same_load || shift.comparable_mask!=0x7777u ||
        shift.overlap_mask!=0x6110u)
    {
        return 3;
    }
    const auto& high=report->relations[2];
    if (high.comparable_mask!=0x1111u || high.overlap_mask!=0u)
    {
        return 4;
    }
    a::s_overlay_inventory_limits limits{};
    limits.pairs=5u;
    auto r=a::observe_overlay_inventory(inputs,limits);
    if (r || r.error()!=e::work_limit)
    {
        return 5;
    }
    limits={}; limits.input_bytes=75u;
    r=a::observe_overlay_inventory(inputs,limits);
    if (r || r.error()!=e::work_limit)
    {
        return 6;
    }
    inputs[1].key=inputs[0].key;
    r=a::observe_overlay_inventory(inputs);
    if (r || r.error()!=e::duplicate_key)
    {
        return 7;
    }
    inputs[1]={2u,std::span<const std::uint8_t>(y).first(63)};
    r=a::observe_overlay_inventory(inputs);
    if (r || r.error()!=e::invalid_image)
    {
        return 8;
    }
    return 0;
}
