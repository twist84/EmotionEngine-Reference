#pragma once

#include <ee_reference/reference.hpp>

namespace ee_reference
{
struct s_writeback
{
    std::string_view name;
    std::string_view destination;
    unsigned source_result_bits;
    unsigned write_bits;
    unsigned preserve_upper_bits;
    std::string_view extension;
    bool conditional;
    std::string_view notes;
};

struct s_lane_source
{
    std::string_view source;
    unsigned lane;
};

struct s_mmi_lanes
{
    std::string_view name;
    unsigned lane_bits;
    unsigned lanes;
    std::string_view operation;
    std::size_t source_offset;
    std::size_t source_count;
    int shift_count_mask; // -1 means unspecified
    std::string_view true_result;
    std::string_view false_result;
    std::string_view low_half;
    std::string_view high_half;
};

enum class e_register_bank { cop0, vu_control };

struct s_register
{
    e_register_bank bank;
    unsigned index;
    std::string_view name;
    unsigned width; // 0 means not established
    std::string_view classification;
};

struct s_mmio
{
    std::string_view name;
    std::uint32_t address;
};

struct s_register_field
{
    std::string_view name;
    unsigned lsb;
    unsigned width;
};

struct s_register_layout
{
    std::string_view source; // relative to data/
    std::string_view name;
    unsigned width;
    std::size_t field_offset;
    std::size_t field_count;
    std::string_view notes;
};

struct s_u128
{
    std::uint64_t low;
    std::uint64_t high;
};

enum class e_signedness { unspecified, signed_value, unsigned_value };

struct s_lane_list
{
    unsigned values[8];
    unsigned count;
};

struct s_bank_list
{
    std::string_view values[4];
    unsigned count;
};

struct s_accumulator_layout
{
    unsigned sa;
    std::string_view name;
    std::string_view operation;
};

struct s_hilo
{
    std::string_view name;
    std::string_view operation;
    e_signedness signedness;
    s_lane_list input_word_lanes;
    s_lane_list input_halfword_lanes;
    s_lane_list dividend_word_lanes;
    s_lane_list divisor_lanes;
    unsigned divisor_bits;
    unsigned accumulator_bits;
    unsigned accumulator_word_bits;
    std::string_view accumulator_word_extension;
    unsigned rd_bits;
    std::optional<bool> rd_suppressed_when_zero;
    s_bank_list bank_pairs; // consecutive low/high pairs
    s_bank_list bank_order;
    std::string_view rd_word_source;
    std::string_view quotient;
    std::string_view remainder;
    std::string_view bank_write;
    std::string_view register_name;
    int sa; // -1 means unspecified
    std::optional<bool> preserve_high_word;
    std::optional<bool> review_required;
    unsigned recorded_vectors;
    std::size_t layout_offset;
    std::size_t layout_count;
};

namespace detail
{
#include "detail/metadata.inc"
}

constexpr std::span<const s_hilo> all_hilo()
{
    return detail::hilo;
}

constexpr std::span<const s_accumulator_layout> accumulator_layouts(const s_hilo& record)
{
    const std::span<const s_accumulator_layout> all = detail::accumulator_layouts;
    if (record.layout_offset > all.size() || record.layout_count > all.size() - record.layout_offset)
    {
        return {};
    }
    return all.subspan(record.layout_offset, record.layout_count);
}

constexpr std::span<const s_writeback> all_writebacks()
{
    return detail::writebacks;
}

constexpr std::span<const s_mmi_lanes> all_mmi_lanes()
{
    return detail::mmi_lanes;
}

constexpr std::span<const s_register> all_registers()
{
    return detail::registers;
}

constexpr std::span<const s_mmio> all_mmio()
{
    return detail::mmio;
}

constexpr std::span<const s_register_layout> all_register_layouts()
{
    return detail::layouts;
}

template<typename t_record>
constexpr const t_record* find_named(std::span<const t_record> records, std::string_view name)
{
    for (const auto& record : records)
    {
        if (record.name == name)
        {
            return &record;
        }
    }
    return nullptr;
}

constexpr const s_hilo* find_hilo(const s_instruction& instruction)
{
    return instruction.domain == e_domain::r5900
        ? find_named(all_hilo(), instruction.name) : nullptr;
}

constexpr const s_writeback* find_writeback(const s_instruction& instruction)
{
    return instruction.domain == e_domain::r5900
        ? find_named(all_writebacks(), instruction.name) : nullptr;
}

constexpr const s_mmi_lanes* find_mmi_lanes(const s_instruction& instruction)
{
    return instruction.domain == e_domain::r5900
        ? find_named(all_mmi_lanes(), instruction.name) : nullptr;
}

constexpr std::span<const s_lane_source> lane_sources(const s_mmi_lanes& record)
{
    const std::span<const s_lane_source> all = detail::lane_sources;
    if (record.source_offset > all.size() || record.source_count > all.size() - record.source_offset)
    {
        return {};
    }
    return all.subspan(record.source_offset, record.source_count);
}

constexpr const s_register* find_register(e_register_bank bank, unsigned index)
{
    for (const auto& record : all_registers())
    {
        if (record.bank == bank && record.index == index)
        {
            return &record;
        }
    }
    return nullptr;
}

constexpr const s_mmio* find_mmio(std::uint32_t address)
{
    for (const auto& record : all_mmio())
    {
        if (record.address == address)
        {
            return &record;
        }
    }
    return nullptr;
}

constexpr const s_register_layout* find_register_layout(std::string_view source, std::string_view name)
{
    for (const auto& record : all_register_layouts())
    {
        if (record.source == source && record.name == name)
        {
            return &record;
        }
    }
    return nullptr;
}

constexpr std::span<const s_register_field> register_fields(const s_register_layout& record)
{
    const std::span<const s_register_field> all = detail::fields;
    if (record.field_offset > all.size() || record.field_count > all.size() - record.field_offset)
    {
        return {};
    }
    return all.subspan(record.field_offset, record.field_count);
}

// Bit numbering is independent of host byte order and compiler bitfield layout.
constexpr std::optional<std::uint64_t> extract_register_field(s_u128 value, s_register_field field)
{
    if (field.lsb >= 128 || field.width == 0 || field.width > 64 ||
        field.width > 128 - field.lsb)
    {
        return std::nullopt;
    }
    std::uint64_t result = 0;
    if (field.lsb >= 64)
    {
        result = value.high >> (field.lsb - 64);
    }
    else
    {
        result = value.low >> field.lsb;
        if (field.lsb != 0 && field.width > 64 - field.lsb)
        {
            result |= value.high << (64 - field.lsb);
        }
    }
    const auto mask = field.width == 64 ? ~std::uint64_t{0} : (std::uint64_t{1} << field.width) - 1;
    return result & mask;
}
}
