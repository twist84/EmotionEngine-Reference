#pragma once

#include <ee_reference/discovery.hpp>

namespace ee_reference::analysis
{
enum class e_table_encoding { absolute32, signed_relative32 };
enum class e_table_error { unsupported_file, invalid_request, table_mapping, work_limit };
enum class e_table_target_status { executable_mapping, address_overflow, invalid_range, ambiguous, not_executable };

struct s_table_error
{
    e_table_error code;
    std::optional<e_mapping_error> mapping_error;
};

struct s_table_target
{
    std::uint32_t slot_address, raw;
    std::uint64_t slot_file_offset;
    std::optional<std::int64_t> displacement;
    std::optional<std::uint32_t> target;
    e_table_target_status status;
    std::optional<std::size_t> target_program;
    std::optional<std::uint64_t> target_file_offset;
    std::optional<std::uint32_t> target_word;
    std::optional<e_selector_status> target_selector;
};

struct s_jump_table
{
    std::uint32_t address;
    e_table_encoding encoding;
    std::optional<std::uint32_t> relative_base;
    std::size_t table_program;
    std::uint64_t table_file_offset;
    std::vector<s_table_target> entries;
    std::uint32_t table_program_flags;
};

constexpr std::string_view table_target_status_name(e_table_target_status status)
{
    switch (status)
    {
    case e_table_target_status::executable_mapping: return "executable_mapping";
    case e_table_target_status::address_overflow: return "address_overflow";
    case e_table_target_status::invalid_range: return "invalid_range";
    case e_table_target_status::ambiguous: return "ambiguous";
    case e_table_target_status::not_executable: return "not_executable";
    }
    return "unknown";
}

constexpr std::string_view table_mapping_error_name(e_mapping_error error)
{
    switch (error)
    {
    case e_mapping_error::unsupported_file: return "unsupported_file";
    case e_mapping_error::invalid_range: return "invalid_range";
    case e_mapping_error::ambiguous: return "ambiguous";
    case e_mapping_error::not_executable: return "not_executable";
    case e_mapping_error::not_file_backed: return "not_file_backed";
    }
    return "unknown";
}

// An explicitly bounded interpretation of caller-selected linked bytes.
// No assumption that any slot is used by an actual instruction, no
// inferred table length or GP, no function ownership or traversed edges.
inline std::expected<s_jump_table, s_table_error> inspect_jump_table(
    const elf::c_file& file, std::uint32_t address, std::uint32_t count,
    e_table_encoding encoding, std::optional<std::uint32_t> relative_base = {},
    std::size_t max_entries = 65536, std::size_t max_mapping_work = 16000000)
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(s_table_error{e_table_error::unsupported_file, {}});
    }
    if (count == 0 || count > 0x3fffffffu || address % 4u != 0 ||
        (encoding != e_table_encoding::absolute32 && encoding != e_table_encoding::signed_relative32) ||
        (encoding == e_table_encoding::signed_relative32) != relative_base.has_value())
    {
        return std::unexpected(s_table_error{e_table_error::invalid_request, {}});
    }
    const auto cost = std::size_t{file.header().phnum};
    if (count > max_entries || cost > max_mapping_work ||
        (cost != 0 && count > (max_mapping_work - cost) / cost))
    {
        return std::unexpected(s_table_error{e_table_error::work_limit, {}});
    }
    const auto table = map_file_backed_words(file, address, count * 4u);
    if (!table)
    {
        return std::unexpected(s_table_error{e_table_error::table_mapping, table.error()});
    }
    s_jump_table result{address, encoding, relative_base, table->program_index, table->file_offset, {},
        file.program(table->program_index)->flags};
    result.entries.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i)
    {
        const auto raw = elf::detail::u32(table->bytes, std::size_t{i} * 4u);
        s_table_target entry{address + i * 4u, raw, table->file_offset + std::uint64_t{i} * 4u,
            {}, {}, e_table_target_status::address_overflow, {}, {}, {}, {}};
        if (relative_base)
        {
            const auto displacement = static_cast<std::int64_t>(raw) -
                ((raw & 0x80000000u) != 0 ? 0x100000000LL : 0LL);
            entry.displacement = displacement;
            const auto value = static_cast<std::int64_t>(*relative_base) + displacement;
            if (value >= 0 && value <= 0xffffffffLL)
            {
                entry.target = static_cast<std::uint32_t>(value);
            }
        }
        else
        {
            entry.target = raw;
        }
        if (entry.target)
        {
            const auto target = map_executable(file, *entry.target, 4);
            if (target)
            {
                entry.status = e_table_target_status::executable_mapping;
                entry.target_program = target->program_index;
                entry.target_file_offset = target->file_offset;
                entry.target_word = elf::detail::u32(target->bytes, 0);
                entry.target_selector = decode_ee(*entry.target_word).status;
            }
            else
            {
                switch (target.error())
                {
                case e_mapping_error::invalid_range: entry.status = e_table_target_status::invalid_range; break;
                case e_mapping_error::ambiguous: entry.status = e_table_target_status::ambiguous; break;
                default: entry.status = e_table_target_status::not_executable; break;
                }
            }
        }
        result.entries.push_back(entry);
    }
    return result;
}
}
