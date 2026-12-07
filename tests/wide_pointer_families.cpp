#include <ee_reference/wide_pointer_families.hpp>

#include <array>

namespace a=ee_reference::analysis;
using e=a::e_wide_pointer_error;

namespace
{
a::s_pointer_entry row(std::uint32_t address,std::uint32_t target,
    std::size_t section=1u,std::size_t program=2u,std::uint64_t offset=0u)
{
    return {section,program,address,offset+address,target,3u,0u,
        0x03e00008u,{},0u,2u};
}
}

int main()
{
    for (std::uint32_t stride=36u;stride<=64u;stride+=4u)
    {
        const std::array entries{row(0x1000u,0x2000u),row(0x1000u+stride,0x2004u),
            row(0x1000u+2u*stride,0x2000u)};
        const auto result=a::observe_wide_pointer_families(entries);
        if (!result || result->size()!=1u || result->front().stride_bytes!=stride ||
            result->front().first_slot!=0x1000u || result->front().first_file_offset!=0x1000u ||
            result->front().rows!=3u || result->front().source_program!=2u)
        {
            return 1;
        }
    }
    const std::array outside{row(0x1000u,0x2000u),row(0x1044u,0x2004u),row(0x1088u,0x2000u)};
    const auto no_wide=a::observe_wide_pointer_families(outside);
    if (!no_wide || !no_wide->empty())
    {
        return 2;
    }
    std::array entries{row(0x1000u,0x2000u),row(0x1004u,0x200cu),
        row(0x1024u,0x2004u),row(0x1048u,0x2000u),row(0x106cu,0x2008u)};
    auto result=a::observe_wide_pointer_families(entries);
    if (!result || result->size()!=1u || result->front().rows!=4u ||
        result->front().stride_bytes!=36u)
    {
        return 3;
    }
    const auto original=entries;
    entries[2].source_program=7u;
    result=a::observe_wide_pointer_families(entries);
    if (!result || !result->empty())
    {
        return 4;
    }
    entries=original;
    entries[2].source_file_offset+=4u;
    result=a::observe_wide_pointer_families(entries);
    if (!result || !result->empty())
    {
        return 5;
    }
    entries=original;
    entries[2].run_address=entries[2].source_address;
    result=a::observe_wide_pointer_families(entries);
    if (!result || !result->empty())
    {
        return 6;
    }
    entries=original;
    for (auto& entry : entries)
    {
        entry.target=0x2000u;
    }
    result=a::observe_wide_pointer_families(entries);
    if (!result || !result->empty())
    {
        return 7;
    }
    entries=original;
    entries[2].source_address=entries[1].source_address;
    result=a::observe_wide_pointer_families(entries);
    if (result || result.error()!=e::source_order)
    {
        return 8;
    }
    entries=original;
    entries[2].target=0u;
    result=a::observe_wide_pointer_families(entries);
    if (result || result.error()!=e::invalid_entry)
    {
        return 9;
    }
    const std::array cross{row(0x1000u,0x2000u),row(0x1024u,0x2004u),
        row(0x1048u,0x2008u,2u)};
    result=a::observe_wide_pointer_families(cross);
    if (!result || !result->empty())
    {
        return 10;
    }
    const std::array wrapped{row(0u,0x2000u),row(0xffffffdcu,0x2004u),row(0xfffffffc,0x2008u)};
    result=a::observe_wide_pointer_families(wrapped);
    if (!result || !result->empty())
    {
        return 11;
    }
    const std::vector<a::s_pointer_entry> large(65537u);
    result=a::observe_wide_pointer_families(large);
    if (result || result.error()!=e::entry_limit)
    {
        return 12;
    }
    result=a::observe_wide_pointer_families({});
    return result && result->empty()?0:13;
}
