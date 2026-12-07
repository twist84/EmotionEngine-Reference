#include <ee_reference/symbol_ranges.hpp>

#include <array>
#include <vector>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;
using e = a::e_symbol_range_error;
using s = a::e_symbol_range_status;
using r = a::e_symbol_range_relation;
using t_bytes = std::vector<std::uint8_t>;

void put(t_bytes& bytes,std::size_t offset,std::uint32_t value,unsigned width = 4u)
{
    for (unsigned i = 0u; i < width; ++i)
    {
        bytes[offset+i] = static_cast<std::uint8_t>(value >> (i*8u));
    }
}

t_bytes fixture(bool linked,bool ambiguous = false)
{
    t_bytes bytes(768u);
    bytes[0]=0x7fu; bytes[1]='E'; bytes[2]='L'; bytes[3]='F';
    bytes[4]=1u; bytes[5]=1u; bytes[6]=1u;
    put(bytes,16,linked?2u:1u,2); put(bytes,18,8,2); put(bytes,20,1);
    put(bytes,32,116); put(bytes,40,52,2); put(bytes,46,40,2); put(bytes,48,5,2);
    if (linked)
    {
        put(bytes,28,52); put(bytes,42,32,2); put(bytes,44,ambiguous?2u:1u,2);
        put(bytes,52,1); put(bytes,56,320); put(bytes,60,0x1000);
        put(bytes,68,64); put(bytes,72,64); put(bytes,76,5); put(bytes,80,4);
        if (ambiguous)
        {
            // Nonexecutable memory overlap must still invalidate mappings.
            put(bytes,84,1); put(bytes,92,0x1000); put(bytes,104,64); put(bytes,108,6);
        }
    }
    // Section 1 executable, 2 data, 3 string table, 4 symbols.
    put(bytes,156+4,1); put(bytes,156+8,6); put(bytes,156+12,linked?0x1000u:0u);
    put(bytes,156+16,320); put(bytes,156+20,64); put(bytes,156+32,4);
    put(bytes,196+4,1); put(bytes,196+8,2); put(bytes,196+16,384); put(bytes,196+20,16);
    put(bytes,236+4,3); put(bytes,236+16,400); put(bytes,236+20,4);
    bytes[401]='x'; bytes[402]=0xffu;
    put(bytes,276+4,2); put(bytes,276+16,416); put(bytes,276+20,12*16);
    put(bytes,276+24,3); put(bytes,276+36,16);
    const auto symbol=[&](unsigned index,unsigned off,unsigned size,unsigned section,unsigned type=2u)
    {
        const auto p=416u+index*16u;
        put(bytes,p,1); put(bytes,p+4,linked && section==1u?0x1000u+off:off);
        put(bytes,p+8,size); bytes[p+12]=static_cast<std::uint8_t>(0x10u|type);
        put(bytes,p+14,section,2);
    };
    symbol(1,0,16,1); symbol(2,0,16,1); symbol(3,0,0,1);
    symbol(4,4,4,1); symbol(5,12,12,1); symbol(6,8,0,1);
    symbol(7,0,4,0); symbol(8,0,4,0xfff1u); symbol(9,0,4,2);
    symbol(10,60,8,1); symbol(11,32,4,1,1);
    return bytes;
}

int main()
{
    for (const bool linked : {false,true})
    {
        const auto bytes=fixture(linked);
        const auto file=elf::c_file::open(bytes);
        if (!file)
        {
            return 1;
        }
        const auto result=a::observe_symbol_ranges(*file);
        if (!result || result->section_relative==linked || result->symbols_examined!=12u ||
            result->records.size()!=10u || result->relations.size()!=9u)
        {
            return 2;
        }
        const std::array expected{s::declared_range,s::declared_range,s::entry_only,
            s::declared_range,s::declared_range,s::entry_only,s::undefined,
            s::special_section,s::non_executable_section,s::invalid_range};
        for (std::size_t i=0u;i<expected.size();++i)
        {
            const auto& record=result->records[i];
            if (record.status!=expected[i] || record.index!=i+1u || record.name.size()!=2u ||
                record.file_offset.has_value()!=(i<6u) ||
                record.program.has_value()!=(linked && i<6u))
            {
                return 3;
            }
        }
        std::array<unsigned,5> counts{};
        for (const auto& relation:result->relations)
        {
            ++counts[static_cast<unsigned>(relation.kind)];
        }
        if (counts!=std::array<unsigned,5>{1,2,2,2,2})
        {
            return 4;
        }
        a::s_symbol_range_limits limits{};
        limits.relations=1u;
        const auto capped=a::observe_symbol_ranges(*file,limits);
        if (capped || capped.error()!=e::work_limit)
        {
            return 5;
        }
        limits={}; limits.symbols=11u;
        const auto capped_symbols=a::observe_symbol_ranges(*file,limits);
        if (capped_symbols || capped_symbols.error()!=e::work_limit)
        {
            return 6;
        }
        limits={}; limits.name_bytes=1u;
        const auto capped_names=a::observe_symbol_ranges(*file,limits);
        if (capped_names || capped_names.error()!=e::work_limit)
        {
            return 7;
        }
    }
    const auto overlap=fixture(true,true);
    const auto file=elf::c_file::open(overlap);
    if (!file)
    {
        return 8;
    }
    const auto result=a::observe_symbol_ranges(*file);
    if (!result || !result->relations.empty())
    {
        return 9;
    }
    for (unsigned i=0u;i<6u;++i)
    {
        if (result->records[i].status!=s::mapping_conflict || result->records[i].file_offset)
        {
            return 10;
        }
    }
    return 0;
}
