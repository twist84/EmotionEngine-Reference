#include <ee_reference/sony_load_placement.hpp>

#include <array>

namespace elf=ee_reference::elf;
using e=elf::e_sony_placement_error;
using t_bytes=std::array<std::uint8_t,256>;

void put(t_bytes& bytes,std::size_t offset,std::uint32_t word,unsigned width=4u)
{
    for (unsigned i=0u;i<width;++i)
    {
        bytes[offset+i]=static_cast<std::uint8_t>(word>>(8u*i));
    }
}

t_bytes fixture(std::uint16_t type=0xff91u)
{
    t_bytes b{};
    b[0]=0x7f;b[1]='E';b[2]='L';b[3]='F';b[4]=1;b[5]=1;b[6]=1;
    put(b,16u,type,2u);put(b,18u,8u,2u);put(b,20u,1u);
    put(b,24u,4u);put(b,28u,52u);
    put(b,40u,52u,2u);put(b,42u,32u,2u);put(b,44u,2u,2u);
    // Original table order deliberately differs from address order.
    put(b,52u,1u);put(b,56u,192u);put(b,60u,32u);put(b,64u,0xdeadbeefu);
    put(b,68u,16u);put(b,72u,16u);put(b,76u,6u);put(b,80u,16u);
    put(b,84u,1u);put(b,88u,128u);put(b,92u,0u);put(b,96u,0x12345678u);
    put(b,100u,16u);put(b,104u,32u);put(b,108u,5u);put(b,112u,16u);
    return b;
}

int main()
{
    for (const auto type:std::array<std::uint16_t,4>{0xff80u,0xff81u,0xff90u,0xff91u})
    {
        const auto bytes=fixture(type);
        const auto file=elf::c_file::open(bytes);
        if (!file)
        {
            return 1;
        }
        const auto result=elf::observe_sony_load_placement(*file,0x10000u);
        if (!result || result->segments.size()!=2u || result->entry!=0x10004u ||
            result->entry_program!=1u || result->entry_file_offset!=132u ||
            result->segments[0].address!=0x10020u ||
            result->segments[0].original.paddr!=0xdeadbeefu ||
            result->segments[1].file_backed_end!=0x10010u ||
            result->segments[1].memory_end!=0x10020u)
        {
            return 2;
        }
    }
    auto bytes=fixture();
    const auto rejects=[&](std::uint32_t base,e error,std::size_t max=4096u)
    {
        const auto file=elf::c_file::open(bytes);
        if (!file)
        {
            return false;
        }
        const auto result=elf::observe_sony_load_placement(*file,base,max);
        return !result && result.error()==error;
    };
    if (!rejects(4u,e::alignment) || !rejects(0xfffffff0u,e::address_overflow) ||
        !rejects(0u,e::work_limit,1u))
    {
        return 3;
    }
    put(bytes,60u,16u); // overlap only the other segment's BSS
    if (!rejects(0u,e::overlapping_memory))
    {
        return 4;
    }
    bytes=fixture();
    put(bytes,24u,16u);
    if (!rejects(0u,e::invalid_entry))
    {
        return 5;
    }
    put(bytes,24u,32u);
    if (!rejects(0u,e::invalid_entry))
    {
        return 6;
    }
    put(bytes,24u,3u);
    if (!rejects(0u,e::invalid_entry))
    {
        return 7;
    }
    bytes=fixture(2u);
    if (!rejects(0u,e::unsupported_file))
    {
        return 8;
    }
    bytes=fixture();
    put(bytes,52u,0u);put(bytes,84u,0u);
    if (!rejects(0u,e::no_load_segments))
    {
        return 9;
    }
    bytes=fixture();
    const auto file=elf::c_file::open(bytes);
    if (!file)
    {
        return 10;
    }
    const auto edge=elf::observe_sony_load_placement(*file,0xffffffd0u);
    if (!edge || edge->segments[0].memory_end!=0x100000000ULL ||
        edge->entry!=0xffffffd4u)
    {
        return 11;
    }
    // Malformed file-backed extents fail the underlying parser before
    // placement, rather than obtaining an inferred load image.
    put(bytes,100u,33u);
    if (elf::c_file::open(bytes))
    {
        return 12;
    }
    bytes=fixture();
    put(bytes,56u,256u);
    if (elf::c_file::open(bytes))
    {
        return 13;
    }
    return 0;
}
