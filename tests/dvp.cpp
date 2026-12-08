#include <ee_reference/dvp.hpp>

#include <array>

namespace elf = ee_reference::elf;

template<std::size_t t_size>
void put(std::array<std::uint8_t, t_size>& bytes, std::size_t offset,
         std::uint32_t word, unsigned size = 4)
{
    for (unsigned i = 0; i < size; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(word >> (i * 8u));
    }
}

std::array<std::uint8_t, 384> mapping_fixture()
{
    std::array<std::uint8_t, 384> bytes{};
    bytes[0] = 0x7f; bytes[1] = 'E'; bytes[2] = 'L'; bytes[3] = 'F';
    bytes[4] = 1; bytes[5] = 1; bytes[6] = 1;
    put(bytes, 16, 2, 2);
    put(bytes, 18, 8, 2);
    put(bytes, 20, 1);
    put(bytes, 28, 52);
    put(bytes, 32, 116);
    put(bytes, 40, 52, 2);
    put(bytes, 42, 32, 2);
    put(bytes, 44, 1, 2);
    put(bytes, 46, 40, 2);
    put(bytes, 48, 4, 2);
    put(bytes, 50, 1, 2);
    put(bytes, 52, 1);
    put(bytes, 56, 320);
    put(bytes, 60, 0x1000);
    put(bytes, 64, 0x3000);
    put(bytes, 68, 32);
    put(bytes, 72, 48);
    put(bytes, 80, 4);
    put(bytes, 156 + 4, 3);
    put(bytes, 156 + 16, 288);
    put(bytes, 156 + 20, 5);
    bytes[289] = 'o'; bytes[290] = 'v'; bytes[291] = 'l';
    put(bytes, 196, 1);
    put(bytes, 196 + 4, elf::sht_dvp_overlay);
    put(bytes, 196 + 16, 352);
    put(bytes, 196 + 20, 8);
    bytes[328] = 0x12;
    bytes[352] = 0x99;
    return bytes;
}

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
    static_assert(elf::find_relocation_kind(120)->name == "R_MIPS_DVP_11_PCREL");
    static_assert(elf::find_relocation_kind(124) == nullptr);
    const auto vu_symbol = elf::find_dvp_symbol_other(0xeb);
    if (!vu_symbol || vu_symbol->name != "VU" || elf::find_dvp_symbol_other(0x03))
    {
        return 2;
    }
    elf::c_name_lookup string_lookup(4);
    const auto bounded = elf::resolve_dvp_name_with_lookup(*first, 0x102000u, strings, string_lookup);
    const auto repeated = elf::resolve_dvp_name_with_lookup(*first, 0x102000u, strings, string_lookup);
    const auto refused = elf::resolve_dvp_name_with_lookup(*second, 0x102000u, strings, string_lookup);
    const auto empty = elf::resolve_dvp_name_with_lookup({0x102003u,0,0}, 0x102000u, strings, string_lookup);
    if (!bounded || *bounded != "abc" || !repeated || repeated->data() != bounded->data() ||
        string_lookup.remaining() != 0 || refused || refused.error().code != elf::e_error::name_work_limit ||
        empty || empty.error().code != elf::e_error::bad_name)
    {
        return 10;
    }
    auto image = mapping_fixture();
    auto file = elf::c_file::open(image);
    if (!file)
    {
        return 3;
    }
    const auto mapped = elf::map_dvp_payload(*file, {0, 0x1008, 0}, "ovl");
    if (!mapped || mapped->file_offset != 328 || mapped->bytes.size() != 8 ||
        mapped->bytes[0] != 0x12 || mapped->shadow_index != 2 || mapped->program_index != 0)
    {
        return 4;
    }
    if (elf::map_dvp_payload(*file, {0, 0x3008, 0}, "ovl") ||
        elf::map_dvp_payload(*file, {0, 0x101c, 0}, "ovl") ||
        elf::map_dvp_payload(*file, {0, 0xfffffffcu, 0}, "ovl") ||
        elf::map_dvp_payload(*file, {0, 0x1008, 0}, "missing"))
    {
        return 5;
    }
    {
        elf::c_name_lookup lookup(7);
        const auto bounded_mapping = elf::map_dvp_payload_with_lookup(*file, {0,0x1008,0}, "ovl", lookup);
        const auto exhausted_mapping = elf::map_dvp_payload_with_lookup(*file, {0,0x1008,0}, "ovl", lookup);
        const auto borrowed_name = file->section_name(2);
        if (!bounded_mapping || bounded_mapping->file_offset != mapped->file_offset ||
            lookup.remaining() != 0 || exhausted_mapping ||
            exhausted_mapping.error() != elf::e_dvp_mapping_error::name_work_limit ||
            !borrowed_name || !elf::map_dvp_payload_with_lookup(*file, {0,0x1008,0}, *borrowed_name, lookup))
        {
            return 11;
        }
    }
    put(image, 236, 1);
    put(image, 240, elf::sht_dvp_overlay);
    put(image, 252, 360);
    put(image, 256, 8);
    file = elf::c_file::open(image);
    if (!file)
    {
        return 6;
    }
    const auto duplicate = elf::map_dvp_payload(*file, {0, 0x1008, 0}, "ovl");
    if (duplicate || duplicate.error() != elf::e_dvp_mapping_error::ambiguous_shadow)
    {
        return 7;
    }
    image = mapping_fixture();
    put(image, 44, 2, 2);
    put(image, 84, 1);
    put(image, 88, 336);
    put(image, 92, 0x100c);
    put(image, 100, 4);
    put(image, 104, 4);
    put(image, 112, 4);
    file = elf::c_file::open(image);
    if (!file)
    {
        return 8;
    }
    const auto overlapping = elf::map_dvp_payload(*file, {0, 0x1008, 0}, "ovl");
    if (overlapping || overlapping.error() != elf::e_dvp_mapping_error::ambiguous_segment)
    {
        return 9;
    }
    return 0;
}
