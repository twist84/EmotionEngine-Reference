#pragma once

#include <ee_reference/elf.hpp>

#include <vector>
#include <set>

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

enum class e_extended_half_status
{
    unresolved, adjacent, consecutive_high_run, rejected_high_run, orphan_initial_low,
    orphan_prior_high, orphan_ambiguous_high, orphan_unknown_high
};

constexpr std::string_view extended_half_name(e_extended_half_status status)
{
    switch (status)
    {
    case e_extended_half_status::unresolved: return "unresolved";
    case e_extended_half_status::adjacent: return "adjacent";
    case e_extended_half_status::consecutive_high_run: return "consecutive_high_run";
    case e_extended_half_status::rejected_high_run: return "rejected_high_run";
    case e_extended_half_status::orphan_initial_low: return "orphan_initial_low";
    case e_extended_half_status::orphan_prior_high: return "orphan_prior_high";
    case e_extended_half_status::orphan_ambiguous_high: return "orphan_ambiguous_high";
    case e_extended_half_status::orphan_unknown_high: return "orphan_unknown_high";
    }
    return "unknown";
}

struct s_extended_half
{
    e_extended_half_status status = e_extended_half_status::unresolved;
    std::vector<std::size_t> high_indices;
    std::optional<std::size_t> low_index;
    std::optional<std::uint32_t> ahl;
    std::optional<std::int32_t> signed_low;
};

struct s_extended_half_report
{
    s_mips_half_report strict;
    std::vector<s_extended_half> extended;
    std::size_t repeated_runs = 0, repeated_highs = 0, rejected_runs = 0;
};

// The low field of S + AHL is independent of AHL's high half.
constexpr std::uint32_t project_mips_low(std::uint32_t word, std::uint32_t symbol_term)
{
    return (word & 0xffff0000u) | ((word + symbol_term) & 0xffffu);
}

// Preserve strict records unchanged. Historical GNU consecutive-high
// extension (bfd/elf32-mips.c:5341-5363), narrowed to distinct sites,
// same symbol and valid ordinary fields. No arbitrary intervening
// relocation matching, cross-section carry or inferred symbol value.
// Orphan candidates use only contiguous same-symbol context.
inline std::expected<s_extended_half_report, e_half_error> observe_extended_mips_halves(
    const c_file& file, std::size_t max_entries = 1000000)
{
    auto strict = observe_mips_halves(file, max_entries);
    if (!strict)
    {
        return std::unexpected(strict.error());
    }
    s_extended_half_report result{std::move(*strict), {}, 0, 0, 0};
    const auto& rows = result.strict.records;
    result.extended.resize(rows.size());
    std::vector<std::size_t> prior_highs;
    std::set<std::uint32_t> prior_sites;
    std::uint32_t prior_symbol = 0u;
    bool has_prior_symbol = false;
    bool initial_low = false;
    for (std::size_t i = 0; i < rows.size();)
    {
        const auto& row = rows[i];
        if (i == 0 || rows[i - 1u].relocation_section != row.relocation_section ||
            rows[i - 1u].relocation_index + 1u != row.relocation_index)
        {
            prior_highs.clear();
            prior_sites.clear();
            has_prior_symbol = false;
            initial_low = row.relocation_index == 0;
        }
        if (row.relocation.type == 5u)
        {
            auto end = i + 1u;
            for (; end < rows.size() && rows[end].relocation_section == row.relocation_section &&
                rows[end].relocation_index == row.relocation_index + (end - i) &&
                rows[end].relocation.type == 5u; ++end)
            {
            }
            const bool has_low = end < rows.size() &&
                rows[end].relocation_section == row.relocation_section &&
                rows[end].relocation_index == row.relocation_index + (end - i) &&
                rows[end].relocation.type == 6u;
            prior_highs.clear();
            prior_sites.clear();
            has_prior_symbol = false;
            initial_low = false;
            if (!has_low)
            {
                i = end;
                continue;
            }
            const auto& low = rows[end];
            std::set<std::uint32_t> sites{low.relocation.offset};
            bool valid = low.word.has_value() &&
                low.association != e_half_association::special_gp_disp;
            for (auto j = i; j < end; ++j)
            {
                valid = valid && rows[j].word.has_value() &&
                    rows[j].association != e_half_association::special_gp_disp &&
                    rows[j].relocation.symbol_field == low.relocation.symbol_field &&
                    sites.insert(rows[j].relocation.offset).second;
            }
            if (valid)
            {
                const bool repeated = end - i > 1u;
                const auto status = repeated ? e_extended_half_status::consecutive_high_run :
                    e_extended_half_status::adjacent;
                auto& low_extra = result.extended[end];
                low_extra.status = status;
                std::optional<std::uint32_t> common;
                bool equal = true;
                for (auto j = i; j < end; ++j)
                {
                    auto& high_extra = result.extended[j];
                    high_extra.status = status;
                    high_extra.low_index = low.relocation_index;
                    high_extra.ahl = compose_mips_ahl(*rows[j].word, *low.word);
                    low_extra.high_indices.push_back(rows[j].relocation_index);
                    prior_highs.push_back(j);
                    if (!common)
                    {
                        common = high_extra.ahl;
                    }
                    else
                    {
                        equal = equal && common == high_extra.ahl;
                    }
                }
                if (equal)
                {
                    low_extra.ahl = common;
                }
                prior_symbol = low.relocation.symbol_field;
                has_prior_symbol = true;
                prior_sites = std::move(sites);
                if (repeated)
                {
                    ++result.repeated_runs;
                    result.repeated_highs += end - i;
                }
            }
            else
            {
                ++result.rejected_runs;
                for (auto j = i; j <= end; ++j)
                {
                    result.extended[j].status = e_extended_half_status::rejected_high_run;
                }
            }
            i = end + 1u;
            continue;
        }
        auto& extra = result.extended[i];
        if (row.word && row.association == e_half_association::orphan_lo)
        {
            if (!prior_sites.insert(row.relocation.offset).second)
            {
                extra.status = e_extended_half_status::orphan_unknown_high;
                prior_highs.clear();
                prior_sites.clear();
                has_prior_symbol = false;
                initial_low = false;
            }
            else if (initial_low && (!has_prior_symbol || prior_symbol == row.relocation.symbol_field))
            {
                extra.status = e_extended_half_status::orphan_initial_low;
                extra.ahl = compose_mips_ahl(0, *row.word);
                prior_symbol = row.relocation.symbol_field;
                has_prior_symbol = true;
            }
            else if (has_prior_symbol && prior_symbol == row.relocation.symbol_field && !prior_highs.empty())
            {
                // All high fields in a run must agree before assigning
                // a full AHL. Retain ambiguity without expanding a
                // high-run by orphan-low Cartesian product.
                const auto first = *rows[prior_highs.front()].word & 0xffffu;
                const auto last = *rows[prior_highs.back()].word & 0xffffu;
                // The paired low already records equality of every AHL.
                const auto& paired = result.extended[prior_highs.back() + 1u];
                if (first == last && paired.ahl)
                {
                    extra.status = e_extended_half_status::orphan_prior_high;
                    extra.ahl = compose_mips_ahl(first, *row.word);
                    extra.high_indices.push_back(rows[prior_highs.back()].relocation_index);
                }
                else
                {
                    extra.status = e_extended_half_status::orphan_ambiguous_high;
                }
            }
            else
            {
                extra.status = e_extended_half_status::orphan_unknown_high;
                prior_highs.clear();
                prior_sites.clear();
                has_prior_symbol = false;
                initial_low = false;
            }
        }
        else
        {
            prior_highs.clear();
            prior_sites.clear();
            has_prior_symbol = false;
            initial_low = false;
        }
        ++i;
    }
    for (std::size_t i = 0; i < rows.size(); ++i)
    {
        if (rows[i].relocation.type == 6u && rows[i].word &&
            rows[i].association != e_half_association::special_gp_disp)
        {
            const auto low = *rows[i].word & 0xffffu;
            result.extended[i].signed_low = static_cast<std::int32_t>(low) -
                (low >= 0x8000u ? 65536 : 0);
        }
    }
    return result;
}
}
