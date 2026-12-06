#pragma once

#include <ee_reference/vu_local_execution.hpp>

namespace ee_reference
{
struct s_vu_micro_state
{
    s_vu_timed_state timed{};
    s_vu_control_cursor cursor{};
    std::uint32_t i{};
    unsigned previous_branch_gap_writes{};
};

// Scoped executable micro-pair reference, not an emulator. Only the
// explicitly handled instructions are accepted. The fixed local span
// and staged state make unsupported pairs transactional. No D/T/M
// control, ACC/flag-dependent upper operations or external VIF/GIF.
constexpr std::optional<s_vu_pair_clock_result> execute_vu_micro_pair(
    s_vu_micro_state& state, std::span<s_vu_vector> memory, e_vu_unit unit,
    std::uint32_t lower, std::uint32_t upper, bool observed_efu = false)
{
    const bool vu1 = unit == e_vu_unit::vu1;
    if (state.cursor.stopped || (upper & 0x38000000u) != 0 ||
        memory.size() != (vu1 ? 1024u : 256u))
    {
        return {};
    }
    const auto effects = project_vu_pair_dependencies(lower, upper, unit, state.cursor.end_pending);
    if (!effects)
    {
        return {};
    }
    const auto pair = decode_vu_pair(lower, upper);
    const auto up = pair.upper.instruction->name;
    const bool literal = pair.lower.status == e_selector_status::literal;
    const auto lo = literal ? std::string_view{} : pair.lower.instruction->name;
    const auto mask = extract_bits(upper, {21,4});
    const auto fs = extract_bits(upper, {11,5});
    const auto ft = extract_bits(upper, {16,5});
    const auto fd = extract_bits(upper, {6,5});
    const auto ls = extract_bits(lower, {11,5});
    const auto lt = extract_bits(lower, {16,5});
    const auto ld = extract_bits(lower, {6,5});
    const auto lm = extract_bits(lower, {21,4});
    const auto imm11 = static_cast<int>(sign_extend(lower & 0x7ffu, 11));
    const bool end = (upper & 0x40000000u) != 0;
    // Same-pair use of I while loading a literal is intentionally
    // refused; p.33 documents use by the following instruction.
    if (literal && effects->reads_i)
    {
        return {};
    }
    constexpr std::array<std::string_view, 10> branch_names{
        "b","bal","jr","jalr","ibeq","ibne","ibgez","ibgtz","iblez","ibltz"};
    constexpr std::array<std::string_view, 10> memory_names{
        "lq","lqd","lqi","sq","sqd","sqi","ilw","ilwr","isw","iswr"};
    constexpr std::array<std::string_view, 13> efu_names{
        "eatan","eatanxy","eatanxz","eexp","eleng","ercpr","erleng",
        "ersadd","ersqrt","esadd","esin","esqrt","esum"};
    constexpr std::array<unsigned, 13> efu_latencies{54,54,54,44,18,12,24,18,18,11,29,12,12};
    const auto find = [](auto const& names, std::string_view name)
    {
        unsigned index = 0;
        for (; index < names.size() && names[index] != name; ++index)
        {
        }
        return index;
    };
    const auto branch_index = find(branch_names, lo);
    const auto memory_index = find(memory_names, lo);
    const auto efu_index = find(efu_names, lo);
    const bool branch = branch_index < branch_names.size();
    const bool memory_op = memory_index < memory_names.size();
    const bool efu = efu_index < efu_names.size();
    if (branch && (state.cursor.after_delay || state.cursor.end_pending || end ||
        (branch_index >= 4 && (state.previous_branch_gap_writes & effects->ordinary.vi_reads) != 0)))
    {
        return {};
    }
    auto q_op = e_vu_q_lower::other;
    if (lo == "div") { q_op = e_vu_q_lower::div; }
    else if (lo == "sqrt") { q_op = e_vu_q_lower::sqrt; }
    else if (lo == "rsqrt") { q_op = e_vu_q_lower::rsqrt; }
    else if (lo == "waitq") { q_op = e_vu_q_lower::waitq; }
    const bool waitp = lo == "waitp";
    auto staged = state;
    std::array<s_vu_vector, 1024> memory_copy{};
    const std::span<s_vu_vector> local{memory_copy.data(), memory.size()};
    if (memory_op)
    {
        for (unsigned n = 0; n < memory.size(); ++n)
        {
            local[n] = memory[n];
        }
    }
    std::optional<s_vu_branch_result> decision;
    std::optional<unsigned> touched_memory;
    const auto issued = issue_vu_timed_values(staged.timed, *effects, q_op,
        efu ? std::optional<unsigned>{efu_latencies[efu_index]} : std::nullopt,
        waitp, vu1,
        [&](const s_vu_register_file& snapshot, std::uint32_t, std::uint32_t p)
            -> std::optional<s_vu_pair_values>
        {
            s_vu_pair_values values{};
            if (up == "abs" || up.starts_with("max") || up.starts_with("mini"))
            {
                const bool absolute = up == "abs";
                const auto op = absolute ? e_vu_vector_op::abs :
                    up.starts_with("max") ? e_vu_vector_op::max : e_vu_vector_op::mini;
                const auto dest = absolute ? ft : fd;
                auto operand = e_vu_operand::vector;
                if (up == "maxi" || up == "minii")
                {
                    operand = e_vu_operand::scalar;
                }
                else if (up != "max" && up != "mini" && !absolute)
                {
                    const auto component = up.back();
                    operand = component == 'x' ? e_vu_operand::x :
                        component == 'y' ? e_vu_operand::y :
                        component == 'z' ? e_vu_operand::z : e_vu_operand::w;
                }
                const auto result = evaluate_vu_vector_candidate(op, operand,
                    snapshot.read_vf(fs), snapshot.read_vf(ft), staged.i,
                    snapshot.acc, snapshot.read_vf(dest), mask, dest, 0, 0);
                if (!result)
                {
                    return {};
                }
                if (dest != 0 && mask != 0)
                {
                    values.upper = s_vu_vf_value{dest, mask, result->value};
                }
            }
            else if (up != "nop")
            {
                return {};
            }
            if (literal)
            {
                return values;
            }
            const auto set_vi = [&](unsigned reg, std::uint16_t word)
            {
                if (reg != 0)
                {
                    values.vi = s_vu_vi_value{reg, word};
                }
            };
            const auto set_vf = [&](unsigned reg, const s_vu_vector& word)
            {
                if (reg != 0 && lm != 0)
                {
                    values.lower = s_vu_vf_value{reg, lm, word};
                }
            };
            if (branch)
            {
                auto regs = snapshot;
                const auto op = static_cast<e_vu_branch_op>(branch_index);
                decision = execute_vu_local_branch(regs, vu1, op, staged.cursor.pc,
                    branch_index < 2 ? 0u : ls, branch_index == 0 || branch_index == 2 ||
                    branch_index >= 6 ? 0u : lt,
                    branch_index == 2 || branch_index == 3 ? 0 : imm11);
                if (!decision)
                {
                    return {};
                }
                if (decision->link)
                {
                    set_vi(lt, *decision->link);
                }
            }
            else if (memory_op)
            {
                auto regs = snapshot;
                const bool vector_store = memory_index >= 3 && memory_index <= 5;
                const bool vector_load = memory_index <= 2;
                const bool offset_form = memory_index == 0 || memory_index == 3 ||
                    memory_index == 6 || memory_index == 8;
                const auto op = static_cast<e_vu_memory_op>(memory_index);
                const auto result = execute_vu_local_memory(regs, local, vu1, op,
                    vector_store ? lt : ls, vector_store ? ls : lt, lm,
                    offset_form ? imm11 : 0);
                if (!result)
                {
                    return {};
                }
                if (vector_load)
                {
                    set_vf(lt, regs.read_vf(lt));
                }
                if (effects->vi_writes != 0)
                {
                    const auto index = static_cast<unsigned>(std::countr_zero(effects->vi_writes));
                    set_vi(index, regs.read_vi(index));
                }
                if (vector_store || memory_index >= 8)
                {
                    touched_memory = result->qword;
                }
            }
            else if (efu)
            {
                const auto op = static_cast<e_vu_efu_op>(efu_index);
                const auto source = snapshot.read_vf(ls);
                const auto component = extract_bits(lower, {21,2});
                values.efu = observed_efu ? evaluate_vu_efu_observed_candidate(op, source, component, vu1) :
                    evaluate_vu_efu_candidate(op, source, component, vu1);
            }
            else if (q_op == e_vu_q_lower::div || q_op == e_vu_q_lower::sqrt ||
                q_op == e_vu_q_lower::rsqrt)
            {
                values.q_a = snapshot.read_vf(ls)[extract_bits(lower, {21,2})];
                values.q_b = snapshot.read_vf(lt)[extract_bits(lower, {23,2})];
            }
            else if (q_op == e_vu_q_lower::waitq || waitp)
            {
                // Synchronization handled by shared issue clock.
            }
            else if (lo == "move" || lo == "mr32" || lo == "mfp" || lo == "mfir")
            {
                auto vector = snapshot.read_vf(ls);
                if (lo == "mr32")
                {
                    vector = {vector[1],vector[2],vector[3],vector[0]};
                }
                else if (lo == "mfp" || lo == "mfir")
                {
                    const auto word = lo == "mfp" ? p : static_cast<std::uint32_t>(
                        sign_extend(snapshot.read_vi(ls),16));
                    vector = {word,word,word,word};
                }
                set_vf(lt, vector);
            }
            else if (lo == "mtir")
            {
                set_vi(lt, static_cast<std::uint16_t>(snapshot.read_vf(ls)[extract_bits(lower,{21,2})]));
            }
            else
            {
                constexpr std::array<std::string_view, 7> names{
                    "iadd","isub","iand","ior","iaddi","iaddiu","isubiu"};
                const auto index = find(names, lo);
                if (index >= names.size())
                {
                    return {};
                }
                const auto op = static_cast<e_vu_integer_op>(index);
                const auto dest = index >= 4 ? lt : ld;
                const auto rhs = index == 4 ? static_cast<int>(sign_extend(ld,5)) :
                    index >= 5 ? static_cast<int>((lower & 0x7ffu) | ((lower >> 10u) & 0x7800u)) :
                    static_cast<int>(snapshot.read_vi(lt));
                const auto result = specified_vu_integer(op, snapshot.read_vi(ls), rhs, dest);
                if (!result)
                {
                    return {};
                }
                set_vi(dest, *result);
            }
            return values;
        });
    if (!issued || !retire_vu_control_pair(staged.cursor, vu1, decision, end))
    {
        return {};
    }
    if (literal)
    {
        staged.i = lower;
    }
    staged.previous_branch_gap_writes = effects->branch_gap_writes;
    if (touched_memory)
    {
        memory[*touched_memory] = local[*touched_memory];
    }
    state = staged;
    return issued;
}
}
