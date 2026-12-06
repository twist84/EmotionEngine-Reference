#pragma once

#include <ee_reference/metadata.hpp>

#include <string>

namespace ee_reference
{
struct s_disassembly_options
{
    std::optional<std::uint32_t> pc;
    e_vu_unit vu_unit = e_vu_unit::vu0;
};

struct s_disassembly
{
    s_decoded decoded;
    std::string text;
    std::string implicit_operands;
    std::optional<std::uint32_t> target;
};

inline std::string hex_word(std::uint32_t word)
{
    std::string result = "0x00000000";
    for (unsigned i = 0; i < 8; ++i)
    {
        result[9u - i] = "0123456789abcdef"[(word >> (i * 4u)) & 15u];
    }
    return result;
}

constexpr std::string_view selector_status_name(e_selector_status status)
{
    switch (status)
    {
    case e_selector_status::unknown: return "unknown";
    case e_selector_status::recognized: return "recognized";
    case e_selector_status::outside_observed_support: return "outside_observed_support";
    case e_selector_status::literal: return "literal";
    }
    return "unknown";
}

inline void append_operand(std::string& result, std::string_view value)
{
    if (!result.empty())
    {
        result += ", ";
    }
    result += value;
}

inline std::string format_operand(std::uint32_t word, const s_operand& operand)
{
    const auto raw = extract_operand(word, operand);
    std::string result;
    if (const auto immediate = immediate_value(word, operand))
    {
        result = std::to_string(*immediate);
    }
    else if (operand.first.width == 0)
    {
        result = operand.name;
    }
    else if (const auto name = numeric_register_name(operand.kind, raw); !name.empty())
    {
        result = name;
    }
    else
    {
        switch (operand.kind)
        {
        case e_operand_kind::cop0: result = "c0r"; break;
        case e_operand_kind::fcr: result = "fcr"; break;
        case e_operand_kind::vu_control: result = "c2r"; break;
        default: result = std::string(operand.name) + "="; break;
        }
        result += std::to_string(raw);
    }
    if (const auto component = operand_component(word, operand))
    {
        result += '.';
        result += *component;
    }
    else if (!operand.components.empty())
    {
        result += '.';
        result += operand.components;
    }
    if (operand.address_update == "pre_decrement")
    {
        result = "(--" + result + ")";
    }
    else if (operand.address_update == "post_increment")
    {
        result = "(" + result + "++)";
    }
    return result;
}

inline std::optional<std::uint32_t> direct_target(const s_instruction& instruction,
                                                std::uint32_t word,
                                                const s_operand& operand,
                                                const s_disassembly_options& options)
{
    if (!options.pc)
    {
        return std::nullopt;
    }
    if (instruction.domain == e_domain::r5900 && operand.unit == "4-byte word")
    {
        if (operand.name == "target")
        {
            return ee_jump_target(*options.pc, word);
        }
        if (operand.name == "offset")
        {
            return ee_branch_target(*options.pc, word);
        }
    }
    if (instruction.domain == e_domain::vu_lower &&
        operand.name == "offset" && operand.unit == "8-byte instruction pair")
    {
        return vu_branch_target(options.vu_unit, *options.pc, word);
    }
    return std::nullopt;
}

// Assembly-like rendering of provisional source-inspected operands, not a
// complete assembler grammar. Raw words and separate metadata are retained.
inline s_disassembly disassemble(s_decoded decoded, const s_disassembly_options& options = {})
{
    s_disassembly result{decoded, {}, {}, std::nullopt};
    if (decoded.instruction == nullptr)
    {
        result.text = decoded.status == e_selector_status::literal ? ".literal " : ".word ";
        result.text += hex_word(decoded.raw);
        return result;
    }
    const auto& instruction = *decoded.instruction;
    result.text = instruction.name;
    if (const auto mask = vu_destination_mask(decoded.raw, instruction))
    {
        result.text += '.';
        for (unsigned i = 0; i < 4; ++i)
        {
            if ((*mask & (8u >> i)) != 0)
            {
                result.text += "xyzw"[i];
            }
        }
        if (*mask == 0)
        {
            result.text += '0';
        }
    }
    const auto operands = instruction_operands(instruction);
    std::string rendered;
    for (std::size_t i = 0; i < operands.size(); ++i)
    {
        const auto& operand = operands[i];
        if (instruction.domain == e_domain::r5900 &&
            operand.kind == e_operand_kind::control && operand.first.width == 0)
        {
            append_operand(result.implicit_operands, operand.name);
            continue;
        }
        if (i + 1 < operands.size() &&
            (operand.name == "base" || (operand.name == "rs" && operand.kind == e_operand_kind::gpr)) &&
            operands[i + 1].name == "offset" &&
            operands[i + 1].kind == e_operand_kind::signed_immediate &&
            (operands[i + 1].unit.empty() || operands[i + 1].unit == "16-byte quadword"))
        {
            const auto memory = format_operand(decoded.raw, operands[i + 1]) + "(" +
                                format_operand(decoded.raw, operand) + ")";
            append_operand(rendered, memory);
            ++i;
            continue;
        }
        if (const auto target = direct_target(instruction, decoded.raw, operand, options))
        {
            result.target = target;
            append_operand(rendered, hex_word(*target));
        }
        else
        {
            append_operand(rendered, format_operand(decoded.raw, operand));
        }
    }
    if (!rendered.empty())
    {
        result.text += ' ';
        result.text += rendered;
    }
    return result;
}

inline std::string quote_json(std::string_view value)
{
    std::string result = "\"";
    for (char ch : value)
    {
        const auto byte = static_cast<unsigned char>(ch);
        if (ch == '"' || ch == '\\')
        {
            result += '\\';
            result += ch;
        }
        else if (byte < 0x20u)
        {
            result += "\\u00";
            result += "0123456789abcdef"[byte >> 4u];
            result += "0123456789abcdef"[byte & 15u];
        }
        else
        {
            result += ch;
        }
    }
    result += '"';
    return result;
}

inline std::string disassembly_json(const s_disassembly& disassembly)
{
    const auto& decoded = disassembly.decoded;
    std::string result = "{\"raw\":" + std::to_string(decoded.raw) +
        ",\"status\":" + quote_json(selector_status_name(decoded.status)) +
        ",\"text\":" + quote_json(disassembly.text) +
        ",\"target\":" + (disassembly.target ? std::to_string(*disassembly.target) : "null");
    if (decoded.instruction == nullptr)
    {
        result += ",\"identity\":null,\"mnemonic\":null,\"review_required\":null,\"operands\":[]}";
        return result;
    }
    const auto& instruction = *decoded.instruction;
    result += ",\"identity\":" + quote_json(instruction.identity) +
        ",\"mnemonic\":" + quote_json(instruction.name) +
        ",\"review_required\":" + (instruction.review_required ? "true" : "false") +
        ",\"effect_hints\":" + quote_json(instruction.effect_hints) +
        ",\"implicit_operands\":" + quote_json(disassembly.implicit_operands) +
        ",\"operands\":[";
    bool first = true;
    for (const auto& operand : instruction_operands(instruction))
    {
        if (!first)
        {
            result += ',';
        }
        first = false;
        const auto raw = operand.first.width != 0
            ? std::to_string(extract_operand(decoded.raw, operand)) : "null";
        const auto value = immediate_value(decoded.raw, operand);
        result += "{\"name\":" + quote_json(operand.name) +
            ",\"raw\":" + raw +
            ",\"immediate\":" + (value ? std::to_string(*value) : "null") +
            ",\"unit\":" + quote_json(operand.unit) +
            ",\"text\":" + quote_json(format_operand(decoded.raw, operand)) + "}";
    }
    result += "]}";
    return result;
}
}
