#pragma once

#include <ee_reference/jump_tables.hpp>

namespace ee_reference::analysis
{
enum class e_table_relocation_status { complete, malformed, work_limit };

struct s_table_relocation
{
    std::uint32_t slot_address;
    std::size_t relocation_section, relocation_index, target_section, symbol_table;
    std::uint32_t info, symbol_index;
    std::optional<std::int64_t> explicit_addend;
};

struct s_table_relocations
{
    e_table_relocation_status status;
    std::size_t examined;
    std::vector<s_table_relocation> records;
    std::vector<s_table_relocation> other_records; // raw correlations, not pointer evidence
};

// Observe ordinary R_MIPS_32 and separate raw relocation records for slots
// with an explicit, consistent
// allocated PROGBITS target section. Never reinterpret Sony raw fields,
// ET_REL offsets, or already-linked contents as implicit relocation addends.
inline s_table_relocations observe_table_relocations(const elf::c_file& file,
    const s_jump_table& table, std::size_t max_records = 1000000,
    std::size_t max_matches = 65536)
{
    s_table_relocations result{e_table_relocation_status::complete, 0, {}, {}};
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        result.status = e_table_relocation_status::malformed;
        return result;
    }
    const auto end = std::uint64_t{table.address} + std::uint64_t{table.entries.size()} * 4;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type != elf::sht_rel && section.type != elf::sht_rela)
        {
            continue;
        }
        const auto count = file.relocation_count(i);
        if (!count)
        {
            result.status = e_table_relocation_status::malformed;
            break;
        }
        if (section.info == 0)
        {
            continue;
        }
        const auto target = file.section(section.info);
        if (!target || target->type != 1u || (target->flags & 2u) == 0)
        {
            continue;
        }
        const auto target_end = std::uint64_t{target->addr} + target->size;
        if (target_end > 0x100000000ULL || target_end <= table.address || target->addr >= end)
        {
            continue;
        }
        if (*count > max_records - result.examined)
        {
            result.status = e_table_relocation_status::work_limit;
            break;
        }
        for (std::size_t k = 0; k < *count; ++k)
        {
            ++result.examined;
            const auto rel = file.relocation(i, k);
            if (!rel)
            {
                result.status = e_table_relocation_status::malformed;
                break;
            }
            if (rel->domain != elf::e_relocation_domain::ordinary_elf || rel->type == 0u ||
                rel->offset < table.address || std::uint64_t{rel->offset} + 4 > end ||
                rel->offset % 4 != 0 || rel->offset < target->addr ||
                std::uint64_t{rel->offset} + 4 > target_end ||
                std::uint64_t{target->offset} + (rel->offset - target->addr) !=
                    table.table_file_offset + (rel->offset - table.address))
            {
                continue;
            }
            if (result.records.size() + result.other_records.size() >= max_matches)
            {
                result.status = e_table_relocation_status::work_limit;
                break;
            }
            auto& records = rel->type == 2u ? result.records : result.other_records;
            records.push_back({rel->offset, i, k, section.info, section.link,
                rel->info, rel->symbol_field, rel->explicit_addend});
        }
        if (result.status != e_table_relocation_status::complete)
        {
            break;
        }
    }
    // Never publish partial relocation observations as a completed scan.
    if (result.status != e_table_relocation_status::complete)
    {
        result.records.clear();
        result.other_records.clear();
    }
    return result;
}
}
