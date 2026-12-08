#include <ee_reference/gp.hpp>
#include <ee_reference/dwarf1.hpp>
#include <ee_reference/erx.hpp>
#include <ee_reference/symbol_ranges.hpp>

namespace elf = ee_reference::elf;
namespace analysis = ee_reference::analysis;

using t_bytes = std::array<std::uint8_t,226>;

void put(t_bytes& bytes, std::size_t offset, std::uint32_t value, unsigned size = 4)
{
    for (unsigned i = 0; i < size; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

t_bytes fixture()
{
    t_bytes bytes{};
    bytes[0] = 0x7f;
    bytes[1] = 'E';
    bytes[2] = 'L';
    bytes[3] = 'F';
    bytes[4] = bytes[5] = bytes[6] = 1;
    put(bytes,16,2,2);
    put(bytes,18,8,2);
    put(bytes,20,1);
    put(bytes,32,52);
    put(bytes,36,0x20920000);
    put(bytes,40,52,2);
    put(bytes,46,40,2);
    put(bytes,48,3,2);
    put(bytes,50,2,2);
    put(bytes,92,1);
    put(bytes,96,2);
    put(bytes,108,172);
    put(bytes,112,48);
    put(bytes,116,2);
    put(bytes,120,1);
    put(bytes,124,4);
    put(bytes,128,16);
    put(bytes,136,3);
    put(bytes,148,220);
    put(bytes,152,6);
    put(bytes,164,1);
    put(bytes,188,1);
    put(bytes,204,3);
    bytes[221] = 'x';
    bytes[222] = 0x80;
    bytes[223] = 'y';
    bytes[224] = 'z';
    return bytes;
}

int main()
{
    auto bytes = fixture();
    const auto file = elf::c_file::open(bytes);
    if (!file)
    {
        return 1;
    }
    elf::c_name_lookup names(6);
    const auto section = file->section_name_with_lookup(1,names);
    const auto first = file->symbol_with_lookup(1,1,names);
    const auto suffix = file->symbol_with_lookup(1,2,names);
    const auto null_symbol = file->symbol_with_lookup(1,0,names);
    if (!section || !first || !suffix || !null_symbol || names.remaining() != 0 ||
        section->size() != 4 || section->data() != reinterpret_cast<const char*>(bytes.data()+221) ||
        static_cast<unsigned char>((*section)[1]) != 0x80 ||
        first->name != *section || suffix->name != "yz" || !null_symbol->name.empty() ||
        first->name != file->symbol(1,1)->name || suffix->name != file->symbol(1,2)->name)
    {
        return 2;
    }
    for (unsigned i = 0; i < 10000; ++i)
    {
        const auto repeated = file->symbol_with_lookup(1,1,names);
        if (!repeated || repeated->name.data() != first->name.data())
        {
            return 3;
        }
    }
    const std::array<std::uint8_t,4> another{'x','y','z',0};
    const auto exhausted = names.resolve(another,0);
    const auto invalid = names.resolve(another,4);
    if (exhausted || exhausted.error().code != elf::e_error::name_work_limit ||
        invalid || invalid.error().code != elf::e_error::bad_name)
    {
        return 4;
    }
    const std::array<std::uint8_t,3> unterminated{'x','y','z'};
    elf::c_name_lookup exact(3), short_budget(2);
    const auto missing = exact.resolve(unterminated,0);
    const auto limited = short_budget.resolve(unterminated,0);
    if (missing || missing.error().code != elf::e_error::bad_name ||
        limited || limited.error().code != elf::e_error::name_work_limit)
    {
        return 5;
    }
    const auto entries = analysis::discover_entries(*file);
    const auto gp = analysis::discover_gp(*file);
    const auto ranges = analysis::observe_symbol_ranges(*file);
    if (!entries || !gp || !ranges || entries->symbols_examined != 3 ||
        gp->symbols_examined != 3 || ranges->symbols_examined != 3 ||
        !entries->entries.empty() || !gp->entries.empty() || !ranges->records.empty())
    {
        return 6;
    }
    // New immutable backing storage: discarded non-functions still validate names.
    auto bad_bytes = fixture();
    put(bad_bytes,204,6);
    const auto bad = elf::c_file::open(bad_bytes);
    if (!bad || analysis::discover_entries(*bad) || analysis::discover_gp(*bad) ||
        analysis::observe_symbol_ranges(*bad))
    {
        return 7;
    }
    elf::c_name_lookup comparisons(2);
    const auto same = comparisons.equal("yz",suffix->name);
    const auto different_size = comparisons.equal("x",suffix->name);
    const auto refused = comparisons.equal("yz",suffix->name);
    if (!same || !*same || !different_size || *different_size || refused ||
        refused.error().code != elf::e_error::name_work_limit)
    {
        return 8;
    }
    const auto debug = elf::observe_dwarf1(*file);
    elf::c_name_lookup erx_names(4);
    const auto erx_limited = elf::observe_erx_range_with_lookup(*file, ".none", 4, 4, erx_names);
    if (!debug || !debug->empty() || erx_limited ||
        erx_limited.error().code != elf::e_error::name_work_limit)
    {
        return 9;
    }
    auto invalid_section = fixture();
    put(invalid_section,92,6);
    const auto bad_section = elf::c_file::open(invalid_section);
    if (!bad_section || elf::observe_dwarf1(*bad_section) ||
        elf::observe_erx_range(*bad_section, ".none", 4, 4))
    {
        return 10;
    }
    return 0;
}
