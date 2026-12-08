#pragma once

#include <ee_reference/elf.hpp>

namespace ee_reference::elf
{
inline constexpr std::uint32_t sht_dvp_overlay_table = 0x7ffff420u;
inline constexpr std::uint32_t sht_dvp_overlay = 0x7ffff421u;
inline constexpr std::string_view dvp_overlay_table_name = ".DVP.ovlytab";
inline constexpr std::string_view dvp_overlay_strings_name = ".DVP.ovlystrtab";
inline constexpr std::size_t dvp_overlay_record_size = 12;

struct s_dvp_identifier
{
    unsigned id;
    std::string_view name;
};

// Full st_other byte values from the historical DVP header.
// Do not reduce these to ordinary ELF visibility bits.
inline constexpr s_dvp_identifier dvp_symbol_other_ids[] =
{
    {0xe8, "DMA"},
    {0xe9, "VIF"},
    {0xea, "GIF"},
    {0xeb, "VU"},
    {0xec, "RES1"},
    {0xed, "RES2"},
};

struct s_dvp_overlay
{
    std::uint32_t name_reference;
    std::uint32_t lma;
    std::uint32_t vma;
};

constexpr t_result<std::size_t> dvp_overlay_count(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() % dvp_overlay_record_size != 0)
    {
        return std::unexpected(s_error{e_error::bad_entry});
    }
    return bytes.size() / dvp_overlay_record_size;
}

constexpr t_result<s_dvp_overlay> read_dvp_overlay(
    std::span<const std::uint8_t> bytes, std::size_t index)
{
    const auto count = dvp_overlay_count(bytes);
    if (!count || index >= *count)
    {
        return std::unexpected(s_error{e_error::bad_entry, index});
    }
    const auto p = index * dvp_overlay_record_size;
    return s_dvp_overlay{detail::u32(bytes, p), detail::u32(bytes, p + 4),
        detail::u32(bytes, p + 8)};
}

// Linked-address interpretation used by the inspected Ghidra importer.
// Do not call on unrelocated references in ET_REL. No guest address is
// dereferenced; the string must lie entirely inside the supplied table.
namespace detail
{
inline t_result<std::string_view> resolve_dvp_name_impl(s_dvp_overlay record,
    std::uint32_t strings_address, std::span<const std::uint8_t> strings, c_name_lookup* lookup)
{
    if (strings.size() > 0x100000000ULL - strings_address ||
        record.name_reference < strings_address)
    {
        return std::unexpected(s_error{e_error::bad_name});
    }
    const auto name = inspection_name(strings, record.name_reference - strings_address, 0, lookup);
    if (!name)
    {
        return std::unexpected(name.error());
    }
    if (name->empty())
    {
        return std::unexpected(s_error{e_error::bad_name});
    }
    return *name;
}
}

inline t_result<std::string_view> resolve_dvp_name(s_dvp_overlay record,
    std::uint32_t strings_address, std::span<const std::uint8_t> strings)
{
    return detail::resolve_dvp_name_impl(record, strings_address, strings, nullptr);
}

inline t_result<std::string_view> resolve_dvp_name_with_lookup(s_dvp_overlay record,
    std::uint32_t strings_address, std::span<const std::uint8_t> strings, c_name_lookup& names)
{
    return detail::resolve_dvp_name_impl(record, strings_address, strings, &names);
}

enum class e_dvp_mapping_error
{
    not_linked_executable, missing_shadow, ambiguous_shadow, invalid_shadow,
    bad_range, ambiguous_segment, not_file_backed,
    invalid_record, invalid_strings, ambiguous_strings, name_work_limit
};

constexpr std::string_view dvp_mapping_error_name(e_dvp_mapping_error error)
{
    switch (error)
    {
    case e_dvp_mapping_error::not_linked_executable: return "not_linked_executable";
    case e_dvp_mapping_error::missing_shadow: return "missing_shadow";
    case e_dvp_mapping_error::ambiguous_shadow: return "ambiguous_shadow";
    case e_dvp_mapping_error::invalid_shadow: return "invalid_shadow";
    case e_dvp_mapping_error::bad_range: return "bad_range";
    case e_dvp_mapping_error::ambiguous_segment: return "ambiguous_segment";
    case e_dvp_mapping_error::not_file_backed: return "not_file_backed";
    case e_dvp_mapping_error::invalid_record: return "invalid_record";
    case e_dvp_mapping_error::invalid_strings: return "invalid_strings";
    case e_dvp_mapping_error::ambiguous_strings: return "ambiguous_strings";
    case e_dvp_mapping_error::name_work_limit: return "name_work_limit";
    }
    return "unknown";
}

struct s_dvp_payload
{
    std::size_t shadow_index, program_index;
    std::uint64_t file_offset;
    std::span<const std::uint8_t> bytes;
};

// Scoped linked-address interpretation of the historical emitter.
// Never read the shadow's own bytes, use p_paddr, or interpret VU VMA.
inline std::expected<s_dvp_payload, e_dvp_mapping_error> map_dvp_payload_with_lookup(
    const c_file& file, s_dvp_overlay record, std::string_view name, c_name_lookup& names)
{
    if (file.header().kind() != e_file_kind::executable)
    {
        return std::unexpected(e_dvp_mapping_error::not_linked_executable);
    }
    if (name.empty())
    {
        return std::unexpected(e_dvp_mapping_error::missing_shadow);
    }
    std::optional<std::size_t> shadow;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto current_name = file.section_name_with_lookup(i, names);
        if (!current_name)
        {
            return std::unexpected(current_name.error().code == e_error::name_work_limit ?
                e_dvp_mapping_error::name_work_limit : e_dvp_mapping_error::invalid_shadow);
        }
        const auto equal = names.equal(*current_name, name);
        if (!equal)
        {
            return std::unexpected(e_dvp_mapping_error::name_work_limit);
        }
        if (*equal)
        {
            if (shadow)
            {
                return std::unexpected(e_dvp_mapping_error::ambiguous_shadow);
            }
            shadow = i;
        }
    }
    if (!shadow)
    {
        return std::unexpected(e_dvp_mapping_error::missing_shadow);
    }
    const auto section = *file.section(*shadow);
    if (section.type != sht_dvp_overlay || section.size == 0)
    {
        return std::unexpected(e_dvp_mapping_error::invalid_shadow);
    }
    constexpr std::uint64_t limit = 0x100000000ULL;
    const std::uint64_t begin = record.lma;
    const auto end = begin + section.size;
    if (end > limit)
    {
        return std::unexpected(e_dvp_mapping_error::bad_range);
    }
    std::optional<std::size_t> mapped;
    for (unsigned i = 0; i < file.header().phnum; ++i)
    {
        const auto p = *file.program(i);
        if (p.type != pt_load || p.memsz == 0)
        {
            continue;
        }
        const std::uint64_t start = p.vaddr;
        const auto stop = start + p.memsz;
        if (stop > limit)
        {
            return std::unexpected(e_dvp_mapping_error::bad_range);
        }
        if (start < end && begin < stop)
        {
            if (mapped)
            {
                return std::unexpected(e_dvp_mapping_error::ambiguous_segment);
            }
            mapped = i;
        }
    }
    if (!mapped)
    {
        return std::unexpected(e_dvp_mapping_error::not_file_backed);
    }
    const auto p = *file.program(*mapped);
    if (begin < p.vaddr || end > std::uint64_t{p.vaddr} + p.filesz)
    {
        return std::unexpected(e_dvp_mapping_error::not_file_backed);
    }
    const auto delta = static_cast<std::size_t>(begin - p.vaddr);
    const auto bytes = file.program_bytes(*mapped);
    if (!bytes || delta > bytes->size() || section.size > bytes->size() - delta)
    {
        return std::unexpected(e_dvp_mapping_error::not_file_backed);
    }
    return s_dvp_payload{*shadow, *mapped, std::uint64_t{p.offset} + delta,
        bytes->subspan(delta, section.size)};
}

inline std::expected<s_dvp_payload, e_dvp_mapping_error> map_dvp_payload(
    const c_file& file, s_dvp_overlay record, std::string_view name)
{
    c_name_lookup names;
    return map_dvp_payload_with_lookup(file, record, name, names);
}

struct s_dvp_selection
{
    s_dvp_overlay record;
    std::string_view name;
    s_dvp_payload payload;
};

// Resolve one explicitly selected record without interpreting its VMA.
inline std::expected<s_dvp_selection, e_dvp_mapping_error> select_dvp_payload(
    const c_file& file, std::size_t table_index, std::size_t record_index)
{
    if (file.header().kind() != e_file_kind::executable)
    {
        return std::unexpected(e_dvp_mapping_error::not_linked_executable);
    }
    const auto table = file.section(table_index);
    const auto bytes = file.section_bytes(table_index);
    if (!table || table->type != sht_dvp_overlay_table || !bytes)
    {
        return std::unexpected(e_dvp_mapping_error::invalid_record);
    }
    const auto record = read_dvp_overlay(*bytes, record_index);
    if (!record)
    {
        return std::unexpected(e_dvp_mapping_error::invalid_record);
    }
    c_name_lookup names;
    std::optional<std::size_t> strings;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto name = file.section_name_with_lookup(i, names);
        if (!name)
        {
            return std::unexpected(name.error().code == e_error::name_work_limit ?
                e_dvp_mapping_error::name_work_limit : e_dvp_mapping_error::invalid_strings);
        }
        if (*name == dvp_overlay_strings_name)
        {
            if (strings)
            {
                return std::unexpected(e_dvp_mapping_error::ambiguous_strings);
            }
            strings = i;
        }
    }
    if (!strings)
    {
        return std::unexpected(e_dvp_mapping_error::invalid_strings);
    }
    const auto text = file.section_bytes(*strings);
    if (!text)
    {
        return std::unexpected(e_dvp_mapping_error::invalid_strings);
    }
    const auto name = resolve_dvp_name_with_lookup(*record, file.section(*strings)->addr, *text, names);
    if (!name)
    {
        return std::unexpected(name.error().code == e_error::name_work_limit ?
            e_dvp_mapping_error::name_work_limit : e_dvp_mapping_error::invalid_strings);
    }
    const auto payload = map_dvp_payload_with_lookup(file, *record, *name, names);
    if (!payload)
    {
        return std::unexpected(payload.error());
    }
    return s_dvp_selection{*record, *name, *payload};
}

inline const s_dvp_identifier* find_dvp_symbol_other(unsigned id)
{
    for (const auto& record : dvp_symbol_other_ids)
    {
        if (record.id == id)
        {
            return &record;
        }
    }
    return nullptr;
}
}
