#include <ee_reference/elf.hpp>

#include <array>
#include <fstream>
#include <vector>

namespace elf = ee_reference::elf;
using t_bytes = std::vector<std::uint8_t>;

void put(t_bytes& bytes, std::size_t offset, std::uint32_t value, unsigned size = 4)
{
    for (unsigned i = 0; i < size; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

t_bytes header(std::uint16_t type = 2)
{
    t_bytes bytes(52);
    bytes[0] = 0x7f;
    bytes[1] = 'E'; bytes[2] = 'L'; bytes[3] = 'F';
    bytes[4] = 1; bytes[5] = 1; bytes[6] = 1;
    put(bytes, 16, type, 2);
    put(bytes, 18, 8, 2);
    put(bytes, 20, 1);
    put(bytes, 36, 0x00920000u);
    put(bytes, 40, 52, 2);
    return bytes;
}

t_bytes sections()
{
    auto bytes = header();
    bytes.resize(320);
    put(bytes, 32, 52);
    put(bytes, 46, 40, 2);
    put(bytes, 48, 5, 2);
    put(bytes, 50, 1, 2);
    // Section 1: string table, also used for symbol names.
    put(bytes, 92 + 4, 3);
    put(bytes, 92 + 16, 252);
    put(bytes, 92 + 20, 5);
    bytes[253] = 'f'; bytes[254] = 'o'; bytes[255] = 'o';
    // Section 2: symbol table, one symbol.
    put(bytes, 132 + 4, 2);
    put(bytes, 132 + 16, 260);
    put(bytes, 132 + 20, 16);
    put(bytes, 132 + 24, 1);
    put(bytes, 132 + 36, 16);
    put(bytes, 260, 1);
    put(bytes, 264, 0x1234);
    // Section 3: RELA, one signed addend.
    put(bytes, 172 + 4, 4);
    put(bytes, 172 + 16, 276);
    put(bytes, 172 + 20, 12);
    put(bytes, 172 + 24, 2);
    put(bytes, 172 + 28, 4);
    put(bytes, 172 + 36, 12);
    put(bytes, 276, 0x1000);
    put(bytes, 280, 250);
    put(bytes, 284, 0xfffffffeu);
    // Section 4: NOBITS, no file backing.
    put(bytes, 212 + 4, 8);
    put(bytes, 212 + 16, 0xfffffff0u);
    put(bytes, 212 + 20, 64);
    return bytes;
}

int main(int argc, char** argv)
{
    static_assert(elf::all_relocation_kinds().size() == 23);
    static_assert(elf::find_relocation_kind(250)->name == "R_MIPSSCE_MHI16");
    static_assert(!elf::find_relocation_kind(251)->pinned_irx_loader_supported);
    auto bytes = header();
    auto file = elf::c_file::open(bytes);
    if (!file || !file->header().r5900_flag() || file->section(0) || file->program(0))
    {
        return 1;
    }
    for (std::size_t size = 0; size < 52; ++size)
    {
        if (elf::c_file::open(std::span<const std::uint8_t>(bytes).first(size)))
        {
            return 2;
        }
    }
    bytes[5] = 2;
    if (elf::c_file::open(bytes))
    {
        return 3;
    }
    bytes = header();
    put(bytes, 28, 0xfffffffcu);
    put(bytes, 42, 32, 2);
    put(bytes, 44, 2, 2);
    if (elf::c_file::open(bytes))
    {
        return 4;
    }
    bytes = sections();
    file = elf::c_file::open(bytes);
    if (!file || file->section_bytes(4) || file->symbol_count(2) != std::size_t{1})
    {
        return 5;
    }
    const auto symbol = file->symbol(2, 0);
    const auto relocation = file->relocation(3, 0);
    if (!symbol || symbol->name != "foo" || symbol->value != 0x1234u ||
        !relocation || relocation->explicit_addend != -2LL ||
        relocation->domain != elf::e_relocation_domain::ordinary_elf)
    {
        return 6;
    }
    bytes = sections();
    put(bytes, 16, 0xff91, 2);
    put(bytes, 172 + 24, 0);
    put(bytes, 280, 0xabcdefFAu);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 7;
    }
    const auto sony = file->relocation(3, 0);
    if (!sony || sony->symbol_field != 0xabcdefu || sony->type != 250u ||
        sony->domain != elf::e_relocation_domain::sony_module ||
        file->header().kind() != elf::e_file_kind::erx_v2)
    {
        return 8;
    }
    bytes = sections();
    put(bytes, 132 + 36, 0);
    file = elf::c_file::open(bytes);
    if (!file || file->symbol_count(2))
    {
        return 9;
    }
    bytes = sections();
    put(bytes, 260, 5);
    file = elf::c_file::open(bytes);
    if (!file || file->symbol(2, 0))
    {
        return 10;
    }
    t_bytes module(46);
    put(module, 8, 0x12345678);
    put(module, 24, 0x2000);
    put(module, 40, 0x102, 2);
    module[42] = 'E'; module[43] = 'E';
    const auto ee = elf::parse_module(module, true);
    if (!ee || ee->name != "EE" || ee->gp_value != 0x12345678u || ee->erx_lib_addr != 0x2000u)
    {
        return 11;
    }
    module[44] = 'x'; module[45] = 'x';
    if (elf::parse_module(module, true))
    {
        return 12;
    }
    const std::array<std::uint8_t, 24> reginfo{};
    if (!elf::parse_reginfo(reginfo) || elf::parse_reginfo(std::span(reginfo).first(23)))
    {
        return 13;
    }
    // Program table and PT_LOAD bounds/alignment.
    bytes = header();
    bytes.resize(100);
    put(bytes, 28, 52);
    put(bytes, 42, 32, 2);
    put(bytes, 44, 1, 2);
    put(bytes, 52, 1);
    put(bytes, 56, 84);
    put(bytes, 60, 0x1004);
    put(bytes, 68, 16);
    put(bytes, 72, 32);
    put(bytes, 80, 16);
    if (!elf::c_file::open(bytes))
    {
        return 14;
    }
    put(bytes, 72, 15);
    if (elf::c_file::open(bytes))
    {
        return 15;
    }
    bytes = sections();
    bytes[256] = 'x';
    if (elf::c_file::open(bytes))
    {
        return 16;
    }
    if (argc == 2)
    {
        bytes = sections();
        std::ofstream output(argv[1], std::ios::binary);
        if (!output.write(reinterpret_cast<const char*>(bytes.data()),
                          static_cast<std::streamsize>(bytes.size())))
        {
            return 17;
        }
    }
    return 0;
}
