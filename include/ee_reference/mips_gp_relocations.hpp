#pragma once

#include <ee_reference/mips_relocations.hpp>

namespace ee_reference::elf
{
enum class e_gprel16_model
{
    local_section, external_subtract_gp, external_printed_abi
};

struct s_gprel16_projection
{
    std::uint32_t value, word;
    bool fits_signed16;
};

constexpr std::uint32_t mips_signed_low(std::uint32_t word)
{
    const auto low = word & 0xffffu;
    return low - ((low & 0x8000u) != 0 ? 0x10000u : 0u);
}

// Explicit arithmetic candidates, no default interpretation of the
// contradictory external GPREL16 formula in ABI Figure 4-11.
constexpr s_gprel16_projection project_mips_gprel16(std::uint32_t word,
    std::uint32_t symbol, std::uint32_t gp, std::uint32_t gp0, e_gprel16_model model)
{
    auto value = mips_signed_low(word) + symbol;
    switch (model)
    {
    case e_gprel16_model::local_section:
        value += gp0 - gp;
        break;
    case e_gprel16_model::external_subtract_gp:
        value -= gp;
        break;
    case e_gprel16_model::external_printed_abi:
        value += gp;
        break;
    }
    return {value, (word & 0xffff0000u) | (value & 0xffffu),
        value <= 0x7fffu || value >= 0xffff8000u};
}

constexpr std::uint32_t project_mips_gprel32(std::uint32_t word,
    std::uint32_t symbol, std::uint32_t gp, std::uint32_t gp0)
{
    return word + symbol + gp0 - gp;
}

// ABI _gp_disp: high uses AHL + GP - P_hi, low uses
// AHL + GP - P_lo + 4. Require a contiguous, nonwrapping pair.
// Modular field projection, not a general linker overflow decision.
constexpr std::optional<s_mips_half_projection> project_mips_gp_disp(
    std::uint32_t hi_word, std::uint32_t lo_word, std::uint32_t hi_place,
    std::uint32_t lo_place, std::uint32_t gp)
{
    if (hi_place % 4u != 0 || hi_place > 0xfffffffbu || lo_place != hi_place + 4u)
    {
        return {};
    }
    return project_mips_halves(hi_word, lo_word, gp - hi_place);
}

struct s_gp_disp_pair
{
    std::size_t relocation_section, hi_index, lo_index, symbol_table;
    std::uint32_t symbol_index, hi_offset, lo_offset, hi_place, lo_place;
    std::uint32_t hi_word, lo_word;
    s_mips_half_projection projection;
};

struct s_gp_disp_report
{
    std::vector<s_gp_disp_pair> pairs;
    std::vector<s_mips_half_record> unresolved;
    std::size_t examined = 0;
};

// Explicit caller placement for one target section, not sh_addr or
// inferred GP. Preserve all named but unmatched half records. Refuse
// invalid placement ranges and duplicate relocation sites in that section.
inline std::expected<s_gp_disp_report, e_half_error> observe_gp_disp(
    const c_file& file, std::size_t target_section, std::uint32_t base,
    std::uint32_t gp, std::size_t max_entries = 1000000)
{
    if (file.header().kind() != e_file_kind::relocatable)
    {
        return std::unexpected(e_half_error::unsupported_file);
    }
    const auto target = file.section(target_section);
    if (target_section == 0 || !target || target->type != 1u || base % 4u != 0 ||
        std::uint64_t{base} + target->size > 0x100000000ULL)
    {
        return std::unexpected(e_half_error::malformed);
    }
    const auto strict = observe_mips_halves(file, max_entries);
    if (!strict)
    {
        return std::unexpected(strict.error());
    }
    s_gp_disp_report result;
    result.examined = strict->examined;
    std::set<std::uint32_t> sites, duplicate_sites;
    for (std::size_t s = 0; s < file.header().shnum; ++s)
    {
        const auto section = *file.section(s);
        if (section.info != target_section || (section.type != sht_rel && section.type != sht_rela))
        {
            continue;
        }
        const auto count = file.relocation_count(s);
        if (!count)
        {
            return std::unexpected(e_half_error::malformed);
        }
        for (std::size_t i = 0; i < *count; ++i)
        {
            const auto rel = file.relocation(s, i);
            if (!rel)
            {
                return std::unexpected(e_half_error::malformed);
            }
            if (rel->type != 0u && !sites.insert(rel->offset).second)
            {
                duplicate_sites.insert(rel->offset);
            }
        }
    }
    const auto& records = strict->records;
    for (std::size_t i = 0; i < records.size(); ++i)
    {
        const auto& hi = records[i];
        if (hi.target_section != target_section)
        {
            continue;
        }
        const auto symbol = file.symbol(hi.symbol_table, hi.relocation.symbol_field);
        if (!symbol)
        {
            return std::unexpected(e_half_error::malformed);
        }
        if (symbol->name != "_gp_disp")
        {
            continue;
        }
        if (hi.relocation.type == 5u && hi.word && i + 1u < records.size())
        {
            const auto& lo = records[i + 1u];
            const bool preceding_special_high = i != 0 &&
                records[i - 1u].relocation_section == hi.relocation_section &&
                records[i - 1u].relocation_index + 1u == hi.relocation_index &&
                records[i - 1u].relocation.type == 5u &&
                records[i - 1u].relocation.symbol_field == hi.relocation.symbol_field;
            if (!preceding_special_high && lo.relocation_section == hi.relocation_section &&
                lo.relocation_index == hi.relocation_index + 1u &&
                lo.relocation.type == 6u && lo.word &&
                lo.relocation.symbol_field == hi.relocation.symbol_field &&
                !duplicate_sites.contains(hi.relocation.offset) &&
                !duplicate_sites.contains(lo.relocation.offset))
            {
                const auto hi_place = base + hi.relocation.offset;
                const auto lo_place = base + lo.relocation.offset;
                const auto projection = project_mips_gp_disp(*hi.word, *lo.word, hi_place, lo_place, gp);
                if (projection)
                {
                    result.pairs.push_back({hi.relocation_section, hi.relocation_index,
                        lo.relocation_index, hi.symbol_table, hi.relocation.symbol_field,
                        hi.relocation.offset, lo.relocation.offset, hi_place, lo_place,
                        *hi.word, *lo.word, *projection});
                    ++i;
                    continue;
                }
            }
        }
        result.unresolved.push_back(hi);
    }
    return result;
}
}
