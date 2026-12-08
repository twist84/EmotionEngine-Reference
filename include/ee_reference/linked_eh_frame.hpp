#pragma once

#include <ee_reference/eh_frame.hpp>
#include <ee_reference/r5900_elf_profile.hpp>

#include <utility>

namespace ee_reference::elf
{
enum class e_linked_eh_frame_state { observed, missing_section, unavailable_names };
enum class e_linked_eh_frame_error
{
    unsupported_profile, section_name, duplicate_section, invalid_section,
    section_mapping, offset_mismatch, targeted_relocation, frame_parse, work_limit
};

struct s_linked_eh_frame_error
{
    e_linked_eh_frame_error code;
    std::optional<std::size_t> section_index{};
    std::optional<s_error> name_error{};
    std::optional<analysis::e_mapping_error> mapping_error{};
    std::optional<s_eh_frame_error> frame_error{};
};

enum class e_frame_section_scope
{
    no_overlap, partial_overlap, multiple_overlaps, ee_text_hint,
    vu_text_hint, dvp_hint, other_executable_section, unverified_section
};

struct s_frame_range_mapping
{
    std::size_t fde_index;
    std::optional<analysis::e_mapping_error> mapping_error{};
    std::optional<std::size_t> program_index{};
    std::optional<std::uint64_t> file_offset{};
    e_frame_section_scope section_scope = e_frame_section_scope::no_overlap;
    std::optional<std::size_t> section_index{};
};

struct s_linked_eh_frame_limits
{
    static constexpr std::size_t max_work = 16000000u;
    s_eh_frame_limits frame{};
    std::size_t name_work = c_name_lookup::default_work;
    std::size_t work = max_work;
};

struct s_linked_eh_frame_observations
{
    s_r5900_header_observation profile;
    e_linked_eh_frame_state state;
    std::optional<std::size_t> section_index{};
    std::optional<std::size_t> program_index{};
    std::optional<s_eh_frame_observations> frame{};
    std::vector<s_frame_range_mapping> mappings;
    std::size_t work_consumed{};
};

using t_linked_eh_frame_result =
    std::expected<s_linked_eh_frame_observations, s_linked_eh_frame_error>;

// Linked, already parsed ELF32 only. The existing all-PT_LOAD mapping
// rule is reused; no new loader policy or automatic function admission.
inline t_linked_eh_frame_result observe_linked_eh_frame(
    const c_file& file, s_linked_eh_frame_limits limits = {})
{
    using e = e_linked_eh_frame_error;
    const auto profile = observe_r5900_header(file.header());
    if (profile.profile == e_r5900_profile::other)
    {
        return std::unexpected(s_linked_eh_frame_error{e::unsupported_profile});
    }

    s_linked_eh_frame_observations result{profile, e_linked_eh_frame_state::missing_section,
        {}, {}, {}, {}, 0u};
    if (file.header().shstrndx == 0u)
    {
        result.state = e_linked_eh_frame_state::unavailable_names;
        return result;
    }

    const auto budget = std::min(limits.work, s_linked_eh_frame_limits::max_work);
    const auto charge = [&](std::size_t amount)
    {
        if (amount > budget - result.work_consumed)
        {
            return false;
        }
        result.work_consumed += amount;
        return true;
    };
    c_name_lookup names(std::min(limits.name_work, c_name_lookup::default_work));
    std::optional<std::size_t> selected;
    bool long32 = false;
    bool long64 = false;
    std::vector<std::size_t> executable_sections;
    for (std::size_t i = 0u; i < file.header().shnum; ++i)
    {
        if (!charge(1u))
        {
            return std::unexpected(s_linked_eh_frame_error{e::work_limit, i});
        }
        const auto name = file.section_name_with_lookup(i, names);
        if (!name)
        {
            return std::unexpected(s_linked_eh_frame_error{e::section_name, i, name.error()});
        }
        long32 = long32 || *name == ".gcc_compiled_long32";
        long64 = long64 || *name == ".gcc_compiled_long64";
        if (*name == ".eh_frame")
        {
            if (selected)
            {
                return std::unexpected(s_linked_eh_frame_error{e::duplicate_section, i});
            }
            selected = i;
        }
        const auto section = *file.section(i);
        if ((section.flags & 6u) == 6u && section.size != 0u)
        {
            executable_sections.push_back(i);
        }
    }
    if (!selected)
    {
        return result;
    }
    result.section_index = selected;
    const auto section = *file.section(*selected);
    const auto bytes = file.section_bytes(*selected);
    // Only allocated, uncompressed, nonempty PROGBITS. Linked word
    // mapping requires a whole-word extent; never round the coordinates.
    if (section.type != 1u || (section.flags & 2u) == 0u ||
        (section.flags & 0x800u) != 0u || !bytes || bytes->empty())
    {
        return std::unexpected(s_linked_eh_frame_error{e::invalid_section, selected});
    }
    for (std::size_t i = 0u; i < file.header().shnum; ++i)
    {
        if (!charge(1u))
        {
            return std::unexpected(s_linked_eh_frame_error{e::work_limit, i});
        }
        const auto candidate = *file.section(i);
        if ((candidate.type == sht_rel || candidate.type == sht_rela) &&
            candidate.info == *selected && candidate.size != 0u)
        {
            return std::unexpected(s_linked_eh_frame_error{e::targeted_relocation, i});
        }
    }
    if (!charge(file.header().phnum))
    {
        return std::unexpected(s_linked_eh_frame_error{e::work_limit, selected});
    }
    const auto mapped = analysis::map_file_backed_words(file, section.addr, section.size);
    if (!mapped)
    {
        return std::unexpected(s_linked_eh_frame_error{e::section_mapping, selected, {}, mapped.error()});
    }
    if (mapped->file_offset != section.offset)
    {
        return std::unexpected(s_linked_eh_frame_error{e::offset_mismatch, selected});
    }
    result.program_index = mapped->program_index;
    // ELF32 EABI64 may use either ILP32 or LP64. Only the unambiguous
    // compiler marker establishes native 32-bit pointer width here.
    const auto pointer_width = profile.profile == e_r5900_profile::abi2_executable ||
        (long32 && !long64) ? e_eh_pointer_width::known_32 :
        e_eh_pointer_width::not_established_32;
    auto frame = observe_eh_frame(*bytes, section.addr, section.offset, limits.frame, pointer_width);
    if (!frame)
    {
        return std::unexpected(s_linked_eh_frame_error{e::frame_parse, selected, {}, {}, frame.error()});
    }
    result.state = e_linked_eh_frame_state::observed;
    result.frame = std::move(*frame);

    // Resolve section observations once, retaining even sections that
    // cannot be uniquely mapped. Their hints cannot establish code content.
    std::vector<s_r5900_section_observation> code_sections;
    if (!result.frame->fdes.empty())
    {
        for (const auto index : executable_sections)
        {
            if (!charge(std::size_t{file.header().phnum} + 1u))
            {
                return std::unexpected(s_linked_eh_frame_error{e::work_limit, index});
            }
            const auto observed = observe_r5900_section(file, index, names);
            if (!observed)
            {
                return std::unexpected(s_linked_eh_frame_error{e::section_name, index, observed.error()});
            }
            code_sections.push_back(*observed);
        }
    }
    result.mappings.reserve(result.frame->fdes.size());
    for (std::size_t i = 0u; i < result.frame->fdes.size(); ++i)
    {
        if (!charge(std::size_t{file.header().phnum} + code_sections.size() + 1u))
        {
            return std::unexpected(s_linked_eh_frame_error{e::work_limit, selected});
        }
        const auto& fde = result.frame->fdes[i];
        s_frame_range_mapping row{i};
        // The raw reader disallows zero starts, and bounds the exclusive
        // end at 2^32, so the nonzero length fits uint32_t.
        const auto extent = static_cast<std::uint32_t>(fde.end - fde.start);
        const auto code = analysis::map_executable(file, fde.start, extent);
        if (code)
        {
            row.program_index = code->program_index;
            row.file_offset = code->file_offset;
        }
        else
        {
            row.mapping_error = code.error();
        }

        const s_r5900_section_observation* overlap = nullptr;
        bool multiple = false;
        for (const auto& entry : code_sections)
        {
            const auto begin = std::uint64_t{entry.section.addr};
            const auto end = begin + entry.section.size;
            if (begin < fde.end && fde.start < end)
            {
                if (overlap)
                {
                    multiple = true;
                    break;
                }
                overlap = &entry;
            }
        }
        if (multiple)
        {
            row.section_scope = e_frame_section_scope::multiple_overlaps;
        }
        else if (overlap)
        {
            row.section_index = overlap->section_index;
            const auto begin = std::uint64_t{overlap->section.addr};
            const auto end = begin + overlap->section.size;
            if (fde.start < begin || fde.end > end)
            {
                row.section_scope = e_frame_section_scope::partial_overlap;
            }
            else if (overlap->hint == e_r5900_section_hint::dvp_overlay ||
                     overlap->hint == e_r5900_section_hint::dvp_table)
            {
                row.section_scope = e_frame_section_scope::dvp_hint;
            }
            else if (!code || overlap->mapping != e_r5900_section_mapping::mapped ||
                     overlap->program_index != row.program_index ||
                     *overlap->mapped_offset + (fde.start - begin) != *row.file_offset)
            {
                row.section_scope = e_frame_section_scope::unverified_section;
            }
            else if (overlap->hint == e_r5900_section_hint::ee_text_name)
            {
                row.section_scope = e_frame_section_scope::ee_text_hint;
            }
            else if (overlap->hint == e_r5900_section_hint::vu_text_name)
            {
                row.section_scope = e_frame_section_scope::vu_text_hint;
            }
            else
            {
                row.section_scope = e_frame_section_scope::other_executable_section;
            }
        }
        result.mappings.push_back(row);
    }
    return result;
}
}
