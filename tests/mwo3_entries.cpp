#include <ee_reference/mwo3_entries.hpp>

#include <array>

namespace elf=ee_reference::elf;
using k=elf::e_mwo3_entry_kind;

int main()
{
    // Text crosses a 256 MiB jump region; JAL's PC+4 selects the next region.
    const std::array<std::uint8_t,24> text{
        0,0,0,0, 1,0,0,12, 0,0,0,0,
        0xe0,0xff,0xbd,0x67, 8,0,0xe0,3, 0,0,0,0};
    const std::array<std::uint8_t,5> data{4,0,0,0x10,0xff};
    const elf::s_mwo3_image image{{2,0x0fffffb8u,24,5,0,0,0},{},text,data};
    const std::array<elf::s_mwo3_external_reference,3> refs{{
        {0x10000004u,0xffffffffffffffffULL},{0x10000005u,1u},{0x10000004u,2u}}};
    const auto report=elf::observe_mwo3_entries(image,refs);
    if (!report || report->text_begin!=0x0ffffff8u || report->text_end!=0x10000010u ||
        report->data_tail_bytes!=1u || report->observations.size()!=5u)
    {
        return 1;
    }
    const auto& rows=report->observations;
    if (rows[0].kind!=k::leading_code || rows[0].target!=0x0ffffffcu ||
        rows[1].kind!=k::direct_jal || rows[1].target!=0x10000004u ||
        rows[1].source_file_offset!=68u || rows[2].kind!=k::data_word ||
        rows[2].source_file_offset!=88u || rows[3].kind!=k::external_reference ||
        rows[3].external_key!=0xffffffffffffffffULL || rows[4].external_key!=2u)
    {
        return 2;
    }
    auto invalid=image;
    invalid.header.load+=1u;
    if (elf::observe_mwo3_entries(invalid))
    {
        return 3;
    }
    invalid=image;
    invalid.header.load=0xffffffbcu;
    if (elf::observe_mwo3_entries(invalid))
    {
        return 4;
    }
    const std::array<std::uint8_t,16> returning{8,0,0xe0,3,1,0,0,0,0,0,0,0,0xf0,0xff,0xbd,0x27};
    const elf::s_mwo3_image second{{3,0x1000,16,0,0,0,0},{},returning,{}};
    const auto after=elf::observe_mwo3_entries(second);
    if (!after || after->observations.size()!=2u ||
        after->observations[1].kind!=k::frame_after_return || after->observations[1].target!=0x104cu)
    {
        return 5;
    }
    return 0;
}
