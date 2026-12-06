#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace ee_reference
{
inline constexpr unsigned schema_version = 1;

enum class e_domain { r5900, cop2_macro, vu_upper, vu_lower };
enum class e_operand_kind
{
    unsigned_immediate, signed_immediate, gpr, fpr, vf, vi, control,
    cop0, fcr, vu_control, vf_component
};
enum class e_access
{
    read, write, read_write, conditional_write, masked_write,
    write_xyz, pending_write, partial_write
};

struct s_bits
{
    unsigned lsb;
    unsigned width;
};

struct s_operand
{
    std::string_view name;
    e_operand_kind kind;
    e_access access;
    s_bits first;
    s_bits second;
    s_bits component_bits;
    std::string_view component;
    std::string_view components;
    std::string_view unit;
    std::string_view address_update;
    unsigned width;
    unsigned effective_width;
    int bias;
};

struct s_instruction
{
    e_domain domain;
    std::string_view identity;
    std::string_view name;
    std::uint32_t mask;
    std::uint32_t value;
    std::uint32_t support_zero_mask;
    std::size_t operand_offset;
    std::size_t operand_count;
    bool destination_mask;
    bool review_required;
    std::string_view effect_hints;
};

// Selector matches are source-inspected, not legality or execution claims.
enum class e_selector_status { unknown, recognized, outside_observed_support, literal };
enum class e_support_status { no_observed_rule, matches_observed_rules, outside_observed_rules };

struct s_decoded
{
    std::uint32_t raw;
    const s_instruction* instruction;
    e_selector_status status;
};

struct s_vu_pair
{
    s_decoded upper;
    s_decoded lower;
    std::uint32_t control_bits;
};

namespace detail
{
#include "detail/instructions.inc"
#include "detail/support.inc"
}

constexpr std::string_view instruction_source(e_domain domain)
{
    switch (domain)
    {
    case e_domain::r5900: return "data/isa/r5900-leaves.json";
    case e_domain::cop2_macro: return "data/isa/cop2-macro.json; data/isa/cop2-operands.json";
    case e_domain::vu_upper:
    case e_domain::vu_lower: return "data/isa/vu-micro-leaves.json";
    }
    return {};
}

constexpr std::span<const s_instruction> all_instructions()
{
    return detail::instructions;
}

constexpr std::span<const s_operand> instruction_operands(const s_instruction& instruction)
{
    const std::span<const s_operand> all = detail::operands;
    if (instruction.operand_offset > all.size() ||
        instruction.operand_count > all.size() - instruction.operand_offset)
    {
        return {};
    }
    return all.subspan(instruction.operand_offset, instruction.operand_count);
}

constexpr const s_instruction* find_instruction(std::string_view identity)
{
    for (const auto& instruction : all_instructions())
    {
        if (instruction.identity == identity)
        {
            return &instruction;
        }
    }
    return nullptr;
}

// Reports only the pinned decoder rules, never architectural legality.
constexpr e_support_status observed_support(const s_instruction& instruction, std::uint32_t word)
{
    if (instruction.domain != e_domain::r5900)
    {
        return e_support_status::no_observed_rule;
    }
    return detail::evaluate_support(instruction.name, word);
}

constexpr s_decoded decode(e_domain domain, std::uint32_t word)
{
    for (const auto& instruction : all_instructions())
    {
        if (instruction.domain == domain && (word & instruction.mask) == instruction.value)
        {
            const auto status = observed_support(instruction, word) == e_support_status::outside_observed_rules
                ? e_selector_status::outside_observed_support : e_selector_status::recognized;
            return {word, &instruction, status};
        }
    }
    return {word, nullptr, e_selector_status::unknown};
}

constexpr s_decoded decode_ee(std::uint32_t word)
{
    const auto scalar = decode(e_domain::r5900, word);
    return scalar.instruction != nullptr ? scalar : decode(e_domain::cop2_macro, word);
}

// Arguments follow memory word order. Literal data never enters the lower decoder.
constexpr s_vu_pair decode_vu_pair(std::uint32_t lower, std::uint32_t upper)
{
    return {decode(e_domain::vu_upper, upper),
            (upper & 0x80000000u) != 0
                ? s_decoded{lower, nullptr, e_selector_status::literal}
                : decode(e_domain::vu_lower, lower),
            upper >> 27};
}

constexpr std::uint32_t extract_bits(std::uint32_t word, s_bits field)
{
    if (field.width == 0 || field.lsb >= 32 || field.width > 32 - field.lsb)
    {
        return 0;
    }
    const auto mask = field.width == 32 ? 0xffffffffu : (1u << field.width) - 1u;
    return (word >> field.lsb) & mask;
}

constexpr std::uint32_t extract_operand(std::uint32_t word, const s_operand& operand)
{
    const auto low = extract_bits(word, operand.first);
    if (operand.second.width == 0 || operand.first.width >= 32)
    {
        return low;
    }
    return low | (extract_bits(word, operand.second) << operand.first.width);
}

constexpr std::int64_t sign_extend(std::uint32_t value, unsigned width)
{
    if (width == 0 || width > 32)
    {
        return 0;
    }
    const auto low = extract_bits(value, {0, width});
    const auto sign = std::uint64_t{1} << (width - 1);
    return (low & sign) != 0
        ? static_cast<std::int64_t>(low) - static_cast<std::int64_t>(sign * 2)
        : static_cast<std::int64_t>(low);
}

// Value in encoded units; does not apply architectural effective-width hints or scaling.
constexpr std::optional<std::int64_t> immediate_value(std::uint32_t word, const s_operand& operand)
{
    if (operand.kind != e_operand_kind::signed_immediate &&
        operand.kind != e_operand_kind::unsigned_immediate)
    {
        return std::nullopt;
    }
    const auto raw = extract_operand(word, operand);
    const auto value = operand.kind == e_operand_kind::signed_immediate
        ? sign_extend(raw, operand.width) : static_cast<std::int64_t>(raw);
    return value + operand.bias;
}

constexpr std::uint32_t ee_branch_target(std::uint32_t pc, std::uint32_t word)
{
    return pc + 4u + static_cast<std::uint32_t>(sign_extend(word, 16) * 4);
}

constexpr std::uint32_t ee_jump_target(std::uint32_t pc, std::uint32_t word)
{
    return ((pc + 4u) & 0xf0000000u) | ((word & 0x03ffffffu) << 2);
}
}
