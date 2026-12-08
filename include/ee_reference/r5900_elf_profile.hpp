#pragma once

#include <ee_reference/discovery.hpp>
#include <ee_reference/dvp.hpp>

namespace ee_reference::elf
{
enum class e_r5900_profile { other, eabi64_executable, abi2_executable };

struct s_r5900_header_observation
{
    std::uint32_t raw_flags, isa_field, machine_field, abi_field, link_flags, remaining_flags;
    bool abi2, r5900_machine;
    e_r5900_profile profile;
};

// A declaration observation over an already parsed ELF32 header.
// The narrow profile is a peer qualification, not architectural legality.
constexpr s_r5900_header_observation observe_r5900_header(const s_header& header)
{
    constexpr std::uint32_t isa_mask = 0xf0000000u;
    constexpr std::uint32_t machine_mask = 0x00ff0000u;
    constexpr std::uint32_t abi_mask = 0x0000f000u;
    constexpr std::uint32_t abi2_flag = 0x20u;
    constexpr std::uint32_t link_mask = 7u;
    constexpr auto known = isa_mask | machine_mask | abi_mask | abi2_flag | link_mask;

    s_r5900_header_observation result{
        header.flags, header.flags & isa_mask, header.flags & machine_mask,
        header.flags & abi_mask, header.flags & link_mask, header.flags & ~known,
        (header.flags & abi2_flag) != 0u, header.machine == 8u && header.r5900_flag(),
        e_r5900_profile::other};

    if (result.r5900_machine && header.kind() == e_file_kind::executable &&
        result.isa_field == 0x20000000u && result.remaining_flags == 0u)
    {
        if (result.abi_field == 0x4000u && !result.abi2)
        {
            result.profile = e_r5900_profile::eabi64_executable;
        }
        else if (result.abi_field == 0u && result.abi2)
        {
            result.profile = e_r5900_profile::abi2_executable;
        }
    }
    return result;
}

enum class e_r5900_section_hint { unspecified, ee_text_name, vu_text_name, dvp_overlay, dvp_table };
enum class e_r5900_section_mapping { not_examined, mapped, mapping_rejected, offset_mismatch };

struct s_r5900_section_observation
{
    std::size_t section_index;
    s_section section;
    std::string_view name;
    e_r5900_section_hint hint;
    bool allocated, executable, writable, file_backed;
    e_r5900_section_mapping mapping;
    std::optional<analysis::e_mapping_error> mapping_error;
    std::optional<std::size_t> program_index;
    std::optional<std::uint64_t> mapped_offset;
};

// Caller supplies the shared name-work budget when observing multiple
// sections. This performs at most one existing bounded PT_LOAD scan.
// Names and flags are independent hints, never a CPU instruction verdict.
inline t_result<s_r5900_section_observation> observe_r5900_section(
    const c_file& file, std::size_t index, c_name_lookup& names)
{
    const auto section = file.section(index);
    if (!section)
    {
        return std::unexpected(s_error{e_error::bad_section, index});
    }
    const auto name = file.section_name_with_lookup(index, names);
    if (!name)
    {
        return std::unexpected(name.error());
    }
    s_r5900_section_observation result{
        index, *section, *name, e_r5900_section_hint::unspecified,
        (section->flags & 2u) != 0u, (section->flags & 4u) != 0u,
        (section->flags & 1u) != 0u, file.section_bytes(index).has_value(),
        e_r5900_section_mapping::not_examined, {}, {}, {}};
    if (section->type == sht_dvp_overlay)
    {
        result.hint = e_r5900_section_hint::dvp_overlay;
    }
    else if (section->type == sht_dvp_overlay_table)
    {
        result.hint = e_r5900_section_hint::dvp_table;
    }
    else if (*name == ".vutext")
    {
        result.hint = e_r5900_section_hint::vu_text_name;
    }
    else if (*name == ".text" || *name == ".init" || *name == ".fini" ||
             name->starts_with(".text."))
    {
        result.hint = e_r5900_section_hint::ee_text_name;
    }

    // DVP placement is its own coordinate domain. Do not apply linked EE
    // mapping to typed overlays. Compressed bytes are not instruction bytes.
    if (result.allocated && result.executable && result.file_backed &&
        section->size != 0u && (section->flags & 0x800u) == 0u &&
        result.hint != e_r5900_section_hint::dvp_overlay &&
        result.hint != e_r5900_section_hint::dvp_table)
    {
        const auto mapped = analysis::map_executable(file, section->addr, section->size);
        if (!mapped)
        {
            result.mapping = e_r5900_section_mapping::mapping_rejected;
            result.mapping_error = mapped.error();
        }
        else
        {
            result.program_index = mapped->program_index;
            result.mapped_offset = mapped->file_offset;
            result.mapping = mapped->file_offset == section->offset ?
                e_r5900_section_mapping::mapped : e_r5900_section_mapping::offset_mismatch;
        }
    }
    return result;
}
}
