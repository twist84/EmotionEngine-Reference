#pragma once

#include <ee_reference/elf.hpp>
#include <ee_reference/primary_constraints.hpp>

#include <string>
#include <vector>

namespace ee_reference::analysis
{
// An explicit section-relative range, not a discovered function boundary.
// Relocation shape ignores target identity and addends, never infers that
// two functions are semantically equivalent or have common ownership.
enum class e_fingerprint_error
{
    unsupported_file, invalid_range, work_limit, malformed_relocation,
    unsupported_relocation, conflicting_relocation
};

struct s_fingerprint_relocation
{
    std::size_t section, index, symbol_table;
    elf::s_relocation record;
    std::string symbol_name;
    std::uint32_t symbol_value;
    std::uint16_t symbol_section;
    std::uint8_t symbol_info, symbol_other;
};

struct s_fingerprint_word
{
    std::uint32_t raw, normalized, mask;
    std::optional<s_fingerprint_relocation> relocation;
};

struct s_function_fingerprint
{
    std::size_t section;
    std::uint32_t offset, size;
    std::uint64_t raw_hash, shape_hash;
    std::vector<s_fingerprint_word> words;
};

// Narrow instruction fields only. Whole-word, halfword-storage, GOT/GP,
// Sony and compound relocations are deliberately unsupported here.
// No arithmetic is applied and REL addends are not resolved.
constexpr std::optional<std::uint32_t> fingerprint_relocation_mask(unsigned type,
    std::uint32_t word)
{
    const auto decoded = decode_ee(word);
    const auto* ins = decoded.instruction;
    if (!ins || ins->domain != e_domain::r5900 ||
        specified_encoding_fields(*ins,word) != e_spec_constraint::matches)
    {
        return {};
    }
    const auto name = ins->name;
    if (type == 4u && (name == "j" || name == "jal"))
    {
        return 0x03ffffffu;
    }
    if (type == 5u && name == "lui")
    {
        return 0xffffu;
    }
    if (type == 6u && (name == "addiu" || name == "daddiu" || name == "ori" ||
        name == "lw" || name == "sw" || name == "ld" || name == "sd" ||
        name == "lq" || name == "sq"))
    {
        return 0xffffu;
    }
    if (type == 10u && (name == "beq" || name == "bne" || name == "blez" ||
        name == "bgtz" || name == "beql" || name == "bnel" ||
        name == "blezl" || name == "bgtzl" || name == "bltz" || name == "bgez" ||
        name == "bltzl" || name == "bgezl"))
    {
        return 0xffffu;
    }
    return {};
}

// Stable FNV-1a over explicit little-endian uint32 fields, not native
// object representation. A hash is an index hint only; compare words.
constexpr void fingerprint_mix(std::uint64_t& hash, std::uint32_t value)
{
    for (unsigned i = 0u; i < 4u; ++i)
    {
        hash ^= (value >> (i * 8u)) & 255u;
        hash *= 1099511628211ULL;
    }
}

inline std::expected<s_function_fingerprint,e_fingerprint_error> fingerprint_function_range(
    const elf::c_file& file, std::size_t section_index, std::uint32_t offset,
    std::uint32_t size, std::size_t max_words = 65536u,
    std::size_t max_relocations = 1000000u, std::size_t max_symbol_bytes = 1048576u)
{
    using e = e_fingerprint_error;
    if (file.header().kind() != elf::e_file_kind::relocatable)
    {
        return std::unexpected(e::unsupported_file);
    }
    const auto section = file.section(section_index);
    const auto bytes = file.section_bytes(section_index);
    if (!section || section->type != 1u || (section->flags & 4u) == 0u ||
        !bytes || size == 0u || (offset | size) % 4u != 0u ||
        !elf::detail::fits(*bytes,offset,size))
    {
        return std::unexpected(e::invalid_range);
    }
    const auto count = size / 4u;
    if (count > max_words)
    {
        return std::unexpected(e::work_limit);
    }
    s_function_fingerprint result{section_index,offset,size,
        14695981039346656037ULL,14695981039346656037ULL,{}};
    result.words.reserve(count);
    for (std::size_t i = 0u; i < count; ++i)
    {
        const auto raw = elf::detail::u32(*bytes,std::size_t{offset} + i * 4u);
        result.words.push_back({raw,raw,0u,{}});
    }
    const auto end = std::uint64_t{offset} + size;
    for (std::size_t i = 1u; i < file.header().shnum; ++i)
    {
        const auto rel_section = *file.section(i);
        if (rel_section.type != elf::sht_rel && rel_section.type != elf::sht_rela)
        {
            continue;
        }
        // In ET_REL a relocation section must explicitly name its target.
        if (rel_section.info == 0u || rel_section.info >= file.header().shnum)
        {
            return std::unexpected(e::malformed_relocation);
        }
        if (rel_section.info != section_index)
        {
            continue;
        }
        const auto entries = file.relocation_count(i);
        if (!entries)
        {
            return std::unexpected(e::malformed_relocation);
        }
        if (*entries > max_relocations)
        {
            return std::unexpected(e::work_limit);
        }
        max_relocations -= *entries;
        for (std::size_t j = 0u; j < *entries; ++j)
        {
            const auto rel = file.relocation(i,j);
            if (!rel || rel->domain != elf::e_relocation_domain::ordinary_elf)
            {
                return std::unexpected(e::malformed_relocation);
            }
            if (rel->type == 0u)
            {
                continue; // R_MIPS_NONE does not change storage.
            }
            if (rel->offset >= bytes->size())
            {
                return std::unexpected(e::malformed_relocation);
            }
            // Unknown storage widths are not guessed. A record starting
            // after the range cannot affect it in this forward-field model;
            // any unsupported record before its end blocks normalization.
            if (rel->offset >= end)
            {
                continue;
            }
            if (rel->type != 4u && rel->type != 5u && rel->type != 6u && rel->type != 10u)
            {
                return std::unexpected(e::unsupported_relocation);
            }
            if (rel->offset % 4u != 0u || std::uint64_t{rel->offset} + 4u > bytes->size())
            {
                return std::unexpected(e::malformed_relocation);
            }
            if (std::uint64_t{rel->offset} + 4u <= offset)
            {
                continue;
            }
            if (rel->offset < offset || std::uint64_t{rel->offset} + 4u > end)
            {
                return std::unexpected(e::malformed_relocation);
            }
            auto& word = result.words[(rel->offset - offset) / 4u];
            if (word.relocation)
            {
                return std::unexpected(e::conflicting_relocation);
            }
            const auto mask = fingerprint_relocation_mask(rel->type,word.raw);
            if (!mask)
            {
                return std::unexpected(e::unsupported_relocation);
            }
            const auto symbol = file.symbol(rel_section.link,rel->symbol_field);
            if (!symbol)
            {
                return std::unexpected(e::malformed_relocation);
            }
            if (symbol->name.size() > max_symbol_bytes)
            {
                return std::unexpected(e::work_limit);
            }
            max_symbol_bytes -= symbol->name.size();
            word.mask = *mask;
            word.normalized = word.raw & ~*mask;
            word.relocation = s_fingerprint_relocation{i,j,rel_section.link,*rel,
                std::string(symbol->name),symbol->value,symbol->shndx,symbol->info,symbol->other};
        }
    }
    fingerprint_mix(result.raw_hash,count);
    fingerprint_mix(result.shape_hash,count);
    for (const auto& word : result.words)
    {
        fingerprint_mix(result.raw_hash,word.raw);
        fingerprint_mix(result.shape_hash,word.normalized);
        fingerprint_mix(result.shape_hash,word.mask);
        fingerprint_mix(result.shape_hash,word.relocation ? word.relocation->record.type : 0u);
    }
    return result;
}

struct s_fingerprint_comparison
{
    bool same_raw_words, same_relocation_shape;
};

inline s_fingerprint_comparison compare_function_fingerprints(
    const s_function_fingerprint& a, const s_function_fingerprint& b)
{
    s_fingerprint_comparison result{a.words.size() == b.words.size(),a.words.size() == b.words.size()};
    if (result.same_raw_words)
    {
        for (std::size_t i = 0u; i < a.words.size(); ++i)
        {
            const auto& x = a.words[i];
            const auto& y = b.words[i];
            result.same_raw_words = result.same_raw_words && x.raw == y.raw;
            result.same_relocation_shape = result.same_relocation_shape &&
                x.normalized == y.normalized && x.mask == y.mask &&
                (x.relocation ? x.relocation->record.type : 0u) ==
                (y.relocation ? y.relocation->record.type : 0u);
        }
    }
    return result;
}
}
