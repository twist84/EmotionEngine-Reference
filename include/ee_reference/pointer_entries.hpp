#pragma once

#include <ee_reference/discovery.hpp>

namespace ee_reference::analysis
{
enum class e_pointer_scan_policy { data_sections, include_mixed_wax };
struct s_pointer_entry
{
    std::size_t source_section, source_program;
    std::uint32_t source_address;
    std::uint64_t source_file_offset;
    std::uint32_t target;
    std::size_t target_program;
    std::uint64_t target_file_offset;
    std::uint32_t target_word;
    std::optional<std::uint32_t> run_address;
    std::size_t run_words = 0;
    std::uint32_t source_flags = 0;
};

struct s_pointer_family
{
    std::size_t source_section, source_program;
    std::uint32_t first_slot, stride_bytes;
    std::uint64_t first_file_offset;
    std::size_t rows;
};

struct s_pointer_entries
{
    std::vector<s_pointer_entry> entries;
    std::vector<s_pointer_family> families;
    std::size_t sections_examined = 0, sections_rejected = 0;
    std::size_t words_examined = 0, mapping_rejected = 0, selector_rejected = 0;
    std::size_t pointer_runs = 0;
};

// Raw aligned little-endian pointers in mapped allocated non-executable
// PROGBITS. A recognized nonzero target word is necessary, not sufficient
// for code intent. Adjacent runs are observations, not proven tables.
inline std::expected<s_pointer_entries, e_discovery_error> discover_pointer_entries(
    const elf::c_file& file, s_discovery_limits limits = {},
    e_pointer_scan_policy policy = e_pointer_scan_policy::data_sections)
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_discovery_error::unsupported_file);
    }
    s_pointer_entries result;
    auto budget = limits.mapping_work;
    const auto cost = std::size_t{file.header().phnum};
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        const bool data = (section.flags & 6u) == 2u;
        const bool mixed = policy == e_pointer_scan_policy::include_mixed_wax &&
            (section.flags & 7u) == 7u;
        if (section.type != 1u || (!data && !mixed) || section.size == 0)
        {
            continue;
        }
        ++result.sections_examined;
        if (budget < cost)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        budget -= cost;
        const auto source = map_file_backed_words(file, section.addr, section.size);
        if (!source || source->file_offset != section.offset)
        {
            ++result.sections_rejected;
            continue;
        }
        const auto count = source->bytes.size() / 4u;
        if (count > limits.words - result.words_examined)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        result.words_examined += count;
        std::size_t run_begin = result.entries.size();
        const auto finish_run = [&]()
        {
            const auto end = result.entries.size();
            const auto length = end - run_begin;
            if (length >= 3u)
            {
                const auto& first = result.entries[run_begin];
                bool distinct = false;
                for (std::size_t j = run_begin + 1u; j < end; ++j)
                {
                    distinct = distinct || result.entries[j].target != first.target;
                }
                if (distinct)
                {
                    ++result.pointer_runs;
                    for (std::size_t j = run_begin; j < end; ++j)
                    {
                        result.entries[j].run_address = first.source_address;
                        result.entries[j].run_words = length;
                    }
                }
            }
            run_begin = end;
        };
        for (std::size_t j = 0; j < count; ++j)
        {
            const auto raw = elf::detail::u32(source->bytes, j * 4u);
            if (raw == 0 || raw % 4u != 0)
            {
                finish_run();
                continue;
            }
            if (budget < cost)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            budget -= cost;
            const auto target = map_executable(file, raw, 4);
            if (!target)
            {
                ++result.mapping_rejected;
                finish_run();
                continue;
            }
            const auto word = elf::detail::u32(target->bytes, 0);
            if (word == 0 || decode_ee(word).status != e_selector_status::recognized)
            {
                ++result.selector_rejected;
                finish_run();
                continue;
            }
            if (result.entries.size() >= limits.entries)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            result.entries.push_back({i, source->program_index,
                section.addr + static_cast<std::uint32_t>(j * 4u), source->file_offset + j * 4u,
                raw, target->program_index, target->file_offset, word, {}, 0, section.flags});
        }
        finish_run();
    }
    // Entries are ordered by section and source address. Observe maximal
    // fixed-stride chains outside contiguous arrays, independently for
    // each of seven small strides. No assumed row origin or field layout.
    const auto n = result.entries.size();
    for (std::uint32_t stride = 8; stride <= 32; stride += 4)
    {
        std::vector<std::size_t> next(n, n);
        std::vector<bool> predecessor(n, false);
        std::size_t j = 0;
        for (std::size_t i = 0; i < n; ++i)
        {
            const auto& entry = result.entries[i];
            if (entry.run_address)
            {
                continue;
            }
            const auto wanted = std::uint64_t{entry.source_address} + stride;
            for (; j < n && (result.entries[j].source_section < entry.source_section ||
                (result.entries[j].source_section == entry.source_section &&
                 result.entries[j].source_address < wanted)); ++j)
            {
            }
            if (j < n && result.entries[j].source_section == entry.source_section &&
                result.entries[j].source_address == wanted && !result.entries[j].run_address)
            {
                next[i] = j;
                predecessor[j] = true;
            }
        }
        for (std::size_t i = 0; i < n; ++i)
        {
            if (predecessor[i] || next[i] == n)
            {
                continue;
            }
            const auto& first = result.entries[i];
            std::size_t rows = 1;
            bool distinct = false;
            for (auto k = next[i]; k != n; k = next[k])
            {
                ++rows;
                distinct = distinct || result.entries[k].target != first.target;
            }
            if (rows >= 3u && distinct)
            {
                if (result.families.size() >= limits.entries)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                result.families.push_back({first.source_section, first.source_program,
                    first.source_address, stride, first.source_file_offset, rows});
            }
        }
    }
    return result;
}
}
