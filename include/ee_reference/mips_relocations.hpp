#pragma once

#include <ee_reference/elf.hpp>

#include <vector>

namespace ee_reference::elf
{
// MIPS ABI supplement, printed pp. 4-17--4-19. The caller supplies S,
// not an inferred symbol address. This is the ordinary non-_gp_disp
// field calculation only, never an image write.
constexpr std::uint32_t compose_mips_ahl(std::uint32_t hi_word, std::uint32_t lo_word)
{
    const auto low = lo_word & 0xffffu;
    return (hi_word << 16u) + low - ((low & 0x8000u) != 0 ? 0x10000u : 0u);
}

struct s_mips_half_projection
{
    std::uint32_t ahl, value, hi_word, lo_word;
};

constexpr s_mips_half_projection project_mips_halves(std::uint32_t hi_word,
    std::uint32_t lo_word, std::uint32_t symbol_term)
{
    const auto ahl = compose_mips_ahl(hi_word, lo_word);
    const auto value = ahl + symbol_term;
    const auto high = static_cast<std::uint16_t>((std::uint64_t{value} + 0x8000u) >> 16u);
    return {ahl, value, (hi_word & 0xffff0000u) | high,
        (lo_word & 0xffff0000u) | (value & 0xffffu)};
}

enum class e_half_association
{
    adjacent_pair, unmatched_hi, orphan_lo, invalid_site, special_gp_disp
};

constexpr std::string_view half_association_name(e_half_association status)
{
    switch (status)
    {
    case e_half_association::adjacent_pair: return "adjacent_pair";
    case e_half_association::unmatched_hi: return "unmatched_hi";
    case e_half_association::orphan_lo: return "orphan_lo";
    case e_half_association::invalid_site: return "invalid_site";
    case e_half_association::special_gp_disp: return "special_gp_disp";
    }
    return "unknown";
}

struct s_mips_half_record
{
    std::size_t relocation_section, relocation_index, target_section, symbol_table;
    s_relocation relocation;
    std::optional<std::uint64_t> file_offset;
    std::optional<std::uint32_t> word;
    e_half_association association;
    std::optional<std::size_t> partner_index;
    std::optional<std::uint32_t> ahl;
};

struct s_mips_half_report
{
    std::vector<s_mips_half_record> records;
    std::size_t examined = 0, rela_skipped = 0, pairs = 0;
};

enum class e_half_error { unsupported_file, malformed, work_limit };

// Only ET_REL ordinary REL streams with explicit section-relative sites.
// Restrict association to adjacent HI16/LO16 records for the same symbol,
// in the same relocation section. Nonadjacent, repeated-high and orphan
// conventions remain visible but unresolved. Never read ET_EXEC words as
// original addends. No opcode, symbol resolution or linker claim.
inline std::expected<s_mips_half_report, e_half_error> observe_mips_halves(
    const c_file& file, std::size_t max_entries = 1000000)
{
    if (file.header().kind() != e_file_kind::relocatable)
    {
        return std::unexpected(e_half_error::unsupported_file);
    }
    s_mips_half_report result;
    for (std::size_t section_index = 0; section_index < file.header().shnum; ++section_index)
    {
        const auto section = *file.section(section_index);
        if (section.type != sht_rel && section.type != sht_rela)
        {
            continue;
        }
        const auto count = file.relocation_count(section_index);
        if (!count || section.info == 0)
        {
            return std::unexpected(e_half_error::malformed);
        }
        if (*count > max_entries - result.examined)
        {
            return std::unexpected(e_half_error::work_limit);
        }
        result.examined += *count;
        if (section.type == sht_rela)
        {
            result.rela_skipped += *count;
            continue;
        }
        const auto target = *file.section(section.info);
        const auto bytes = file.section_bytes(section.info);
        std::optional<std::size_t> previous_hi;
        for (std::size_t index = 0; index < *count; ++index)
        {
            const auto rel = file.relocation(section_index, index);
            if (!rel)
            {
                return std::unexpected(e_half_error::malformed);
            }
            if (rel->type != 5u && rel->type != 6u)
            {
                previous_hi.reset();
                continue;
            }
            const auto symbol = file.symbol(section.link, rel->symbol_field);
            if (!symbol)
            {
                return std::unexpected(e_half_error::malformed);
            }
            s_mips_half_record record{section_index, index, section.info, section.link, *rel,
                {}, {}, rel->type == 5u ? e_half_association::unmatched_hi : e_half_association::orphan_lo,
                {}, {}};
            if (target.type != 1u || !bytes || rel->offset % 4u != 0 ||
                !detail::fits(*bytes, rel->offset, 4))
            {
                record.association = e_half_association::invalid_site;
            }
            else
            {
                record.file_offset = std::uint64_t{target.offset} + rel->offset;
                record.word = detail::u32(*bytes, rel->offset);
                if (symbol->name == "_gp_disp")
                {
                    record.association = e_half_association::special_gp_disp;
                }
            }
            if (record.association == e_half_association::orphan_lo && previous_hi)
            {
                auto& high = result.records[*previous_hi];
                if (high.association == e_half_association::unmatched_hi &&
                    high.relocation_index + 1u == index &&
                    high.relocation.symbol_field == rel->symbol_field &&
                    high.relocation.offset != rel->offset)
                {
                    const auto ahl = compose_mips_ahl(*high.word, *record.word);
                    high.association = record.association = e_half_association::adjacent_pair;
                    high.partner_index = index;
                    record.partner_index = high.relocation_index;
                    high.ahl = record.ahl = ahl;
                    ++result.pairs;
                }
            }
            previous_hi.reset();
            if (record.association == e_half_association::unmatched_hi)
            {
                previous_hi = result.records.size();
            }
            result.records.push_back(record);
        }
    }
    return result;
}
}
