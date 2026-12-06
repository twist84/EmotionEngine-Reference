#include <ee_reference/dvp.hpp>

#include <array>

namespace elf = ee_reference::elf;

int main()
{
    constexpr std::array<std::uint8_t, 24> records{
        0x00, 0x20, 0x10, 0x00, 0x00, 0x30, 0x10, 0x00, 0xf8, 0x3f, 0x00, 0x00,
        0x04, 0x20, 0x10, 0x00, 0x20, 0x30, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00};
    static_assert(elf::dvp_overlay_count(records).value() == 2);
    static_assert(elf::dvp_overlay_count({}).value() == 0);
    static_assert(!elf::dvp_overlay_count(std::span(records).first(23)));
    static_assert(!elf::read_dvp_overlay(records, 2));
    constexpr auto first = elf::read_dvp_overlay(records, 0);
    static_assert(first && first->name_reference == 0x102000u &&
        first->lma == 0x103000u && first->vma == 0x3ff8u);
    const std::array<std::uint8_t, 8> strings{'a', 'b', 'c', 0, 'x', 'y', 'z', 0};
    const auto second = elf::read_dvp_overlay(records, 1);
    if (elf::resolve_dvp_name(*first, 0x102000u, strings).value() != "abc" ||
        elf::resolve_dvp_name(*second, 0x102000u, strings).value() != "xyz" ||
        elf::resolve_dvp_name(*first, 0x102001u, strings) ||
        elf::resolve_dvp_name(*second, 0x102000u, std::span(strings).first(7)) ||
        elf::resolve_dvp_name(*first, 0xfffffffcu, strings) ||
        elf::resolve_dvp_name({0x102003u, 0, 0}, 0x102000u, strings))
    {
        return 1;
    }
    if (!elf::find_relocation_kind(120) || elf::find_relocation_kind(120)->name != "R_MIPS_DVP_11_PCREL" || elf::find_relocation_kind(124) ||
        elf::find_dvp_symbol_other(0xeb)->name != "VU" ||
        elf::find_dvp_symbol_other(0x03))
    {
        return 2;
    }
    return 0;
}
