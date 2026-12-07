#include <ee_reference/dvp_shadow_fill.hpp>

#include <array>

namespace elf=ee_reference::elf;
using e=elf::e_dvp_shadow_error;

namespace
{
using image_type=std::array<std::uint8_t,384>;
void put(image_type& image,std::size_t offset,std::uint32_t value,unsigned count=4u)
{
    for (unsigned i=0u;i<count;++i)
    {
        image[offset+i]=static_cast<std::uint8_t>(value>>(i*8u));
    }
}

image_type fixture()
{
    image_type image{};
    image[0]=0x7fu; image[1]='E'; image[2]='L'; image[3]='F';
    image[4]=1u; image[5]=1u; image[6]=1u;
    put(image,16,2,2);
    put(image,18,8,2);
    put(image,20,1);
    put(image,28,52);
    put(image,32,116);
    put(image,40,52,2);
    put(image,42,32,2);
    put(image,44,1,2);
    put(image,46,40,2);
    put(image,48,3,2);
    put(image,50,1,2);
    put(image,52,1);
    put(image,56,320);
    put(image,60,0x1000);
    put(image,64,0x3000);
    put(image,68,32);
    put(image,72,32);
    put(image,80,4);
    put(image,160,3);
    put(image,172,288);
    put(image,176,8);
    image[289]='s'; image[290]='h'; image[291]='a'; image[292]='d';
    image[293]='o'; image[294]='w';
    put(image,196,1);
    put(image,200,elf::sht_dvp_overlay);
    put(image,204,4);
    put(image,212,352);
    put(image,216,8);
    image[328]=0x12u;
    return image;
}
}

int main()
{
    auto image=fixture();
    for (unsigned fill=0u;fill<256u;++fill)
    {
        for (std::size_t i=352u;i<360u;++i)
        {
            image[i]=static_cast<std::uint8_t>(fill);
        }
        const auto file=elf::c_file::open(image);
        if (!file)
        {
            return 1;
        }
        const auto result=elf::observe_dvp_shadow_fill(*file,2u,8u);
        if (!result || result->section_index!=2u || result->file_offset!=352u ||
            result->section_address!=0u || result->flags!=4u || result->size!=8u ||
            result->uniform_byte!=fill || result->first_nonuniform_offset ||
            result->nonzero_bytes!=(fill==0u?0u:8u))
        {
            return 2;
        }
        const auto payload=elf::map_dvp_payload(*file,{0u,0x1008u,0u},"shadow");
        if (!payload || payload->file_offset!=328u || payload->bytes[0]!=0x12u ||
            payload->bytes.size()!=8u)
        {
            return 3;
        }
    }
    image=fixture();
    image[355]=0x6eu;
    image[359]=0xffu;
    auto file=elf::c_file::open(image);
    if (!file)
    {
        return 4;
    }
    auto result=elf::observe_dvp_shadow_fill(*file,2u);
    if (!result || result->uniform_byte || result->first_nonuniform_offset!=3u ||
        result->nonzero_bytes!=2u)
    {
        return 5;
    }
    result=elf::observe_dvp_shadow_fill(*file,2u,7u);
    if (result || result.error()!=e::work_limit)
    {
        return 6;
    }
    for (const auto index : {0u,1u,3u})
    {
        result=elf::observe_dvp_shadow_fill(*file,index);
        if (result || result.error()!=e::invalid_section)
        {
            return 7;
        }
    }
    put(image,216,0u);
    file=elf::c_file::open(image);
    if (!file)
    {
        return 8;
    }
    result=elf::observe_dvp_shadow_fill(*file,2u,0u);
    if (!result || result->size!=0u || result->uniform_byte ||
        result->first_nonuniform_offset || result->nonzero_bytes!=0u)
    {
        return 9;
    }
    put(image,216,64u);
    if (elf::c_file::open(image))
    {
        return 10;
    }
    return 0;
}
