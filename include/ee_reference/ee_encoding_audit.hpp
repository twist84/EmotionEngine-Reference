#pragma once

#include <ee_reference/primary_constraints.hpp>
#include <ee_reference/encoding_observations.hpp>
#include <ee_reference/cop0_transfer.hpp>

namespace ee_reference
{
// Keep overlapping evidence masks separate; a bit accounted for by
// metadata is not necessarily legal or architecturally meaningful.
struct s_ee_encoding_audit
{
    std::uint32_t selector, operands, primary, peer_zero, support_zero;
    std::uint32_t specialized_fields;
    std::uint32_t unclassified, operand_fixed_overlap, operand_support_overlap;
    bool primary_observed, primary_selector_conflict, peer_primary_conflict;
};

constexpr std::uint32_t ee_audit_bit_mask(s_bits field)
{
    if (field.width == 0u || field.lsb >= 32u || field.width > 32u - field.lsb)
    {
        return 0u;
    }
    return field.width == 32u ? 0xffffffffu : ((1u << field.width) - 1u) << field.lsb;
}

constexpr std::optional<s_ee_encoding_audit> audit_ee_encoding(const s_instruction& ins)
{
    if (ins.domain != e_domain::r5900)
    {
        return {};
    }
    s_ee_encoding_audit result{};
    result.selector = ins.mask;
    result.support_zero = ins.support_zero_mask;
    for (const auto& operand : instruction_operands(ins))
    {
        result.operands |= ee_audit_bit_mask(operand.first) |
            ee_audit_bit_mask(operand.second) | ee_audit_bit_mask(operand.component_bits);
    }
    if (const auto* peer = find_encoding_observation(ins))
    {
        result.peer_zero = peer->zero_mask;
    }
    for (const auto& row : specified_encodings)
    {
        if (row.domain == ins.domain && row.name == ins.name)
        {
            result.primary_observed = true;
            result.primary = row.mask;
            result.primary_selector_conflict = (row.mask & ins.mask) != ins.mask ||
                (row.value & ins.mask) != ins.value;
            result.peer_primary_conflict = (row.value & result.peer_zero) != 0u ||
                (result.peer_zero & ~row.mask) != 0u;
            break;
        }
    }
    // These low bits are handled by separate context-sensitive
    // transfer classifiers. They are not universally fixed-zero.
    if (ins.name == "mfc0" || ins.name == "mtc0" ||
        ins.name == "cfc2" || ins.name == "ctc2" ||
        ins.name == "qmfc2" || ins.name == "qmtc2")
    {
        result.specialized_fields = 0x7ffu;
    }
    result.unclassified = ~(result.selector | result.operands | result.primary |
        result.peer_zero | result.support_zero | result.specialized_fields);
    result.operand_fixed_overlap = result.operands & (result.selector | result.primary);
    result.operand_support_overlap = result.operands & result.support_zero;
    return result;
}

// EE-ISA pp.33-34,41-42: GPR31 as the source of a conditional
// branch-and-link is explicitly undefined. This checks that operand
// restriction only, not branch placement, execution or exception delivery.
constexpr e_spec_constraint specified_branch_link_source(std::uint32_t word)
{
    const auto selector = word & 0xfc1f0000u;
    if (selector != 0x04100000u && selector != 0x04110000u &&
        selector != 0x04120000u && selector != 0x04130000u)
    {
        return e_spec_constraint::no_observation;
    }
    return ((word >> 21u) & 31u) == 31u ? e_spec_constraint::outside : e_spec_constraint::matches;
}

// EE-ISA pp.69-84,97-103,116-119,141,287: this is only
// the virtual address/alignment projection of integer memory operations.
// Merge transfers retain the original address for translation; physical
// byte selection, privilege, TLB, cache and exception delivery are external.
struct s_ee_memory_address
{
    std::uint32_t effective;
    std::uint32_t translation_address;
    bool alignment_fault;
};

constexpr std::optional<s_ee_memory_address> specified_integer_memory_address(
    std::uint32_t word, std::uint32_t base_low32)
{
    unsigned alignment = 1u;
    bool mask_quadword = false;
    switch (word >> 26u)
    {
        case 32u: case 36u: case 40u:
        case 26u: case 27u: case 34u: case 38u:
        case 44u: case 45u: case 42u: case 46u:
            break;
        case 33u: case 37u: case 41u:
            alignment = 2u;
            break;
        case 35u: case 39u: case 43u:
            alignment = 4u;
            break;
        case 55u: case 63u:
            alignment = 8u;
            break;
        case 30u: case 31u:
            mask_quadword = true;
            break;
        default:
            return {};
    }
    const auto raw_offset = word & 0xffffu;
    const auto offset = raw_offset | ((raw_offset & 0x8000u) != 0u ? 0xffff0000u : 0u);
    const auto base = ((word >> 21u) & 31u) == 0u ? 0u : base_low32;
    const std::uint32_t effective = base + offset;
    return s_ee_memory_address{effective, mask_quadword ? effective & ~0xfu : effective,
        (effective & (alignment - 1u)) != 0u};
}

// EE-ISA pp.358,379; EE-VU pp.236,239. Unlike integer LQ/SQ,
// coprocessor quadword transfers require alignment, not address masking.
// This is only a virtual address projection, not a coprocessor access,
// actual translation, data transfer or exception delivery.
constexpr std::optional<s_ee_memory_address> specified_coprocessor_memory_address(
    std::uint32_t word, std::uint32_t base_low32)
{
    const auto opcode = word >> 26u;
    unsigned alignment = 0u;
    if (opcode == 49u || opcode == 57u)
    {
        alignment = 4u;
    }
    else if (opcode == 54u || opcode == 62u)
    {
        alignment = 16u;
    }
    else
    {
        return {};
    }
    const auto raw_offset = word & 0xffffu;
    const auto offset = raw_offset | ((raw_offset & 0x8000u) != 0u ? 0xffff0000u : 0u);
    const auto base = ((word >> 21u) & 31u) == 0u ? 0u : base_low32;
    const std::uint32_t effective = base + offset;
    return s_ee_memory_address{effective,effective,(effective & (alignment - 1u)) != 0u};
}

// EE-ISA pp.264,267 explicitly restrict PSRAH/PSRLH to SA 0..15.
// PSLLH p.261 describes low-four-bit sampling but does not include
// the same explicit undefined-result restriction. Do not generalize it.
constexpr e_spec_constraint specified_packed_shift_range(std::uint32_t word)
{
    const auto selector = word & 0xfc00003fu;
    if (selector != 0x70000037u && selector != 0x70000036u)
    {
        return e_spec_constraint::no_observation;
    }
    if ((word & 0x03e00000u) != 0u)
    {
        return e_spec_constraint::no_observation;
    }
    return (word & 0x400u) == 0u ? e_spec_constraint::matches : e_spec_constraint::outside;
}

enum class e_ee_pmfhl_format { lw, uw, slw, lh, sh };

// EE-ISA v6.0 pp.227–229,231,233. The broad PMFHL leaf
// does not establish a legal format; zero RS/RT fields are fixed.
constexpr std::optional<e_ee_pmfhl_format> specified_pmfhl_format(std::uint32_t word)
{
    if ((word & 0xffff003fu) != 0x70000030u)
    {
        return {};
    }
    const auto format = (word >> 6u) & 31u;
    return format <= 4u ? std::optional{static_cast<e_ee_pmfhl_format>(format)} : std::nullopt;
}

enum class e_ee_sync_class { memory, pipeline };

constexpr std::optional<e_ee_sync_class> specified_sync_class(std::uint32_t word, bool in_delay)
{
    if ((word & 0xfffff83fu) != 0x0000000fu || in_delay)
    {
        return {};
    }
    return (word & 0x400u) != 0u ? e_ee_sync_class::pipeline : e_ee_sync_class::memory;
}

// EE-ISA pp.67–68: JALR same-register operands are undefined.
// Target alignment fault belongs to the target fetch, not this
// instruction. No branch execution or exception delivery inferred.
struct s_ee_register_jump
{
    unsigned source;
    std::optional<unsigned> link;
    std::uint32_t target;
    std::optional<std::uint64_t> link_value;
    bool target_fetch_alignment_fault;
};

constexpr std::optional<s_ee_register_jump> specified_register_jump(
    std::uint32_t word, std::uint32_t pc, std::uint64_t source_low64, bool in_delay)
{
    const bool link = (word & 0xfc1f07ffu) == 9u;
    if ((!link && (word & 0xfc1fffffu) != 8u) || (pc & 3u) != 0u || in_delay)
    {
        return {};
    }
    const unsigned rs = (word >> 21u) & 31u;
    const unsigned rd = (word >> 11u) & 31u;
    if (link && rs == rd)
    {
        return {};
    }
    const auto target = rs == 0u ? 0u : static_cast<std::uint32_t>(source_low64);
    const bool writes_link = link && rd != 0u;
    return s_ee_register_jump{rs,writes_link ? std::optional{rd} : std::nullopt,
        target,writes_link ? std::optional<std::uint64_t>{pc + 8u} : std::nullopt,
        (target & 3u) != 0u};
}

// EE-ISA pp.152–153. All 16 immediate bits are encoded; only
// low four or three affect the result. No SA pipeline timing inferred.
constexpr std::optional<unsigned> specified_sa_setup(std::uint32_t word, std::uint64_t source_low64)
{
    const auto selector = word & 0xfc1f0000u;
    if (selector != 0x04180000u && selector != 0x04190000u)
    {
        return {};
    }
    const auto source = ((word >> 21u) & 31u) == 0u ? 0u : static_cast<unsigned>(source_low64);
    const bool halfword = selector == 0x04190000u;
    return ((source ^ word) & (halfword ? 7u : 15u)) * (halfword ? 16u : 8u);
}

enum class e_ee_primary_scope { individual_pattern, aggregate_common_fields };

struct s_ee_primary_evidence
{
    const s_spec_encoding* pattern;
    std::string_view manual;
    e_ee_primary_scope scope;
};

constexpr std::optional<s_ee_primary_evidence> ee_primary_evidence(const s_instruction& ins)
{
    if (ins.domain != e_domain::r5900)
    {
        return {};
    }
    for (const auto& row : specified_encodings)
    {
        if (row.domain == ins.domain && row.name == ins.name)
        {
            const bool vu = ins.name == "bc2f" || ins.name == "bc2fl" ||
                ins.name == "bc2t" || ins.name == "bc2tl" || ins.name == "cfc2" ||
                ins.name == "ctc2" || ins.name == "qmfc2" || ins.name == "qmtc2" ||
                ins.name == "lqc2" || ins.name == "sqc2";
            const bool aggregate = ins.name == "cache" || ins.name == "pmfhl" ||
                ins.name == "mfc0" || ins.name == "mtc0";
            return s_ee_primary_evidence{&row,vu ? "EE-VU" : "EE-ISA",
                aggregate ? e_ee_primary_scope::aggregate_common_fields :
                    e_ee_primary_scope::individual_pattern};
        }
    }
    return {};
}

// Word-level observations only. No supplied execution context, timing,
// exception outcome, privilege or hardware legality is inferred.
struct s_ee_word_encoding_audit
{
    s_decoded decoded;
    std::optional<s_ee_encoding_audit> coverage;
    std::optional<s_ee_primary_evidence> primary;
    e_spec_constraint fixed_fields{e_spec_constraint::no_observation};
    e_spec_constraint branch_link_source{e_spec_constraint::no_observation};
    e_spec_constraint packed_shift_range{e_spec_constraint::no_observation};
    e_spec_constraint register_jump_source{e_spec_constraint::no_observation};
    e_spec_constraint fcr_index{e_spec_constraint::no_observation};
    std::optional<e_ee_pmfhl_format> pmfhl_format;
    std::optional<s_cop0_transfer> cop0_transfer;
    std::optional<bool> cop2_interlocked;
};

constexpr s_ee_word_encoding_audit audit_ee_word_encoding(std::uint32_t word)
{
    s_ee_word_encoding_audit result{};
    result.decoded = decode_ee(word);
    const auto* ins = result.decoded.instruction;
    if (ins && ins->domain == e_domain::r5900)
    {
        result.coverage = audit_ee_encoding(*ins);
        result.primary = ee_primary_evidence(*ins);
        result.fixed_fields = specified_encoding_fields(*ins,word);
        if (result.fixed_fields == e_spec_constraint::matches)
        {
            result.branch_link_source = specified_branch_link_source(word);
            result.packed_shift_range = specified_packed_shift_range(word);
            if (ins->name == "jalr")
            {
                result.register_jump_source = ((word >> 21u) & 31u) == ((word >> 11u) & 31u) ?
                    e_spec_constraint::outside : e_spec_constraint::matches;
            }
            if (ins->name == "cfc1" || ins->name == "ctc1")
            {
                result.fcr_index = specified_fcr_index(ins->name == "ctc1",(word >> 11u) & 31u);
            }
            if (ins->name == "pmfhl")
            {
                result.pmfhl_format = specified_pmfhl_format(word);
            }
            if (ins->name == "cfc2" || ins->name == "ctc2" ||
                ins->name == "qmfc2" || ins->name == "qmtc2")
            {
                result.cop2_interlocked = (word & 1u) != 0u;
            }
        }
        // Preserve specialized COP0 failure evidence even if common
        // fixed bits fail. Recognition is not register usability.
        if (ins->name == "mfc0" || ins->name == "mtc0")
        {
            result.cop0_transfer = classify_cop0_transfer(word);
        }
    }
    return result;
}

struct s_ee_encoding_inventory
{
    unsigned scalar_leaves{}, primary_patterns{}, individual_patterns{}, aggregate_patterns{};
    unsigned ee_isa_patterns{}, ee_vu_patterns{}, appendix_reconciled_patterns{};
    unsigned missing_primary{}, selector_conflicts{}, peer_conflicts{}, unclassified_leaves{};
    unsigned canonical_mismatches{};
};

constexpr s_ee_encoding_inventory audit_ee_encoding_inventory()
{
    s_ee_encoding_inventory result{};
    for (const auto& ins : all_instructions())
    {
        if (ins.domain != e_domain::r5900)
        {
            continue;
        }
        ++result.scalar_leaves;
        const auto evidence = ee_primary_evidence(ins);
        const auto coverage = audit_ee_encoding(ins);
        if (!evidence)
        {
            ++result.missing_primary;
        }
        else
        {
            ++result.primary_patterns;
            if (evidence->scope == e_ee_primary_scope::aggregate_common_fields)
            {
                ++result.aggregate_patterns;
            }
            else
            {
                ++result.individual_patterns;
            }
            if (evidence->manual == "EE-VU")
            {
                ++result.ee_vu_patterns;
            }
            else
            {
                ++result.ee_isa_patterns;
            }
            result.appendix_reconciled_patterns += ins.name == "addi" ? 1u : 0u;
        }
        if (coverage)
        {
            result.selector_conflicts += coverage->primary_selector_conflict ? 1u : 0u;
            result.peer_conflicts += coverage->peer_primary_conflict ? 1u : 0u;
            result.unclassified_leaves += coverage->unclassified != 0u ? 1u : 0u;
        }
        const auto canonical = evidence ? evidence->pattern->value : ins.value;
        result.canonical_mismatches += decode_ee(canonical).instruction != &ins ? 1u : 0u;
    }
    return result;
}

// Only observations whose required context is supplied by the caller.
// A missing delay-slot or base-register observation remains unknown.
struct s_ee_encoding_context
{
    std::optional<bool> in_delay_slot;
    std::optional<std::uint32_t> base_low32;
};

struct s_ee_encoding_context_audit
{
    e_spec_constraint delay_slot_placement{e_spec_constraint::no_observation};
    std::optional<e_ee_sync_class> sync_class;
    std::optional<s_ee_memory_address> memory_address;
};

constexpr s_ee_encoding_context_audit audit_ee_encoding_context(
    std::uint32_t word, const s_ee_encoding_context& context)
{
    s_ee_encoding_context_audit result{};
    const auto audit = audit_ee_word_encoding(word);
    if (audit.fixed_fields == e_spec_constraint::matches && audit.decoded.instruction)
    {
        const auto name = audit.decoded.instruction->name;
        // Scope is deliberately limited to the already reviewed register
        // jumps and SYNC; no global delay-slot legality classifier.
        if (context.in_delay_slot && (name == "jr" || name == "jalr" || name == "sync"))
        {
            result.delay_slot_placement = *context.in_delay_slot ?
                e_spec_constraint::outside : e_spec_constraint::matches;
            if (name == "sync")
            {
                result.sync_class = specified_sync_class(word,*context.in_delay_slot);
            }
        }
        if (context.base_low32)
        {
            result.memory_address = specified_integer_memory_address(word,*context.base_low32);
            if (!result.memory_address)
            {
                result.memory_address = specified_coprocessor_memory_address(word,*context.base_low32);
            }
        }
    }
    return result;
}
}
