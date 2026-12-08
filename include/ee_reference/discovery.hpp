#pragma once

#include <ee_reference/elf.hpp>
#include <ee_reference/reference.hpp>

#include <vector>

namespace ee_reference::analysis
{
enum class e_mapping_error { unsupported_file, invalid_range, ambiguous, not_executable, not_file_backed };

struct s_code_mapping
{
    std::size_t program_index;
    std::uint64_t file_offset;
    std::span<const std::uint8_t> bytes;
};

// Linked EE virtual addresses only. Count overlaps with every PT_LOAD
// memory range, including non-executable segments and BSS.
inline std::expected<s_code_mapping, e_mapping_error> map_linked_words(
    const elf::c_file& file, std::uint32_t address, std::uint32_t size, bool executable)
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_mapping_error::unsupported_file);
    }
    constexpr std::uint64_t limit = 0x100000000ULL;
    const std::uint64_t begin = address;
    const auto end = begin + size;
    if (size == 0 || address % 4u != 0 || size % 4u != 0 || end > limit)
    {
        return std::unexpected(e_mapping_error::invalid_range);
    }
    std::optional<std::size_t> selected;
    for (unsigned i = 0; i < file.header().phnum; ++i)
    {
        const auto p = *file.program(i);
        if (p.type != elf::pt_load || p.memsz == 0)
        {
            continue;
        }
        const std::uint64_t start = p.vaddr;
        const auto stop = start + p.memsz;
        if (stop > limit)
        {
            return std::unexpected(e_mapping_error::invalid_range);
        }
        if (start < end && begin < stop)
        {
            if (selected)
            {
                return std::unexpected(e_mapping_error::ambiguous);
            }
            selected = i;
        }
    }
    if (!selected)
    {
        return std::unexpected(executable ? e_mapping_error::not_executable : e_mapping_error::not_file_backed);
    }
    const auto p = *file.program(*selected);
    if ((executable && (p.flags & 1u) == 0) || begin < p.vaddr ||
        end > std::uint64_t{p.vaddr} + p.filesz)
    {
        return std::unexpected(executable ? e_mapping_error::not_executable : e_mapping_error::not_file_backed);
    }
    const auto delta = static_cast<std::size_t>(begin - p.vaddr);
    return s_code_mapping{*selected, std::uint64_t{p.offset} + delta,
        file.program_bytes(*selected)->subspan(delta, size)};
}

// Both use the same all-PT_LOAD overlap check. Table storage need not
// be executable; target instructions must independently be executable.
inline std::expected<s_code_mapping, e_mapping_error> map_executable(
    const elf::c_file& file, std::uint32_t address, std::uint32_t size)
{
    return map_linked_words(file, address, size, true);
}

inline std::expected<s_code_mapping, e_mapping_error> map_file_backed_words(
    const elf::c_file& file, std::uint32_t address, std::uint32_t size)
{
    return map_linked_words(file, address, size, false);
}

enum class e_entry_evidence { elf_entry, elf_function_symbol, direct_jal, stack_frame, leaf_return, tail_stub };

constexpr std::string_view entry_evidence_name(e_entry_evidence kind)
{
    switch (kind)
    {
    case e_entry_evidence::elf_entry: return "elf_entry";
    case e_entry_evidence::elf_function_symbol: return "elf_function_symbol";
    case e_entry_evidence::direct_jal: return "direct_jal";
    case e_entry_evidence::stack_frame: return "stack_frame";
    case e_entry_evidence::leaf_return: return "leaf_return";
    case e_entry_evidence::tail_stub: return "tail_stub";
    }
    return "unknown";
}

struct s_entry_candidate
{
    e_entry_evidence evidence;
    std::uint32_t address;
    std::optional<std::uint32_t> size;
    std::string_view name; // borrowed raw ELF name bytes
    std::size_t program_index;
    std::uint64_t file_offset;
    std::optional<std::size_t> symbol_table, symbol_index;
    std::optional<std::uint32_t> source_pc, source_word;
};

enum class e_discovery_error { unsupported_file, malformed_symbol_table, work_limit };

struct s_entry_candidates
{
    std::vector<s_entry_candidate> entries;
    std::size_t rejected_entries = 0;
    std::size_t symbols_examined = 0;
    std::size_t words_examined = 0;
    std::size_t rejected_calls = 0;
};

struct s_discovery_limits
{
    std::size_t symbols = 1000000;
    std::size_t words = 4000000;
    std::size_t entries = 1000000;
    std::size_t mapping_work = 16000000;
};

// Entry point and STT_FUNC symbols are independent evidence. Optional
// raw JAL scan is limited to executable allocated PROGBITS sections
// whose full mapping agrees with their file offset. It is not a CFG.
inline std::expected<s_entry_candidates, e_discovery_error> discover_entries(
    const elf::c_file& file, bool scan_calls = false, s_discovery_limits limits = {})
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_discovery_error::unsupported_file);
    }
    s_entry_candidates result;
    elf::c_name_lookup names;
    auto budget = limits.mapping_work;
    const auto cost = std::size_t{file.header().phnum};
    const auto map = [&](std::uint32_t address, std::uint32_t size)
        -> std::expected<s_code_mapping, e_mapping_error>
    {
        budget -= cost;
        return map_executable(file, address, size);
    };
    const auto append = [&](s_entry_candidate entry)
    {
        if (result.entries.size() >= limits.entries)
        {
            return false;
        }
        result.entries.push_back(entry);
        return true;
    };
    if (budget < cost)
    {
        return std::unexpected(e_discovery_error::work_limit);
    }
    if (const auto mapping = map(file.header().entry, 4))
    {
        if (!append({e_entry_evidence::elf_entry, file.header().entry, {}, {},
            mapping->program_index, mapping->file_offset, {}, {}, {}, {}}))
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
    }
    else
    {
        ++result.rejected_entries;
    }
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type == elf::sht_symtab || section.type == elf::sht_dynsym)
        {
            const auto count = file.symbol_count(i);
            if (!count)
            {
                return std::unexpected(e_discovery_error::malformed_symbol_table);
            }
            if (*count > limits.symbols - result.symbols_examined)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            result.symbols_examined += *count;
            for (std::size_t j = 0; j < *count; ++j)
            {
                const auto symbol = file.symbol_with_lookup(i, j, names);
                if (!symbol)
                {
                    return std::unexpected(symbol.error().code == elf::e_error::name_work_limit ?
                        e_discovery_error::work_limit : e_discovery_error::malformed_symbol_table);
                }
                if ((symbol->info & 15u) != 2u)
                {
                    continue;
                }
                const auto owner = symbol->shndx != 0 && symbol->shndx < 0xff00u
                    ? file.section(symbol->shndx) : std::nullopt;
                const auto size = symbol->size == 0 ? 4u : symbol->size;
                const std::uint64_t end = std::uint64_t{symbol->value} + size;
                if (!owner || owner->type != 1u || (owner->flags & 6u) != 6u ||
                    symbol->value < owner->addr || end > std::uint64_t{owner->addr} + owner->size)
                {
                    ++result.rejected_entries;
                    continue;
                }
                if (budget < cost)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                const auto mapping = map(symbol->value, size);
                if (!mapping || mapping->file_offset !=
                    std::uint64_t{owner->offset} + (symbol->value - owner->addr))
                {
                    ++result.rejected_entries;
                    continue;
                }
                if (!append({e_entry_evidence::elf_function_symbol, symbol->value,
                    symbol->size ? std::optional<std::uint32_t>{symbol->size} : std::nullopt,
                    symbol->name, mapping->program_index, mapping->file_offset, i, j, {}, {}}))
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
            }
        }
        if (!scan_calls || section.type != 1u || (section.flags & 6u) != 6u || section.size == 0)
        {
            continue;
        }
        if (budget < cost)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        const auto code = map(section.addr, section.size);
        if (!code || code->file_offset != section.offset)
        {
            continue;
        }
        if (section.size / 4u > limits.words - result.words_examined)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        result.words_examined += section.size / 4u;
        for (std::size_t offset = 0; offset < code->bytes.size(); offset += 4)
        {
            const auto word = elf::detail::u32(code->bytes, offset);
            if ((word >> 26) != 3u)
            {
                continue;
            }
            const auto pc = section.addr + static_cast<std::uint32_t>(offset);
            const auto target = ((pc + 4u) & 0xf0000000u) | ((word & 0x03ffffffu) << 2);
            if (budget < cost)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            const auto mapping = map(target, 4);
            if (!mapping)
            {
                ++result.rejected_calls;
                continue;
            }
            if (!append({e_entry_evidence::direct_jal, target, {}, {}, mapping->program_index,
                mapping->file_offset, {}, {}, pc, word}))
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
        }
    }
    return result;
}
}
