#pragma once

#include <ee_reference/vu_local_execution.hpp>
#include <ee_reference/vu_path1.hpp>

namespace ee_reference
{
struct s_vu_pending_store
{
    unsigned qword, mask;
    s_vu_vector value;
};

// A debug event is projected at a successful pair boundary. The
// caller owns interrupt delivery and any subsequent launch/resume.
struct s_vu_debug_event
{
    e_vu_unit unit;
    unsigned resume_pc, vpu_stat_stop_bits;
};

struct s_vu_micro_state
{
    s_vu_timed_state timed{};
    s_vu_control_cursor cursor{};
    std::uint32_t i{};
    unsigned previous_branch_gap_writes{};
    std::uint32_t r{};
    std::array<std::optional<s_vu_pending_store>,4> stores{};
    std::optional<e_vu_unit> store_unit{};
    s_vu_path1_state path1{};
    bool m_release{};
    std::optional<s_vu_debug_event> debug_after_delay{}, debug_stop{};
};

// Reject malformed public control snapshots before any elapsed time or
// memory publication. Ordinary state remains unit-neutral until an
// explicit unit-specific release or debug event has been recorded.
constexpr bool valid_vu_micro_control(const s_vu_micro_state& state,e_vu_unit unit)
{
    const bool vu1 = unit == e_vu_unit::vu1;
    if (!valid_vu_execution_unit(unit) || !valid_vu_control_cursor(state.cursor,vu1) ||
        (state.m_release && (vu1 || state.cursor.stopped || state.debug_after_delay ||
            state.debug_stop)) || (state.debug_after_delay && state.debug_stop))
    {
        return false;
    }
    const auto valid_event = [&](const s_vu_debug_event& event)
    {
        const unsigned shift = vu1 ? 8u : 0u;
        return event.unit == unit && (event.vpu_stat_stop_bits == (2u << shift) ||
            event.vpu_stat_stop_bits == (4u << shift));
    };
    return (!state.debug_after_delay ||
        (valid_event(*state.debug_after_delay) && state.cursor.after_delay &&
            *state.cursor.after_delay == state.debug_after_delay->resume_pc)) &&
        (!state.debug_stop || (valid_event(*state.debug_stop) &&
            state.cursor.stopped && state.cursor.pc == state.debug_stop->resume_pc));
}

// External publication follows the nominal four-cycle store latency.
// Keep mask/value rather than a whole stale destination snapshot;
// successive disjoint stores must not overwrite one another.
constexpr bool valid_vu_store_queue(const s_vu_micro_state& state,
    std::span<const s_vu_vector> memory, e_vu_unit unit)
{
    if (!valid_vu_execution_unit(unit) ||
        memory.size() != (unit == e_vu_unit::vu1 ? 1024u : 256u) ||
        (state.store_unit && *state.store_unit != unit))
    {
        return false;
    }
    for (const auto& store : state.stores)
    {
        if (store && (!state.store_unit || store->qword >= memory.size() ||
            store->mask == 0 || store->mask > 15))
        {
            return false;
        }
    }
    return true;
}

// Trusted retirement helper: the caller has validated the queue and memory span.
constexpr void retire_vu_stores(s_vu_micro_state& state,
    std::span<s_vu_vector> memory, unsigned cycles)
{
    for (unsigned n = 0; n < cycles && n < state.stores.size(); ++n)
    {
        if (const auto& store = state.stores[0])
        {
            memory[store->qword] = specified_vu_vector_write(memory[store->qword],
                store->value,store->mask,1);
        }
        for (unsigned i = 1; i < state.stores.size(); ++i)
        {
            state.stores[i-1] = state.stores[i];
        }
        state.stores.back().reset();
    }
    bool pending = false;
    for (const auto& store : state.stores)
    {
        pending |= store.has_value();
    }
    if (!pending)
    {
        state.store_unit.reset();
    }
}

// Use this instead of advance_vu_timed when advancing an integrated
// micro-state: register-only advancement cannot retire memory stores.
constexpr bool advance_vu_micro_memory(s_vu_micro_state& state,
    std::span<s_vu_vector> memory, e_vu_unit unit, unsigned cycles)
{
    if (!valid_vu_micro_control(state,unit) || !valid_vu_store_queue(state,memory,unit) ||
        !valid_vu_pending_writebacks(state.timed))
    {
        return false;
    }
    retire_vu_stores(state,memory,cycles);
    advance_vu_timed(state.timed,cycles);
    return true;
}

// Values are externally supplied snapshots valid at the eventual T
// stage. Absent values reject the corresponding instruction. This is
// not an autonomous VIF/GIF scheduler.
struct s_vu_external_inputs
{
    std::optional<std::uint32_t> top{}, itop{};
    e_vu_address_policy address_policy{e_vu_address_policy::canonical};
    std::optional<s_vu_path1_inputs> path1{};
    // Explicit enable snapshot and opt-in primary M-bit semantics.
    // Missing context preserves conservative rejection.
    std::optional<std::uint32_t> fbrst{};
    bool primary_m_release{};
};

// Scoped executable micro-pair reference, not an emulator. Only the
// explicitly handled instructions are accepted. The fixed local span
// and staged state make unsupported pairs transactional. Explicit
// D/T/M context permits bounded control effects, not autonomous
// interrupt delivery or VIF/GIF scheduling; arithmetic remains a candidate.
constexpr std::optional<s_vu_pair_clock_result> execute_vu_micro_pair(
    s_vu_micro_state& state, std::span<s_vu_vector> memory, e_vu_unit unit,
    std::uint32_t lower, std::uint32_t upper, bool observed_efu = false,
    const s_vu_external_inputs& external = {})
{
    const bool vu1 = unit == e_vu_unit::vu1;
    const auto control = specified_vu_pair_control(upper);
    const bool debug_bits = control.debug_break || control.debug_halt;
    if (state.cursor.stopped || state.debug_stop || state.path1.waiting_predecessor ||
        !control.reserved_zero || (debug_bits && !external.fbrst) ||
        (control.macro_release && (vu1 || !external.primary_m_release)) ||
        !valid_vu_micro_control(state,unit) ||
        (state.debug_after_delay && (debug_bits || control.macro_release || control.end)) ||
        !valid_vu_store_queue(state,memory,unit) || !valid_vu_pending_writebacks(state.timed) ||
        !valid_vu_execution_address_policy(external.address_policy))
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
    // EE-VU p.33: a literal is available to subsequent pairs. The
    // pinned historical triace sequence also consumes the previous I
    // in the upper half of a literal-loading pair. Evaluation below
    // reads staged.i before the new literal is committed.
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
    const bool kick = lo == "xgkick";
    if (kick && (!vu1 || !external.path1 ||
        state.path1.pending || (state.path1.published && !external.path1->busy) ||
        external.path1->identity <= state.path1.last_identity))
    {
        return {};
    }
    const bool efu = efu_index < efu_names.size();
    const auto debug_gate = specified_vu_debug_gate(unit,upper,external.fbrst.value_or(0));
    const bool debug_active = debug_gate.d || debug_gate.t;
    // Stop/release overlap and PATH1 completion ordering are not
    // established. Reject these cases rather than manufacture events.
    if ((debug_active && (state.m_release || kick || state.path1.pending ||
            state.path1.published)) ||
        (state.debug_after_delay && kick) ||
        (end && (kick || state.path1.pending || state.path1.published)))
    {
        return {};
    }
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
    // Determine the common T boundary using the same scheduling inputs
    // as the value executor. External memory retires on elapsed cycles.
    auto plan_clock = state.timed.clock;
    const auto placeholder = efu ? std::optional<s_vu_efu_result>{
        {0,efu_latencies[efu_index],false}} : std::nullopt;
    const auto plan = issue_vu_pair_clock(plan_clock,effects->ordinary,q_op,0,0,
        placeholder,waitp,vu1);
    if (!plan)
    {
        return {};
    }
    std::array<s_vu_vector,1024> published_copy{};
    std::span<s_vu_vector> published{published_copy.data(),memory.size()};
    bool pending = false;
    for (const auto& store : state.stores)
    {
        pending |= store.has_value();
    }
    if (memory_op || pending || kick)
    {
        for (unsigned n = 0; n < memory.size(); ++n)
        {
            published[n] = memory[n];
        }
    }
    retire_vu_stores(staged,published,plan->stall);
    // Source-observed ordered micro memory: older issued stores are
    // visible to a following micro load. This does NOT establish an
    // external bypass or physical LSU forwarding implementation.
    std::array<s_vu_vector,1024> memory_copy = published_copy;
    const std::span<s_vu_vector> local{memory_copy.data(),memory.size()};
    if (memory_op)
    {
        for (const auto& store : staged.stores)
        {
            if (store)
            {
                local[store->qword] = specified_vu_vector_write(local[store->qword],
                    store->value,store->mask,1);
            }
        }
    }
    std::optional<s_vu_branch_result> decision;
    std::optional<s_vu_pending_store> new_store;
    const auto issued = issue_vu_timed_values(staged.timed, *effects, q_op,
        efu ? std::optional<unsigned>{efu_latencies[efu_index]} : std::nullopt,
        waitp, vu1,
        [&](const s_vu_register_file& snapshot, std::uint32_t q, std::uint32_t p)
            -> std::optional<s_vu_pair_values>
        {
            s_vu_pair_values values{};
            const bool outer = up == "opmula" || up == "opmsub";
            const bool fixed = up.starts_with("itof") || up.starts_with("ftoi");
            const bool clip = up == "clip";
            const bool to_acc = up == "opmula" || up.starts_with("adda") ||
                up.starts_with("suba") || up.starts_with("mula") ||
                up.starts_with("madda") || up.starts_with("msuba");
            if (clip)
            {
                values.flags.clip_judgment = specified_vu_clip(0, snapshot.read_vf(fs),
                    snapshot.read_vf(ft)[3]);
            }
            else if (fixed)
            {
                const auto suffix = up.substr(4);
                const unsigned fractional = suffix == "0" ? 0u : suffix == "4" ? 4u :
                    suffix == "12" ? 12u : 15u;
                auto vector = snapshot.read_vf(ft);
                for (unsigned lane = 0; lane < 4; ++lane)
                {
                    if ((mask & (8u >> lane)) != 0)
                    {
                        const auto word = evaluate_vu_fixed_candidate(up.starts_with("itof"),
                            snapshot.read_vf(fs)[lane], fractional);
                        if (!word)
                        {
                            return {};
                        }
                        vector[lane] = *word;
                    }
                }
                if (ft != 0 && mask != 0)
                {
                    values.upper = s_vu_vf_value{ft, mask, vector};
                }
            }
            else if (up != "nop")
            {
                const bool absolute = up == "abs";
                const bool min = up.starts_with("mini");
                const bool max = up.starts_with("max");
                const auto dest = absolute ? ft : fd;
                const auto write_mask = outer ? 14u : mask;
                std::optional<s_vu_vector_result> result;
                if (outer)
                {
                    if (mask != 14u)
                    {
                        return {};
                    }
                    result = evaluate_vu_outer_candidate(up == "opmsub", snapshot.read_vf(fs),
                        snapshot.read_vf(ft), snapshot.acc, snapshot.read_vf(dest), mask,
                        dest, 0, 0);
                }
                else
                {
                    auto op = e_vu_vector_op::add;
                    if (absolute) { op = e_vu_vector_op::abs; }
                    else if (min) { op = e_vu_vector_op::mini; }
                    else if (max) { op = e_vu_vector_op::max; }
                    else if (up.starts_with("madd")) { op = e_vu_vector_op::madd; }
                    else if (up.starts_with("msub")) { op = e_vu_vector_op::msub; }
                    else if (up.starts_with("mul")) { op = e_vu_vector_op::mul; }
                    else if (up.starts_with("sub")) { op = e_vu_vector_op::sub; }
                    else if (!up.starts_with("add")) { return {}; }
                    auto operand = e_vu_operand::vector;
                    if (effects->reads_i || effects->reads_q)
                    {
                        operand = e_vu_operand::scalar;
                    }
                    else if (!absolute && up != "max")
                    {
                        const auto last = up.back();
                        switch (last)
                        {
                        case 'x': operand = e_vu_operand::x; break;
                        case 'y': operand = e_vu_operand::y; break;
                        case 'z': operand = e_vu_operand::z; break;
                        case 'w': operand = e_vu_operand::w; break;
                        default: break;
                        }
                    }
                    result = evaluate_vu_vector_candidate(op, operand,
                        snapshot.read_vf(fs), snapshot.read_vf(ft), effects->reads_q ? q : staged.i,
                        snapshot.acc, snapshot.read_vf(dest), write_mask, dest, 0, 0, to_acc);
                }
                if (!result)
                {
                    return {};
                }
                if (to_acc)
                {
                    // Forward the rounded candidate; hidden ACC precision
                    // and physical accumulator writeback are not modeled.
                    values.acc = result->value;
                }
                else if (dest != 0 && write_mask != 0)
                {
                    values.upper = s_vu_vf_value{dest, write_mask, result->value};
                }
                if (!absolute && !min && !max)
                {
                    values.flags.fmac = s_vu_arithmetic_flags{result->mac, result->status};
                }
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
            if (lo == "fcset")
            {
                values.flags.clip_set = lower & 0xffffffu;
            }
            else if (lo == "fsset")
            {
                if (values.flags.fmac)
                {
                    return {}; // same-pair current/sticky priority needs evidence
                }
                values.flags.status_set = (lower & 0x7ffu) | ((lower >> 10u) & 0x800u);
            }
            else if (lo == "fcand" || lo == "fceq" || lo == "fcor")
            {
                const auto immediate = lower & 0xffffffu;
                const bool result = lo == "fcand" ? (snapshot.clip & immediate) != 0 :
                    lo == "fceq" ? snapshot.clip == immediate :
                    (snapshot.clip | immediate) == 0xffffffu;
                set_vi(1, static_cast<std::uint16_t>(result));
            }
            else if (lo == "fcget")
            {
                set_vi(lt, static_cast<std::uint16_t>(specified_vu_fcget(snapshot.clip)));
            }
            else if (lo == "fmand" || lo == "fmeq" || lo == "fmor")
            {
                const unsigned source = snapshot.read_vi(ls);
                const auto result = lo == "fmand" ? snapshot.mac & source :
                    lo == "fmeq" ? static_cast<unsigned>(snapshot.mac == source) :
                    snapshot.mac | source;
                set_vi(lt, static_cast<std::uint16_t>(result));
            }
            else if (lo == "fsand" || lo == "fseq" || lo == "fsor")
            {
                const auto immediate = (lower & 0x7ffu) | ((lower >> 10u) & 0x800u);
                const auto result = lo == "fsand" ? snapshot.status & immediate :
                    lo == "fseq" ? static_cast<unsigned>(snapshot.status == immediate) :
                    snapshot.status | immediate;
                set_vi(lt, static_cast<std::uint16_t>(result));
            }
            else if (branch)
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
                    offset_form ? imm11 : 0, {}, false, external.address_policy);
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
                    if (lm != 0)
                    {
                        new_store = s_vu_pending_store{result->qword,lm,local[result->qword]};
                    }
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
            else if (kick)
            {
                // Prior stores must already be externally visible at
                // the common T stage. Do not silently insert a stall:
                // the primary manual requires software spacing.
                if (staged.store_unit || !request_vu_path1(staged.path1,published,
                    snapshot.read_vi(ls),*external.path1))
                {
                    return {};
                }
            }
            else if (lo == "rinit" || lo == "rxor")
            {
                const auto word = snapshot.read_vf(ls)[extract_bits(lower, {21,2})];
                staged.r = lo == "rinit" ? specified_vu_rinit(word) : specified_vu_rxor(staged.r, word);
            }
            else if (lo == "rget" || lo == "rnext")
            {
                if (lo == "rnext")
                {
                    staged.r = specified_vu_rnext(staged.r);
                }
                const auto word = specified_vu_rget(staged.r);
                set_vf(lt, {word,word,word,word});
            }
            else if (lo == "xitop" || lo == "xtop")
            {
                const auto input = lo == "xitop" ? external.itop : external.top;
                if (!input || (lo == "xtop" && *input > 0x3ffu))
                {
                    return {};
                }
                set_vi(lt, static_cast<std::uint16_t>(lo == "xitop" ?
                    specified_xitop(unit, *input) : *input));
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
    if (!issued || issued->stall != plan->stall)
    {
        return {};
    }
    const auto debug = project_vu_debug_stop(staged.cursor,unit,upper,
        external.fbrst.value_or(0),decision);
    if (!debug || !retire_vu_control_pair(staged.cursor, vu1, decision, end))
    {
        return {};
    }
    if (staged.debug_after_delay)
    {
        staged.debug_stop = staged.debug_after_delay;
        staged.debug_after_delay.reset();
        staged.cursor.stopped = true;
    }
    else if (debug->interrupt_request)
    {
        if (!debug->resume_pc)
        {
            return {};
        }
        const s_vu_debug_event event{unit,*debug->resume_pc,debug->vpu_stat_stop_bits};
        if (debug->delay_pair)
        {
            staged.debug_after_delay = event;
        }
        else
        {
            staged.debug_stop = event;
            staged.cursor.stopped = true;
        }
    }
    // This is the manual-defined VU0 release latch. It is not a
    // fetched-bit sample or a claim about EE arbitration timing.
    staged.m_release = !staged.cursor.stopped &&
        (staged.m_release || control.macro_release);
    if (literal)
    {
        staged.i = lower;
    }
    staged.previous_branch_gap_writes = effects->branch_gap_writes;
    if (new_store)
    {
        staged.stores.back() = new_store;
        staged.store_unit = unit;
    }
    retire_vu_stores(staged,published,1);
    if (memory_op || pending)
    {
        for (unsigned n = 0; n < memory.size(); ++n)
        {
            memory[n] = published[n];
        }
    }
    state = staged;
    return issued;
}
}
