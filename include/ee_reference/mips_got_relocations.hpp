#pragma once

#include <ee_reference/mips_field_relocations.hpp>

namespace ee_reference::elf
{
struct s_local_got_projection
{
    std::uint32_t ahl, destination, required_page, got_delta, got_word, lo_word;
    bool slot_aligned, delta_fits_signed16, page_matches;
};

// The final destination, slot address and slot contents are caller
// observations. AHL is preserved separately: do not infer placement
// from the original object. Page arithmetic follows the historical
// carry-adjusted hipage model with a signed low-half consumer.
constexpr s_local_got_projection project_mips_local_got(std::uint32_t got_word,
    std::uint32_t lo_word, std::uint32_t destination, std::uint32_t gp,
    std::uint32_t slot_address, std::uint32_t slot_value)
{
    const auto page = (destination + 0x8000u) & 0xffff0000u;
    const auto delta = slot_address - gp;
    return {compose_mips_ahl(got_word, lo_word), destination, page, delta,
        (got_word & 0xffff0000u) | (delta & 0xffffu),
        (lo_word & 0xffff0000u) | (destination & 0xffffu),
        slot_address % 4u == 0, mips_fits_signed16(delta), slot_value == page};
}

struct s_local_got_pair
{
    std::size_t relocation_section, got_index, lo_index, target_section, symbol_table;
    std::uint32_t symbol_index, symbol_section, got_offset, lo_offset, got_word, lo_word;
    s_local_got_projection projection;
};

// Explicitly selected ordinary REL pair. No GOT allocation, placement
// inference or symbol resolution. Limit all relocation sites examined in
// the target section, including other REL/RELA sections.
inline std::expected<s_local_got_pair, e_half_error> observe_local_got_pair(
    const c_file& file, std::size_t section_index, std::size_t index,
    std::uint32_t destination, std::uint32_t gp, std::uint32_t slot_address,
    std::uint32_t slot_value, std::size_t max_entries = 1000000)
{
    if (file.header().kind() != e_file_kind::relocatable)
    {
        return std::unexpected(e_half_error::unsupported_file);
    }
    const auto section = file.section(section_index);
    if (!section || section->type != sht_rel || section->info == 0)
    {
        return std::unexpected(e_half_error::malformed);
    }
    const auto count = file.relocation_count(section_index);
    if (!count || index >= *count || *count - index < 2u)
    {
        return std::unexpected(e_half_error::malformed);
    }
    const auto got = file.relocation(section_index, index);
    const auto lo = file.relocation(section_index, index + 1u);
    if (!got || !lo || got->type != 9u || lo->type != 6u ||
        got->symbol_field != lo->symbol_field || got->offset == lo->offset)
    {
        return std::unexpected(e_half_error::malformed);
    }
    const auto symbol = file.symbol(section->link, got->symbol_field);
    const auto target = file.section(section->info);
    const auto bytes = file.section_bytes(section->info);
    if (!symbol || symbol->info != 3u || symbol->shndx == 0 ||
        symbol->shndx >= file.header().shnum || symbol->name == "_gp_disp" ||
        !target || target->type != 1u || !bytes ||
        got->offset % 4u != 0 || lo->offset % 4u != 0 ||
        !detail::fits(*bytes, got->offset, 4) || !detail::fits(*bytes, lo->offset, 4))
    {
        return std::unexpected(e_half_error::malformed);
    }
    std::size_t examined = 0;
    for (std::size_t s = 0; s < file.header().shnum; ++s)
    {
        const auto other = *file.section(s);
        if (other.info != section->info || (other.type != sht_rel && other.type != sht_rela))
        {
            continue;
        }
        const auto entries = file.relocation_count(s);
        if (!entries)
        {
            return std::unexpected(e_half_error::malformed);
        }
        if (*entries > max_entries - examined)
        {
            return std::unexpected(e_half_error::work_limit);
        }
        examined += *entries;
        for (std::size_t j = 0; j < *entries; ++j)
        {
            if (s == section_index && (j == index || j == index + 1u))
            {
                continue;
            }
            const auto rel = file.relocation(s, j);
            if (!rel)
            {
                return std::unexpected(e_half_error::malformed);
            }
            if (rel->type != 0u &&
                (rel->offset == got->offset || rel->offset == lo->offset))
            {
                return std::unexpected(e_half_error::malformed);
            }
        }
    }
    const auto got_word = detail::u32(*bytes, got->offset);
    const auto lo_word = detail::u32(*bytes, lo->offset);
    return s_local_got_pair{section_index, index, index + 1u, section->info, section->link,
        got->symbol_field, symbol->shndx, got->offset, lo->offset, got_word, lo_word,
        project_mips_local_got(got_word, lo_word, destination, gp, slot_address, slot_value)};
}
}
