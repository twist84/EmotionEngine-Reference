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
        ",\"identity\":" + (ins ? quote_json(ins->identity) : "null") +
        ",\"primary\":";
    if (audit.primary)
    {
        const auto& evidence = *audit.primary;
        result += "{\"manual\":" + quote_json(evidence.manual) +
            ",\"edition\":\"6.0\",\"printed_page\":" + std::to_string(evidence.pattern->printed_page) +
            ",\"scope\":" + quote_json(evidence.scope == e_ee_primary_scope::aggregate_common_fields ?
                "aggregate_common_fields" : "individual_pattern") +
            ",\"appendix_reconciled\":" + (evidence.pattern->name == "addi" ? "true" : "false") +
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
        ",\"fcr_index\":" + quote_json(ee_spec_constraint_name(audit.fcr_index)) +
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

inline std::string ee_encoding_inventory_json()
{
    const auto summary = audit_ee_encoding_inventory();
    auto result = interchange_prefix("ee_encoding_inventory") +
        ",\"scalar_leaves\":" + std::to_string(summary.scalar_leaves) +
        ",\"primary_patterns\":" + std::to_string(summary.primary_patterns) +
        ",\"individual_patterns\":" + std::to_string(summary.individual_patterns) +
        ",\"aggregate_patterns\":" + std::to_string(summary.aggregate_patterns) +
        ",\"ee_isa_patterns\":" + std::to_string(summary.ee_isa_patterns) +
        ",\"ee_vu_patterns\":" + std::to_string(summary.ee_vu_patterns) +
        ",\"appendix_reconciled_patterns\":" + std::to_string(summary.appendix_reconciled_patterns) +
        ",\"missing_primary\":" + std::to_string(summary.missing_primary) +
        ",\"selector_conflicts\":" + std::to_string(summary.selector_conflicts) +
        ",\"peer_conflicts\":" + std::to_string(summary.peer_conflicts) +
        ",\"unclassified_leaves\":" + std::to_string(summary.unclassified_leaves) +
        ",\"canonical_mismatches\":" + std::to_string(summary.canonical_mismatches) +
        ",\"records\":[";
    bool first = true;
    for (const auto& ins : all_instructions())
    {
        if (ins.domain != e_domain::r5900)
        {
            continue;
        }
        if (!first)
        {
            result += ',';
        }
        first = false;
        const auto evidence = ee_primary_evidence(ins);
        const auto canonical = evidence ? evidence->pattern->value : ins.value;
        result += "{\"identity\":" + quote_json(ins.identity) +
            ",\"selector_value\":" + std::to_string(ins.value) +
            ",\"audit\":" + ee_word_encoding_audit_json(canonical) + "}";
    }
    return result + "]}";
}

inline std::string ee_encoding_context_json(std::uint32_t word,const s_ee_encoding_context& context)
{
    const auto audit = audit_ee_encoding_context(word,context);
    auto result = interchange_prefix("ee_encoding_context") +
        ",\"raw\":" + std::to_string(word) +
        ",\"in_delay_slot\":" + (context.in_delay_slot ? (*context.in_delay_slot ? "true" : "false") : "null") +
        ",\"base_low32\":" + (context.base_low32 ? std::to_string(*context.base_low32) : "null") +
        ",\"delay_slot_placement\":" + quote_json(ee_spec_constraint_name(audit.delay_slot_placement)) +
        ",\"sync_class\":" + (audit.sync_class ?
            quote_json(*audit.sync_class == e_ee_sync_class::memory ? "memory" : "pipeline") : "null") +
        ",\"memory_address\":";
    if (audit.memory_address)
    {
        const auto& memory = *audit.memory_address;
        result += "{\"effective\":" + std::to_string(memory.effective) +
            ",\"translation_address\":" + std::to_string(memory.translation_address) +
            ",\"alignment_fault\":" + (memory.alignment_fault ? "true" : "false") + "}";
    }
    else
    {
        result += "null";
    }
    return result + "}";
}
}
