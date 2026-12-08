#pragma once

#include <ee_reference/elf.hpp>

#include <vector>

namespace ee_reference::analysis
{
enum class e_gp_source { program_reginfo, section_reginfo, symbol };

constexpr std::string_view gp_source_name(e_gp_source source)
{
    switch (source)
    {
    case e_gp_source::program_reginfo: return "program_reginfo";
    case e_gp_source::section_reginfo: return "section_reginfo";
    case e_gp_source::symbol: return "symbol";
    }
    return "unknown";
}

struct s_gp_candidate
{
    e_gp_source source;
    std::uint32_t value;
    std::size_t table_index;
    std::optional<std::size_t> symbol_index;
    std::string_view name;
};

struct s_gp_candidates
{
    std::vector<s_gp_candidate> entries;
    std::size_t symbols_examined = 0;
    bool conflicting_values = false;
};

enum class e_gp_error { unsupported_file, malformed_metadata, work_limit };

// Observations only: retain every source, even equal values or zero.
// No consensus selection, segment-range inference or relocation applied.
inline std::expected<s_gp_candidates, e_gp_error> discover_gp(
    const elf::c_file& file, std::size_t max_symbols = 1000000,
    std::size_t max_entries = 65536)
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_gp_error::unsupported_file);
    }
    s_gp_candidates result;
    elf::c_name_lookup names;
    const auto append = [&](s_gp_candidate candidate)
    {
        if (result.entries.size() >= max_entries)
        {
            return false;
        }
        if (!result.entries.empty() && result.entries.front().value != candidate.value)
        {
            result.conflicting_values = true;
        }
        result.entries.push_back(candidate);
        return true;
    };
    for (unsigned i = 0; i < file.header().phnum; ++i)
    {
        if (file.program(i)->type != elf::pt_reginfo)
        {
            continue;
        }
        const auto reginfo = elf::parse_reginfo(*file.program_bytes(i));
        if (!reginfo)
        {
            return std::unexpected(e_gp_error::malformed_metadata);
        }
        if (!append({e_gp_source::program_reginfo, reginfo->gp_value, i, {}, {}}))
        {
            return std::unexpected(e_gp_error::work_limit);
        }
    }
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type == elf::sht_reginfo)
        {
            const auto bytes = file.section_bytes(i);
            if (!bytes)
            {
                return std::unexpected(e_gp_error::malformed_metadata);
            }
            const auto reginfo = elf::parse_reginfo(*bytes);
            if (!reginfo)
            {
                return std::unexpected(e_gp_error::malformed_metadata);
            }
            if (!append({e_gp_source::section_reginfo, reginfo->gp_value, i, {}, {}}))
            {
                return std::unexpected(e_gp_error::work_limit);
            }
        }
        if (section.type != elf::sht_symtab && section.type != elf::sht_dynsym)
        {
            continue;
        }
        const auto count = file.symbol_count(i);
        if (!count)
        {
            return std::unexpected(e_gp_error::malformed_metadata);
        }
        if (*count > max_symbols - result.symbols_examined)
        {
            return std::unexpected(e_gp_error::work_limit);
        }
        result.symbols_examined += *count;
        for (std::size_t j = 0; j < *count; ++j)
        {
            const auto symbol = file.symbol_with_lookup(i, j, names);
            if (!symbol)
            {
                return std::unexpected(symbol.error().code == elf::e_error::name_work_limit ?
                    e_gp_error::work_limit : e_gp_error::malformed_metadata);
            }
            if (symbol->name != "_gp" && symbol->name != "_GP")
            {
                continue;
            }
            // Only defined ordinary section or SHN_ABS symbols.
            if (symbol->shndx == 0 || (symbol->shndx >= 0xff00u && symbol->shndx != 0xfff1u))
            {
                continue;
            }
            if (!append({e_gp_source::symbol, symbol->value, i, j, symbol->name}))
            {
                return std::unexpected(e_gp_error::work_limit);
            }
        }
    }
    return result;
}
}
