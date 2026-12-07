#pragma once

#include <ee_reference/disassembly.hpp>
#include <ee_reference/ee_encoding_audit.hpp>

namespace ee_reference
{
constexpr std::string_view ee_spec_constraint_name(e_spec_constraint value)
{
    switch (value)
    {
    case e_spec_constraint::matches: return "matches";
    case e_spec_constraint::outside: return "outside";
    case e_spec_constraint::no_observation: return "no_observation";
    }
    return "no_observation";
}

constexpr std::string_view ee_cop0_field_status_name(e_cop0_transfer_status value)
{
    switch (value)
    {
    case e_cop0_transfer_status::recognized: return "recognized";
    case e_cop0_transfer_status::outside_fields: return "outside_fields";
    case e_cop0_transfer_status::outside_family: return "outside_family";
    }
    return "outside_family";
}

constexpr std::string_view ee_cop0_bank_name(e_cop0_transfer_bank value)
{
    switch (value)
    {
    case e_cop0_transfer_bank::ordinary: return "ordinary";
    case e_cop0_transfer_bank::debug: return "debug";
    case e_cop0_transfer_bank::performance_control: return "performance_control";
    case e_cop0_transfer_bank::performance_counter: return "performance_counter";
    }
    return "ordinary";
}

inline std::string ee_word_encoding_audit_json(std::uint32_t word)
{
    const auto audit = audit_ee_word_encoding(word);
    const auto* ins = audit.decoded.instruction;
    auto result = interchange_prefix("ee_encoding_audit") +
        ",\"raw\":" + std::to_string(word) +
        ",\"status\":" + quote_json(selector_status_name(audit.decoded.status)) +
        ",\"domain\":" + (ins ? quote_json(domain_name(ins->domain)) : "null") +
        ",\"mnemonic\":" + (ins ? quote_json(ins->name) : "null") +
        ",\"primary\":";
    if (audit.primary)
    {
        const auto& evidence = *audit.primary;
        result += "{\"manual\":" + quote_json(evidence.manual) +
            ",\"edition\":\"6.0\",\"printed_page\":" + std::to_string(evidence.pattern->printed_page) +
            ",\"scope\":" + quote_json(evidence.scope == e_ee_primary_scope::aggregate_common_fields ?
                "aggregate_common_fields" : "individual_pattern") +
            ",\"mask\":" + std::to_string(evidence.pattern->mask) +
            ",\"value\":" + std::to_string(evidence.pattern->value) + "}";
    }
    else
    {
        result += "null";
    }
    result += ",\"coverage\":";
    if (audit.coverage)
    {
        const auto& c = *audit.coverage;
        result += "{\"selector\":" + std::to_string(c.selector) +
            ",\"operands\":" + std::to_string(c.operands) +
            ",\"primary\":" + std::to_string(c.primary) +
            ",\"peer_zero\":" + std::to_string(c.peer_zero) +
            ",\"support_zero\":" + std::to_string(c.support_zero) +
            ",\"specialized_fields\":" + std::to_string(c.specialized_fields) +
            ",\"unclassified\":" + std::to_string(c.unclassified) +
            ",\"operand_fixed_overlap\":" + std::to_string(c.operand_fixed_overlap) +
            ",\"operand_support_overlap\":" + std::to_string(c.operand_support_overlap) +
            ",\"primary_selector_conflict\":" + (c.primary_selector_conflict ? "true" : "false") +
            ",\"peer_primary_conflict\":" + (c.peer_primary_conflict ? "true" : "false") + "}";
    }
    else
    {
        result += "null";
    }
    result += ",\"fixed_fields\":" + quote_json(ee_spec_constraint_name(audit.fixed_fields)) +
        ",\"branch_link_source\":" + quote_json(ee_spec_constraint_name(audit.branch_link_source)) +
        ",\"packed_shift_range\":" + quote_json(ee_spec_constraint_name(audit.packed_shift_range)) +
        ",\"register_jump_source\":" + quote_json(ee_spec_constraint_name(audit.register_jump_source)) +
        ",\"pmfhl_format\":" + (audit.pmfhl_format ? std::to_string(static_cast<unsigned>(*audit.pmfhl_format)) : "null") +
        ",\"cop2_interlocked\":" + (audit.cop2_interlocked ? (*audit.cop2_interlocked ? "true" : "false") : "null") +
        ",\"cop0_transfer\":";
    if (audit.cop0_transfer)
    {
        const auto& c = *audit.cop0_transfer;
        result += "{\"status\":" + quote_json(ee_cop0_field_status_name(c.status)) +
            ",\"bank\":" + quote_json(ee_cop0_bank_name(c.bank)) +
            ",\"rt\":" + std::to_string(c.rt) +
            ",\"index\":" + std::to_string(c.index) +
            ",\"write\":" + (c.write ? "true" : "false") + "}";
    }
    else
    {
        result += "null";
    }
    return result + "}";
}
}
