#pragma once

#include <ee_reference/discovery.hpp>

#include <algorithm>
#include <string>
#include <tuple>

namespace ee_reference::analysis
{
enum class e_symbol_range_status
{
    declared_range, entry_only, undefined, special_section, non_executable_section,
    invalid_range, mapping_conflict
};

constexpr std::string_view symbol_range_status_name(e_symbol_range_status status)
{
    switch (status)
    {
    case e_symbol_range_status::declared_range: return "declared_range";
    case e_symbol_range_status::entry_only: return "entry_only";
    case e_symbol_range_status::undefined: return "undefined";
    case e_symbol_range_status::special_section: return "special_section";
    case e_symbol_range_status::non_executable_section: return "non_executable_section";
    case e_symbol_range_status::invalid_range: return "invalid_range";
    case e_symbol_range_status::mapping_conflict: return "mapping_conflict";
    }
    return "unknown";
}

enum class e_symbol_range_relation { same_range, same_entry, contained_range, partial_overlap, entry_inside };

constexpr std::string_view symbol_range_relation_name(e_symbol_range_relation relation)
{
    switch (relation)
    {
    case e_symbol_range_relation::same_range: return "same_range";
    case e_symbol_range_relation::same_entry: return "same_entry";
    case e_symbol_range_relation::contained_range: return "contained_range";
    case e_symbol_range_relation::partial_overlap: return "partial_overlap";
    case e_symbol_range_relation::entry_inside: return "entry_inside";
    }
    return "unknown";
}

enum class e_symbol_range_error { unsupported_file, malformed_symbol_table, work_limit };

struct s_symbol_range_limits
{
    std::size_t symbols = 1000000u, records = 65536u, name_bytes = 1048576u,
        mapping_work = 16000000u, relations = 1000000u;
};

struct s_symbol_range
{
    std::size_t table, index;
    std::string name;
    std::uint32_t value, size;
    std::uint16_t section;
    std::uint8_t info, other;
    e_symbol_range_status status;
    std::optional<std::uint32_t> section_offset;
    std::optional<std::uint64_t> file_offset;
    std::optional<std::size_t> program;
};

struct s_symbol_range_relation
{
    std::size_t first, second; // indexes into records; ordered by range, not table
    e_symbol_range_relation kind;
};

struct s_symbol_ranges
{
    bool section_relative;
    std::size_t symbols_examined = 0u;
    std::vector<s_symbol_range> records;
    std::vector<s_symbol_range_relation> relations;
};

// Explicit STT_FUNC metadata, not proof of function ownership. A zero
// size validates only the entry word and never acquires a guessed extent.
// Keep every table/index identity, including aliases and rejected records.
inline std::expected<s_symbol_ranges,e_symbol_range_error> observe_symbol_ranges(
    const elf::c_file& file, s_symbol_range_limits limits = {})
{
    using status = e_symbol_range_status;
    using error = e_symbol_range_error;
    const auto kind = file.header().kind();
    if (kind != elf::e_file_kind::relocatable && kind != elf::e_file_kind::executable)
    {
        return std::unexpected(error::unsupported_file);
    }
    s_symbol_ranges result{kind == elf::e_file_kind::relocatable,0u,{},{}};
    elf::c_name_lookup names;
    std::vector<std::size_t> valid;
    for (std::size_t i = 1u; i < file.header().shnum; ++i)
    {
        const auto table = *file.section(i);
        if (table.type != elf::sht_symtab && table.type != elf::sht_dynsym)
        {
            continue;
        }
        const auto count = file.symbol_count(i);
        if (!count)
        {
            return std::unexpected(error::malformed_symbol_table);
        }
        if (*count > limits.symbols - result.symbols_examined)
        {
            return std::unexpected(error::work_limit);
        }
        result.symbols_examined += *count;
        for (std::size_t j = 0u; j < *count; ++j)
        {
            const auto symbol = file.symbol_with_lookup(i,j,names);
            if (!symbol)
            {
                return std::unexpected(symbol.error().code == elf::e_error::name_work_limit ?
                    error::work_limit : error::malformed_symbol_table);
            }
            if ((symbol->info & 15u) != 2u)
            {
                continue;
            }
            if (result.records.size() >= limits.records || symbol->name.size() > limits.name_bytes)
            {
                return std::unexpected(error::work_limit);
            }
            limits.name_bytes -= symbol->name.size();
            s_symbol_range r{i,j,std::string(symbol->name),symbol->value,symbol->size,
                symbol->shndx,symbol->info,symbol->other,status::invalid_range,{},{},{}};
            if (r.section == 0u)
            {
                r.status = status::undefined;
            }
            else if (r.section >= 0xff00u)
            {
                r.status = status::special_section;
            }
            else
            {
                const auto owner = file.section(r.section);
                if (!owner || owner->type != 1u || (owner->flags & 6u) != 6u ||
                    !file.section_bytes(r.section))
                {
                    r.status = status::non_executable_section;
                }
                else
                {
                    const std::uint64_t base = result.section_relative ? 0u : owner->addr;
                    const auto extent = r.size == 0u ? 4u : r.size;
                    const auto end = std::uint64_t{r.value} + extent;
                    if (r.value >= base && end <= base + owner->size &&
                        end <= 0x100000000ULL && base + owner->size <= 0x100000000ULL &&
                        (r.value | extent) % 4u == 0u &&
                        (result.section_relative || owner->addr % 4u == 0u))
                    {
                        const auto offset = static_cast<std::uint32_t>(r.value - base);
                        const auto file_offset = std::uint64_t{owner->offset} + offset;
                        r.status = r.size == 0u ? status::entry_only : status::declared_range;
                        if (!result.section_relative)
                        {
                            const auto cost = std::size_t{file.header().phnum};
                            if (cost > limits.mapping_work)
                            {
                                return std::unexpected(error::work_limit);
                            }
                            limits.mapping_work -= cost;
                            const auto mapped = map_executable(file,r.value,extent);
                            if (!mapped || mapped->file_offset != file_offset)
                            {
                                r.status = status::mapping_conflict;
                            }
                            else
                            {
                                r.program = mapped->program_index;
                            }
                        }
                        if (r.status != status::mapping_conflict)
                        {
                            r.section_offset = offset;
                            r.file_offset = file_offset;
                            valid.push_back(result.records.size());
                        }
                    }
                }
            }
            result.records.push_back(std::move(r));
        }
    }
    // Section-relative ranges from different sections are never merged.
    // Linked aliases in distinct sections remain distinct provenance.
    std::sort(valid.begin(),valid.end(),[&](std::size_t a,std::size_t b)
    {
        const auto& x = result.records[a];
        const auto& y = result.records[b];
        return std::tuple{x.section,*x.section_offset,a} < std::tuple{y.section,*y.section_offset,b};
    });
    for (std::size_t i = 0u; i < valid.size(); ++i)
    {
        const auto& x = result.records[valid[i]];
        const auto begin = *x.section_offset;
        const auto end = std::uint64_t{begin} + x.size;
        for (std::size_t j = i + 1u; j < valid.size(); ++j)
        {
            const auto& y = result.records[valid[j]];
            const auto next = *y.section_offset;
            if (x.section != y.section || (next != begin && next >= end))
            {
                break;
            }
            auto relation = e_symbol_range_relation::partial_overlap;
            if (begin == next)
            {
                relation = x.size == y.size && x.size != 0u ?
                    e_symbol_range_relation::same_range : e_symbol_range_relation::same_entry;
            }
            else if (y.size == 0u)
            {
                relation = e_symbol_range_relation::entry_inside;
            }
            else if (std::uint64_t{next} + y.size <= end)
            {
                relation = e_symbol_range_relation::contained_range;
            }
            if (result.relations.size() >= limits.relations)
            {
                return std::unexpected(error::work_limit);
            }
            result.relations.push_back({valid[i],valid[j],relation});
        }
    }
    return result;
}
}
