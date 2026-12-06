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

// Separate historical DVP namespace; do not conflate with ordinary MIPS
// relocation support or mask st_other down to ELF visibility bits.
inline constexpr s_dvp_identifier dvp_relocation_ids[] =
{
    {120, "R_MIPS_DVP_11_PCREL"},
    {121, "R_MIPS_DVP_27_S4"},
    {122, "R_MIPS_DVP_11_S4"},
    {123, "R_MIPS_DVP_U15_S3"},
};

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
inline t_result<std::string_view> resolve_dvp_name(s_dvp_overlay record,
    std::uint32_t strings_address, std::span<const std::uint8_t> strings)
{
    if (strings.size() > 0x100000000ULL - strings_address ||
        record.name_reference < strings_address)
    {
        return std::unexpected(s_error{e_error::bad_name});
    }
    const auto name = detail::string_at(strings, record.name_reference - strings_address);
    if (!name || name->empty())
    {
        return std::unexpected(s_error{e_error::bad_name});
    }
    return *name;
}

inline const s_dvp_identifier* find_dvp_relocation(unsigned id)
{
    for (const auto& record : dvp_relocation_ids)
    {
        if (record.id == id)
        {
            return &record;
        }
    }
    return nullptr;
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
