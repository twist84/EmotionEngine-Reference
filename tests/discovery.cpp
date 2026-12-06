#include <ee_reference/discovery.hpp>
#include <ee_reference/entry_patterns.hpp>

#include <array>
#include <fstream>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;

template<std::size_t t_size>
void put(std::array<std::uint8_t, t_size>& bytes, std::size_t offset,
         std::uint32_t value, unsigned width = 4)
{
    for (unsigned i = 0; i < width; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

std::array<std::uint8_t, 448> fixture()
{
    std::array<std::uint8_t, 448> bytes{};
    bytes[0] = 0x7f; bytes[1] = 'E'; bytes[2] = 'L'; bytes[3] = 'F';
    bytes[4] = 1; bytes[5] = 1; bytes[6] = 1;
    put(bytes, 16, 2, 2); put(bytes, 18, 8, 2); put(bytes, 20, 1);
    put(bytes, 24, 0x1000); put(bytes, 28, 52); put(bytes, 32, 116);
    put(bytes, 40, 52, 2); put(bytes, 42, 32, 2); put(bytes, 44, 1, 2);
    put(bytes, 46, 40, 2); put(bytes, 48, 4, 2); put(bytes, 50, 1, 2);
    put(bytes, 52, 1); put(bytes, 56, 320); put(bytes, 60, 0x1000);
    put(bytes, 68, 32); put(bytes, 72, 48); put(bytes, 76, 5); put(bytes, 80, 4);
    // String table.
    put(bytes, 160, 3); put(bytes, 172, 280); put(bytes, 176, 8);
    bytes[281] = 'f'; bytes[282] = 0xff; bytes[283] = 'x';
    // Executable allocated PROGBITS, matching the segment.
    put(bytes, 200, 1); put(bytes, 204, 6); put(bytes, 208, 0x1000);
    put(bytes, 212, 320); put(bytes, 216, 32);
    // Symbol table: null, function, alias, out-of-file function.
    put(bytes, 240, 2); put(bytes, 252, 368); put(bytes, 256, 64);
    put(bytes, 260, 1); put(bytes, 272, 16);
    for (unsigned i = 1; i < 4; ++i)
    {
        const auto p = 368u + i * 16u;
        put(bytes, p, 1); put(bytes, p + 4, i == 3 ? 0x1020u : 0x1008u);
        put(bytes, p + 8, i == 1 ? 8u : 0u);
        bytes[p + 12] = 2;
        put(bytes, p + 14, 2, 2);
    }
    put(bytes, 320, 0x0c000402u); // JAL 0x1008
    put(bytes, 324, 0x0c000408u); // JAL 0x1020, BSS only
    return bytes;
}

int main(int argc, char** argv)
{
    auto bytes = fixture();
    auto file = elf::c_file::open(bytes);
    if (!file)
    {
        return 1;
    }
    const auto result = a::discover_entries(*file, true);
    if (!result || result->entries.size() != 4 || result->rejected_entries != 1 ||
        result->rejected_calls != 1 || result->symbols_examined != 4 || result->words_examined != 8)
    {
        return 2;
    }
    if (result->entries[1].evidence != a::e_entry_evidence::direct_jal ||
        result->entries[1].source_pc != 0x1000u || result->entries[1].address != 0x1008u ||
        result->entries[2].size != 8u || result->entries[3].size ||
        result->entries[3].file_offset != 328u)
    {
        return 3;
    }
    a::s_discovery_limits limit{};
    limit.words = 7;
    if (a::discover_entries(*file, true, limit) ||
        a::map_executable(*file, 0x1020, 4) ||
        a::map_executable(*file, 0x1001, 4))
    {
        return 4;
    }
    if (argc == 2)
    {
        std::ofstream out(argv[1], std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!out)
        {
            return 5;
        }
    }
    else if (argc != 1)
    {
        return 6;
    }
    // Non-executable overlapping memory invalidates otherwise executable mapping.
    put(bytes, 44, 2, 2); put(bytes, 84, 1); put(bytes, 88, 352);
    put(bytes, 92, 0x1008); put(bytes, 100, 0); put(bytes, 104, 4);
    put(bytes, 108, 4);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 7;
    }
    const auto ambiguous = a::map_executable(*file, 0x1008, 4);
    if (ambiguous || ambiguous.error() != a::e_mapping_error::ambiguous)
    {
        return 8;
    }
    // Separate synthetic mapped section: stack frame, then a leaf
    // after a return. Neither changes legacy entry/JAL observations.
    bytes = fixture();
    put(bytes, 320, 0x27bdffe0u); // ADDIU SP,SP,-32
    put(bytes, 324, 0xffbf0010u); // SD RA,16(SP)
    put(bytes, 328, 0x03e00008u);
    put(bytes, 332, 0);
    put(bytes, 336, 0x24820001u); // ADDIU V0,A0,1
    put(bytes, 340, 0x03e00008u);
    put(bytes, 344, 0);
    put(bytes, 348, 0x27bdfff0u); // truncated frame
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 9;
    }
    const auto patterns = a::discover_entry_patterns(*file);
    if (!patterns || patterns->words_examined != 8 || patterns->entries.size() != 2 ||
        patterns->entries[0].evidence != a::e_entry_evidence::stack_frame ||
        patterns->entries[0].address != 0x1000u || patterns->entries[0].source_pc != 0x1004u ||
        patterns->entries[1].evidence != a::e_entry_evidence::leaf_return ||
        patterns->entries[1].address != 0x1010u || patterns->entries[1].source_pc != 0x1014u)
    {
        return 10;
    }
    limit.words = 8;
    limit.entries = 1;
    if (a::discover_entry_patterns(*file, limit))
    {
        return 11;
    }
    limit.entries = 10;
    limit.mapping_work = 0;
    if (a::discover_entry_patterns(*file, limit))
    {
        return 12;
    }
    // Out-of-frame save, leaf RA clobber and truncated frame.
    put(bytes, 324, 0xffbf0020u);
    put(bytes, 336, 0x249f0001u);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 13;
    }
    // Allocation in a branch delay slot cannot seed a frame.
    put(bytes, 320, 0x10000002u);
    put(bytes, 324, 0x27bdffe0u);
    put(bytes, 328, 0xffbf0010u);
    put(bytes, 332, 0x2f746573u);
    put(bytes, 336, 0x742e6269u);
    put(bytes, 340, 0x0000006eu);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 14;
    }
    // RA save after a distinct callee-saved store and an intervening NOP.
    bytes = fixture();
    put(bytes, 320, 0x27bdffc0u);
    put(bytes, 324, 0xffb00020u);
    put(bytes, 328, 0);
    put(bytes, 332, 0x7fbf0030u);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 16;
    }
    const auto deferred_save = a::discover_entry_patterns(*file);
    if (!deferred_save || deferred_save->entries.size() != 1 ||
        deferred_save->entries[0].source_pc != 0x100cu)
    {
        return 17;
    }
    // Disallow overlapping stores, duplicate saves and arbitrary arithmetic.
    for (const auto bad : {0xffb00030u, 0xffb00020u, 0x27bd0010u})
    {
        put(bytes, 324, 0xffb00020u);
        put(bytes, 328, bad);
        file = elf::c_file::open(bytes);
        if (!file || !a::discover_entry_patterns(*file) ||
            !a::discover_entry_patterns(*file)->entries.empty())
        {
            return 18;
        }
    }
    // Also reject an overlapping store to a distinct register.
    put(bytes, 328, 0xffb10030u);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) ||
        !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 19;
    }
    // Overlapping sections do not supply pattern evidence.
    put(bytes, 320, 0x67bdffe0u);
    put(bytes, 324, 0x7fbf0010u);
    put(bytes, 44, 2, 2); put(bytes, 84, 1); put(bytes, 88, 352);
    put(bytes, 92, 0x1008); put(bytes, 100, 0); put(bytes, 104, 4);
    put(bytes, 108, 4);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 15;
    }
    return 0;
}
