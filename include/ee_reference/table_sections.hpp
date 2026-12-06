#pragma once

#include <ee_reference/jump_tables.hpp>

namespace ee_reference::analysis
{
enum class e_section_relation { consistent, partial_overlap, file_disagreement, non_file_backed, invalid_range };

constexpr std::string_view section_relation_name(e_section_relation relation)
{
    switch (relation)
    {
    case e_section_relation::consistent: return "consistent";
    case e_section_relation::partial_overlap: return "partial_overlap";
    case e_section_relation::file_disagreement: return "file_disagreement";
    case e_section_relation::non_file_backed: return "non_file_backed";
    case e_section_relation::invalid_range: return "invalid_range";
    }
    return "unknown";
}

struct s_table_section
{
    std::optional<std::uint32_t> slot_address; // null denotes the entire table
    std::size_t section;
    std::uint32_t type, flags, address, size, offset;
    e_section_relation relation;
};

struct s_table_sections
{
    bool complete = true;
    std::size_t examined = 0;
    std::vector<s_table_section> records;
};

// Independent section evidence, not a code/data verdict. Include all
// overlapping allocated sections, even conflicting ones.
inline s_table_sections observe_table_sections(const elf::c_file& file,
    const s_jump_table& table, std::size_t max_work = 1000000,
    std::size_t max_records = 65536)
{
    s_table_sections result;
    const auto observe = [&](std::uint32_t address, std::uint64_t size,
        std::uint64_t file_offset, std::optional<std::uint32_t> slot)
    {
        const auto end = std::uint64_t{address} + size;
        for (std::size_t i = 0; i < file.header().shnum; ++i)
        {
            if (result.examined >= max_work)
            {
                return false;
            }
            ++result.examined;
            const auto section = *file.section(i);
            const auto stop = std::uint64_t{section.addr} + section.size;
            if ((section.flags & 2u) == 0 || section.size == 0 ||
                section.addr >= end || address >= stop)
            {
                continue;
            }
            auto relation = e_section_relation::consistent;
            if (stop > 0x100000000ULL)
            {
                relation = e_section_relation::invalid_range;
            }
            else if (section.addr > address || stop < end)
            {
                relation = e_section_relation::partial_overlap;
            }
            else if (section.type == elf::sht_nobits || section.type == elf::sht_null)
            {
                relation = e_section_relation::non_file_backed;
            }
            else if (std::uint64_t{section.offset} + (address - section.addr) != file_offset)
            {
                relation = e_section_relation::file_disagreement;
            }
            if (result.records.size() >= max_records)
            {
                return false;
            }
            result.records.push_back({slot, i, section.type, section.flags,
                section.addr, section.size, section.offset, relation});
        }
        return true;
    };
    result.complete = observe(table.address, std::uint64_t{table.entries.size()} * 4,
        table.table_file_offset, {});
    for (const auto& entry : table.entries)
    {
        if (!result.complete)
        {
            break;
        }
        if (entry.target && entry.target_file_offset)
        {
            result.complete = observe(*entry.target, 4, *entry.target_file_offset, entry.slot_address);
        }
    }
    if (!result.complete)
    {
        result.records.clear();
    }
    return result;
}
}
