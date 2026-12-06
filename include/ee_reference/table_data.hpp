#pragma once

#include <ee_reference/jump_tables.hpp>

namespace ee_reference::analysis
{
struct s_target_data
{
    std::uint32_t slot_address;
    std::uint32_t target;
    std::optional<e_mapping_error> mapping_error;
    std::optional<std::size_t> program;
    std::optional<std::uint64_t> file_offset;
    std::optional<std::uint32_t> program_flags, first_word;
    std::optional<std::size_t> path_like_bytes; // excludes terminating NUL
};

struct s_table_data
{
    bool complete = true;
    std::vector<s_target_data> records;
};

constexpr bool path_alphanumeric(std::uint8_t ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
        (ch >= '0' && ch <= '9');
}

// Lexical evidence only: restricted ASCII, a directory separator,
// an extension of one to eight alphanumeric characters, and a NUL.
// No filename, encoding, asset type, or actual code/data classification.
inline std::optional<std::size_t> observe_path_prefix(std::span<const std::uint8_t> bytes)
{
    if (bytes.empty() || !path_alphanumeric(bytes.front()))
    {
        return {};
    }
    std::size_t separator = 0, dot = 0;
    for (std::size_t i = 0; i < bytes.size() && i < 128; ++i)
    {
        const auto ch = bytes[i];
        if (ch == 0)
        {
            if (i >= 6 && separator != 0 && dot > separator + 1 &&
                i > dot + 1 && i - dot - 1 <= 8)
            {
                for (std::size_t j = dot + 1; j < i; ++j)
                {
                    if (!path_alphanumeric(bytes[j]))
                    {
                        return {};
                    }
                }
                return i;
            }
            return {};
        }
        if (ch == '/' || ch == 92)
        {
            separator = i;
        }
        else if (ch == '.')
        {
            dot = i;
        }
        else if (!path_alphanumeric(ch) && ch != '_' && ch != '-' && ch != ' ')
        {
            return {};
        }
    }
    return {};
}

// Independently map candidate target bytes even when not executable.
// Validate the complete rounded string range against all PT_LOAD ranges
// before publishing a lexical hint. Never alter the original target status.
inline s_table_data observe_table_data(const elf::c_file& file, const s_jump_table& table,
    std::size_t max_mapping_work = 16000000)
{
    s_table_data result;
    auto budget = max_mapping_work;
    const auto cost = std::size_t{file.header().phnum};
    for (const auto& entry : table.entries)
    {
        if (!entry.target)
        {
            continue;
        }
        if (cost > budget / 2)
        {
            result.complete = false;
            result.records.clear();
            break;
        }
        budget -= cost * 2;
        s_target_data record{entry.slot_address, *entry.target, {}, {}, {}, {}, {}, {}};
        const auto mapping = map_file_backed_words(file, *entry.target, 4);
        if (!mapping)
        {
            record.mapping_error = mapping.error();
        }
        else
        {
            record.program = mapping->program_index;
            record.file_offset = mapping->file_offset;
            const auto program = *file.program(mapping->program_index);
            record.program_flags = program.flags;
            record.first_word = elf::detail::u32(mapping->bytes, 0);
            const auto bytes = file.program_bytes(mapping->program_index)->subspan(
                static_cast<std::size_t>(*entry.target - program.vaddr));
            const auto length = observe_path_prefix(bytes);
            if (length)
            {
                const auto rounded = static_cast<std::uint32_t>((*length + 4) & ~std::size_t{3});
                const auto whole = map_file_backed_words(file, *entry.target, rounded);
                if (whole && whole->program_index == mapping->program_index &&
                    whole->file_offset == mapping->file_offset)
                {
                    record.path_like_bytes = length;
                }
            }
        }
        result.records.push_back(record);
    }
    return result;
}
}
