#pragma once

#include <ee_reference/metadata.hpp>
#include <ee_reference/version.hpp>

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

constexpr std::string_view domain_name(e_domain domain)
{
    switch (domain)
    {
    case e_domain::r5900: return "r5900";
    case e_domain::cop2_macro: return "cop2_macro";
    case e_domain::vu_upper: return "vu_upper";
    case e_domain::vu_lower: return "vu_lower";
    }
    return "unknown";
}

constexpr std::string_view operand_kind_name(e_operand_kind kind)
{
    switch (kind)
    {
    case e_operand_kind::unsigned_immediate: return "unsigned_immediate";
    case e_operand_kind::signed_immediate: return "signed_immediate";
    case e_operand_kind::gpr: return "gpr";
    case e_operand_kind::fpr: return "fpr";
    case e_operand_kind::vf: return "vf";
    case e_operand_kind::vi: return "vi";
    case e_operand_kind::control: return "control";
    case e_operand_kind::cop0: return "cop0";
    case e_operand_kind::fcr: return "fcr";
    case e_operand_kind::vu_control: return "vu_control";
    case e_operand_kind::vf_component: return "vf_component";
    }
    return "unknown";
}

constexpr std::string_view access_name(e_access access)
{
    switch (access)
    {
    case e_access::read: return "read";
    case e_access::write: return "write";
    case e_access::read_write: return "read_write";
    case e_access::conditional_write: return "conditional_write";
    case e_access::masked_write: return "masked_write";
    case e_access::write_xyz: return "write_xyz";
    case e_access::pending_write: return "pending_write";
    case e_access::partial_write: return "partial_write";
    }
    return "unknown";
}

constexpr std::string_view support_status_name(e_support_status status)
{
    switch (status)
    {
    case e_support_status::no_observed_rule: return "no_observed_rule";
    case e_support_status::matches_observed_rules: return "matches_observed_rules";
    case e_support_status::outside_observed_rules: return "outside_observed_rules";
    }
    return "unknown";
}

inline std::string interchange_prefix(std::string_view kind)
{
    return "{\"interchange_version\":" + std::to_string(interchange_version) +
        ",\"interface_version\":" + std::to_string(interface_version) +
        ",\"source_schema_version\":" + std::to_string(schema_version) +
        ",\"reference_version\":" + quote_json(version_string) +
        ",\"kind\":" + quote_json(kind);
}

inline std::string bits_json(s_bits bits)
{
    return "{\"lsb\":" + std::to_string(bits.lsb) + ",\"width\":" +
        std::to_string(bits.width) + "}";
}

inline std::string disassembly_json(const s_disassembly& disassembly,
                                    std::optional<std::uint32_t> pc = {})
{
    const auto& decoded = disassembly.decoded;
    std::string result = interchange_prefix("instruction") +
        ",\"pc\":" + (pc ? std::to_string(*pc) : "null") +
        ",\"raw\":" + std::to_string(decoded.raw) +
        ",\"status\":" + quote_json(selector_status_name(decoded.status)) +
        ",\"text\":" + quote_json(disassembly.text) +
        ",\"target\":" + (disassembly.target ? std::to_string(*disassembly.target) : "null");
    if (decoded.instruction == nullptr)
    {
        result += ",\"identity\":null,\"mnemonic\":null,\"domain\":null,\"source\":null,"
                  "\"review_required\":null,\"support_status\":null,\"effect_hints\":null,"
                  "\"implicit_operands\":null,\"destination_mask\":null,\"operands\":[]}";
        return result;
    }
    const auto& instruction = *decoded.instruction;
    const auto mask = vu_destination_mask(decoded.raw, instruction);
    result += ",\"identity\":" + quote_json(instruction.identity) +
        ",\"domain\":" + quote_json(domain_name(instruction.domain)) +
        ",\"source\":" + quote_json(instruction_source(instruction.domain)) +
        ",\"support_status\":" + quote_json(support_status_name(observed_support(instruction, decoded.raw))) +
        ",\"destination_mask\":" + (mask ? std::to_string(*mask) : "null") +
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
        const auto component = operand_component(decoded.raw, operand);
        result += "{\"name\":" + quote_json(operand.name) +
            ",\"kind\":" + quote_json(operand_kind_name(operand.kind)) +
            ",\"access\":" + quote_json(access_name(operand.access)) +
            ",\"first\":" + bits_json(operand.first) +
            ",\"second\":" + bits_json(operand.second) +
            ",\"component_bits\":" + bits_json(operand.component_bits) +
            ",\"component\":" + (component ? quote_json(std::string(1, *component)) : "null") +
            ",\"components\":" + quote_json(operand.components) +
            ",\"address_update\":" + quote_json(operand.address_update) +
            ",\"width\":" + std::to_string(operand.width) +
            ",\"effective_width\":" + std::to_string(operand.effective_width) +
            ",\"bias\":" + std::to_string(operand.bias) +
            ",\"raw\":" + raw +
            ",\"immediate\":" + (value ? std::to_string(*value) : "null") +
            ",\"unit\":" + quote_json(operand.unit) +
            ",\"text\":" + quote_json(format_operand(decoded.raw, operand)) + "}";
    }
    result += "]}";
    return result;
}

inline std::string vu_pair_json(s_vu_pair pair, const s_disassembly_options& options = {})
{
    return interchange_prefix("vu_pair") +
        ",\"unit\":" + quote_json(options.vu_unit == e_vu_unit::vu0 ? "vu0" : "vu1") +
        ",\"pc\":" + (options.pc ? std::to_string(*options.pc) : "null") +
        ",\"control_bits\":" + std::to_string(pair.control_bits) +
        ",\"upper\":" + disassembly_json(disassemble(pair.upper, options), options.pc) +
        ",\"lower\":" + disassembly_json(disassemble(pair.lower, options), options.pc) + "}";
}
}
