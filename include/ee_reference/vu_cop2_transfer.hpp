#pragma once

#include <ee_reference/vu_micro_execution.hpp>

namespace ee_reference
{
enum class e_vu_cop2_transfer { cfc2, ctc2, qmfc2, qmtc2 };

struct s_vu_cop2_instruction
{
    e_vu_cop2_transfer op;
    unsigned gpr, reg;
    bool interlocked;
};

constexpr std::optional<s_vu_cop2_instruction> decode_vu_cop2_transfer(std::uint32_t word)
{
    if ((word >> 26u) != 0x12u || (word & 0x7feu) != 0)
    {
        return {};
    }
    auto op = e_vu_cop2_transfer::cfc2;
    switch ((word >> 21u) & 31u)
    {
    case 1: op = e_vu_cop2_transfer::qmfc2; break;
    case 2: op = e_vu_cop2_transfer::cfc2; break;
    case 5: op = e_vu_cop2_transfer::qmtc2; break;
    case 6: op = e_vu_cop2_transfer::ctc2; break;
    default: return {};
    }
    return s_vu_cop2_instruction{op,(word >> 16u)&31u,(word >> 11u)&31u,(word&1u)!=0};
}

// Nominal immediate-successor timing in the EE macro pipeline.
// Caller establishes absence of cache misses/store-buffer blockage.
// The two-cycle RAW example is same-bank; cross-bank transfer-only
// interactions are not inferred from the macro arithmetic hazard rule.
enum class e_vu_macro_successor { arithmetic, transfer_from, transfer_to };

constexpr std::optional<unsigned> vu_cop2_successor_stall(
    e_vu_cop2_transfer prior, unsigned prior_reg,
    e_vu_macro_successor next, unsigned next_reg = 0,
    bool next_vector = false, bool normal_conditions = true)
{
    using op = e_vu_cop2_transfer;
    if (!normal_conditions || prior_reg >= 32 || next_reg >= 32)
    {
        return {};
    }
    const bool to_vu = prior == op::ctc2 || prior == op::qmtc2;
    const bool prior_vector = prior == op::qmfc2 || prior == op::qmtc2;
    if (next == e_vu_macro_successor::arithmetic)
    {
        return to_vu ? 1u : 0u;
    }
    if (next == e_vu_macro_successor::transfer_to || !to_vu ||
        prior_reg == 0 || next_reg == 0 || prior_reg != next_reg)
    {
        return 0u;
    }
    if (prior_vector != next_vector)
    {
        return {}; // transfer-only cross-bank RAW not established
    }
    return 2u;
}

// A boundary collision is different from an arbitrary asynchronous
// overwrite. The primary priority rule (p.44) applies only at a
// simultaneous register writeback. Resolve that known event by
// suppressing the retiring write; refuse any younger same-register
// pending writes or forwarded state that needs separate arbitration.
constexpr bool prepare_vu_cop2_same_s_write(s_vu_timed_state& state,
    bool vector,unsigned reg)
{
    if (!valid_vu_pending_writebacks(state) || reg == 0 || reg >= (vector ? 32u : 16u))
    {
        return false;
    }
    auto matches = [&](const s_vu_value_batch& batch)
    {
        return vector ? (batch.upper && batch.upper->reg == reg) ||
            (batch.lower && batch.lower->reg == reg) :
            batch.vi && batch.vi->reg == reg;
    };
    if (!matches(state.pending[0]))
    {
        return false;
    }
    for (unsigned slot = 1; slot < state.pending.size(); ++slot)
    {
        if (matches(state.pending[slot]))
        {
            return false;
        }
    }
    // Caller must perform the COP2 write at this exact S boundary,
    // then advance elapsed time once. No suppression of other effects.
    auto& batch = state.pending[0];
    if (vector)
    {
        if (batch.upper && batch.upper->reg == reg)
        {
            batch.upper.reset();
        }
        if (batch.lower && batch.lower->reg == reg)
        {
            batch.lower.reset();
        }
    }
    else
    {
        batch.vi.reset();
        state.physical_vi[reg].reset();
    }
    return true;
}

enum class e_vu_cop2_outcome
{
    completed, wait_macro, wait_completion, wait_m_release, wait_retirement,
    unsupported, conflicting_write
};

// Caller-owned observations at the access boundary. Macro hazards
// are indexed by register NUMBER, including cross-bank VI/VF hazards.
// No elapsed time or microprogram execution is synthesized.
struct s_vu_cop2_context
{
    bool micro_active{}, m_release{}, vu1_running{}, flag_timing_safe{};
    bool same_s_write{};
    std::array<unsigned,32> macro_remaining{};
    std::optional<std::uint32_t> tpc{}, cmsar0{}, fbrst{}, vpu_stat{};
};

struct s_vu_cop2_result
{
    e_vu_cop2_outcome outcome{e_vu_cop2_outcome::unsupported};
    unsigned remaining{};
    // Low-to-high GPR words; CFC2 preserves high 64 bits.
    std::optional<s_vu_vector> gpr{};
    std::optional<std::uint32_t> cmsar0{}, launch_vu1_byte{};
    std::optional<s_spec_vu_fbrst> fbrst{};
};

constexpr unsigned vu_pending_transfer_write(const s_vu_timed_state& state,
    unsigned reg,bool vector)
{
    if (!vector && reg < 16)
    {
        return vu_physical_vi_remaining(state,reg);
    }
    unsigned remaining = 0;
    for (unsigned slot = 0; slot < state.pending.size(); ++slot)
    {
        const auto& batch = state.pending[slot];
        const auto& flags = batch.flags;
        const bool writes = vector ?
            ((batch.upper && batch.upper->reg == reg) || (batch.lower && batch.lower->reg == reg)) :
            ((reg == 16 && (flags.fmac || flags.status_set)) ||
             (reg == 17 && flags.fmac) ||
             (reg == 18 && (flags.clip_set || flags.clip_judgment)));
        if (writes)
        {
            remaining = slot + 1u;
        }
    }
    if (!vector && (reg == 16 || reg == 22) && state.clock.external.q.remaining > remaining)
    {
        remaining = state.clock.external.q.remaining;
    }
    return remaining;
}

// Conservative access-boundary reference: caller owns EE GPR
// publication, macro scoreboard, command delivery and actual timing.
// Reject a conflicting asynchronous write rather than infer arbitration.
constexpr s_vu_cop2_result execute_vu_cop2_transfer(s_vu_micro_state& state,
    e_vu_unit unit,std::uint32_t word,s_vu_vector gpr,
    const s_vu_cop2_context& context = {})
{
    using outcome = e_vu_cop2_outcome;
    using op = e_vu_cop2_transfer;
    const auto ins = decode_vu_cop2_transfer(word);
    if (!ins || unit != e_vu_unit::vu0 || !valid_vu_pending_writebacks(state.timed))
    {
        return {};
    }
    const bool to_vu = ins->op == op::ctc2 || ins->op == op::qmtc2;
    const bool vector = ins->op == op::qmfc2 || ins->op == op::qmtc2;
    const auto reg = ins->reg;
    const auto gate = specified_vu0_transfer_gate(to_vu,ins->interlocked,
        context.micro_active,context.m_release);
    if (gate != e_spec_vu_transfer_gate::available)
    {
        return {gate == e_spec_vu_transfer_gate::wait_completion ?
            outcome::wait_completion : outcome::wait_m_release};
    }
    if (reg != 0 && (vector || reg < 16) && context.macro_remaining[reg] != 0)
    {
        return {outcome::wait_macro,context.macro_remaining[reg]};
    }
    auto& timed = state.timed;
    const auto pending = reg == 0 ? 0u : vu_pending_transfer_write(timed,reg,vector);
    if (!to_vu && ins->interlocked && pending != 0)
    {
        return {outcome::wait_retirement,pending};
    }
    if (to_vu && pending != 0 &&
        (!context.same_s_write || pending != 1 || (!vector && reg >= 16) ||
         !prepare_vu_cop2_same_s_write(timed,vector,reg)))
    {
        return {outcome::conflicting_write,pending};
    }
    if (ins->gpr == 0)
    {
        gpr = {};
    }
    s_vu_cop2_result result{outcome::completed};
    if (vector)
    {
        if (to_vu)
        {
            if (reg != 0)
            {
                timed.registers.vf[reg] = gpr;
            }
        }
        else if (ins->gpr != 0)
        {
            result.gpr = timed.registers.read_vf(reg);
        }
        return result;
    }
    if (reg < 16)
    {
        if (to_vu)
        {
            timed.registers.write_vi(reg,static_cast<std::uint16_t>(gpr[0]));
        }
        else if (ins->gpr != 0)
        {
            gpr[0] = read_vu_physical_vi(timed,reg);
            gpr[1] = 0;
            result.gpr = gpr;
        }
        return result;
    }
    const auto access = specified_vu_control_access(reg,to_vu,context.micro_active,context.vu1_running);
    if (access == e_spec_vu_control_access::outside ||
        (access == e_spec_vu_control_access::timing_sensitive && !context.flag_timing_safe))
    {
        return {};
    }
    if (access == e_spec_vu_control_access::ignored)
    {
        return result;
    }
    if (to_vu)
    {
        switch (reg)
        {
        case 16:
            timed.clock.external.q.status = specified_vu_status_write(timed.clock.external.q.status,gpr[0]);
            timed.registers.status = timed.clock.external.q.status;
            break;
        case 18: timed.registers.clip = gpr[0]&0xffffffu; break;
        case 20: state.r = specified_vu_rinit(gpr[0]); break;
        case 21: state.i = gpr[0]; break;
        case 22: timed.clock.external.q.q = gpr[0]; break;
        case 27: result.cmsar0 = gpr[0]&0xffffu; break;
        case 28: result.fbrst = specified_vu_fbrst(gpr[0]); break;
        case 31:
            result.launch_vu1_byte = specified_vu_cmsar_address(e_vu_unit::vu1,gpr[0]&0xffffu);
            if (!result.launch_vu1_byte)
            {
                return {};
            }
            break;
        default: return {};
        }
        return result;
    }
    std::optional<std::uint32_t> value;
    switch (reg)
    {
    case 16: value = timed.clock.external.q.status; break;
    case 17: value = timed.registers.mac; break;
    case 18: value = timed.registers.clip; break;
    case 20: value = state.r; break;
    case 21: value = state.i; break;
    case 22: value = timed.clock.external.q.q; break;
    case 26: value = context.tpc; break;
    case 27: value = context.cmsar0; break;
    case 28: value = context.fbrst; break;
    case 29: value = context.vpu_stat; break;
    default: return {};
    }
    const auto mask = specified_vu_control_read_mask(reg);
    if (!value || !mask)
    {
        return {};
    }
    if (ins->gpr != 0)
    {
        gpr[0] = *value & *mask;
        gpr[1] = (gpr[0]&0x80000000u) != 0 ? 0xffffffffu : 0u;
        result.gpr = gpr;
    }
    return result;
}
}
