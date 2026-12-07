#include <ee_reference/dwarf1.hpp>

#include <array>

namespace elf=ee_reference::elf;
using e=elf::e_dwarf1_error;
using k=elf::e_dwarf1_record_kind;

int main()
{
    // Length-framed short records never expose a semantic tag.
    for (unsigned length=4u;length<8u;++length)
    {
        std::array<std::uint8_t,7> bytes{static_cast<std::uint8_t>(length),0,0,0,6,0,0xff};
        const auto result=elf::read_dwarf1(std::span(bytes).first(length));
        if (!result || result->records.size()!=1u || result->records[0].kind!=k::short_record ||
            result->records[0].tag || !result->attributes.empty())
        {
            return 1;
        }
    }
    for (unsigned n=1u;n<=7u;++n)
    {
        const std::array<std::uint8_t,7> zero{};
        const auto result=elf::read_dwarf1(std::span(zero).first(n));
        if (!result || result->records[0].kind!=k::zero_tail || result->records[0].length)
        {
            return 2;
        }
    }
    const std::array<std::uint8_t,8> zero{};
    const auto invalid=elf::read_dwarf1(zero);
    if (invalid || invalid.error().code!=e::invalid_length)
    {
        return 3;
    }
    // Entry with unknown attribute identity but known form, exact 64-bit value.
    const std::array<std::uint8_t,16> entry{16,0,0,0,6,0,0xf7,0xab,
        0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};
    const auto parsed=elf::read_dwarf1(entry);
    if (!parsed || parsed->attributes.size()!=1u || parsed->attributes[0].identifier!=0xabf7u ||
        parsed->attributes[0].scalar!=0xffffffffffffffffULL || parsed->records[0].tag!=6u)
    {
        return 4;
    }
    const auto attr_limit=elf::read_dwarf1(entry,1u,0u);
    const auto rec_limit=elf::read_dwarf1(entry,0u);
    if (attr_limit || attr_limit.error().code!=e::attribute_limit ||
        rec_limit || rec_limit.error().code!=e::record_limit)
    {
        return 5;
    }
    for (std::size_t n=1u;n<entry.size();++n)
    {
        if (elf::read_dwarf1(std::span(entry).first(n)))
        {
            return 6;
        }
    }
    return 0;
}
