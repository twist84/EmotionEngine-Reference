#pragma once

#include <ee_reference/elf.hpp>

namespace ee_reference::elf
{
enum class e_erx_range_status
{
    absent, inconsistent_sentinel, empty, overflow, no_named_section,
    ambiguous_section, inconsistent_section, non_file_backed, section_match
};

constexpr std::string_view erx_range_status_name(e_erx_range_status status)
{
    switch (status)
    {
    case e_erx_range_status::absent: return "absent";
    case e_erx_range_status::inconsistent_sentinel: return "inconsistent_sentinel";
    case e_erx_range_status::empty: return "empty";
    case e_erx_range_status::overflow: return "overflow";
    case e_erx_range_status::no_named_section: return "no_named_section";
    case e_erx_range_status::ambiguous_section: return "ambiguous_section";
    case e_erx_range_status::inconsistent_section: return "inconsistent_section";
    case e_erx_range_status::non_file_backed: return "non_file_backed";
    case e_erx_range_status::section_match: return "section_match";
    }
    return "unknown";
}

struct s_erx_range
{
    std::uint32_t address, size;
    e_erx_range_status status;
    std::optional<std::size_t> section;
    std::optional<std::uint32_t> file_offset;
};

// Match the generator's named section address/size fields, not a
// runtime load address or an interpretation of library records.
inline t_result<s_erx_range> observe_erx_range(const c_file& file,
    std::string_view name, std::uint32_t address, std::uint32_t size)
{
    s_erx_range result{address, size, e_erx_range_status::no_named_section, {}, {}};
    if (address == 0xffffffffu)
    {
        result.status = size == 0 ? e_erx_range_status::absent : e_erx_range_status::inconsistent_sentinel;
        return result;
    }
    if (size == 0)
    {
        result.status = e_erx_range_status::empty;
        return result;
    }
    if (std::uint64_t{address} + size > 0x100000000ULL)
    {
        result.status = e_erx_range_status::overflow;
        return result;
    }
    for (std::size_t i = 1; i < file.header().shnum; ++i)
    {
        const auto section_name = file.section_name(i);
        if (!section_name)
        {
            return std::unexpected(section_name.error());
        }
        if (*section_name != name)
        {
            continue;
        }
        if (result.section)
        {
            result.section.reset();
            result.status = e_erx_range_status::ambiguous_section;
            return result;
        }
        result.section = i;
    }
    if (result.section)
    {
        const auto section = *file.section(*result.section);
        if (section.addr != address || section.size != size)
        {
            result.status = e_erx_range_status::inconsistent_section;
        }
        else if (!file.section_bytes(*result.section))
        {
            result.status = e_erx_range_status::non_file_backed;
        }
        else
        {
            result.status = e_erx_range_status::section_match;
            result.file_offset = section.offset;
        }
    }
    return result;
}

struct s_erx_ranges
{
    s_erx_range library, stub;
};

inline t_result<s_erx_ranges> inspect_erx_ranges(const c_file& file, bool program, std::size_t index)
{
    const auto kind = file.header().kind();
    if (kind != e_file_kind::erx && kind != e_file_kind::erx_v2)
    {
        return std::unexpected(s_error{e_error::bad_metadata, index});
    }
    const auto p = program ? file.program(index) : std::nullopt;
    const auto s = program ? std::nullopt : file.section(index);
    if ((program && (!p || p->type != sony_ee_module)) ||
        (!program && (!s || s->type != sony_ee_module)))
    {
        return std::unexpected(s_error{e_error::bad_metadata, index});
    }
    const auto bytes = program ? file.program_bytes(index) : file.section_bytes(index);
    if (!bytes)
    {
        return std::unexpected(s_error{e_error::bad_metadata, index});
    }
    const auto module = parse_module(*bytes, true);
    if (!module)
    {
        return std::unexpected(module.error());
    }
    const auto library = observe_erx_range(file, ".erx.lib", module->erx_lib_addr, module->erx_lib_size);
    if (!library)
    {
        return std::unexpected(library.error());
    }
    const auto stub = observe_erx_range(file, ".erx.stub", module->erx_stub_addr, module->erx_stub_size);
    if (!stub)
    {
        return std::unexpected(stub.error());
    }
    return s_erx_ranges{*library, *stub};
}
}
