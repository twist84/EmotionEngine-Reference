#pragma once

#include <ee_reference/vu_state.hpp>

#include <expected>
#include <span>

namespace ee_reference
{
struct s_vu_register_file
{
    std::array<s_vu_vector, 32> vf{};
    std::array<std::uint16_t, 16> vi{};
    s_vu_vector acc{};
    unsigned mac{}, status{}, clip{};

    // Trusted raw register accessors: callers supply in-range decoded indices.
    constexpr s_vu_vector read_vf(unsigned index) const
    {
        return index == 0 ? specified_vf0 : vf[index];
    }

    constexpr std::uint16_t read_vi(unsigned index) const
    {
        return index == 0 ? 0 : vi[index];
    }

    constexpr void write_vi(unsigned index, std::uint16_t value)
    {
        if (index != 0)
        {
            vi[index] = value;
        }
    }
};

// Separate canonical primary mapping from source-observed aliases.
// Raw effective addresses are qwords before physical address reduction.
enum class e_vu_address_policy { canonical, observed_wrap };

constexpr bool valid_vu_execution_unit(e_vu_unit unit)
{
    return unit == e_vu_unit::vu0 || unit == e_vu_unit::vu1;
}

constexpr bool valid_vu_execution_address_policy(e_vu_address_policy policy)
{
    return policy == e_vu_address_policy::canonical || policy == e_vu_address_policy::observed_wrap;
}
enum class e_vu_address_region { local, vu1_vf, vu1_vi, vu1_control, reserved, unresolved };
struct s_vu_memory_address
{
    e_vu_address_region region;
    unsigned index, byte_address;
    bool alias;
};

constexpr s_vu_memory_address project_vu_memory_address(e_vu_unit unit, int qword,
    e_vu_address_policy policy = e_vu_address_policy::canonical)
{
    using region = e_vu_address_region;
    if (!valid_vu_execution_unit(unit) || !valid_vu_execution_address_policy(policy))
    {
        return {region::unresolved, 0, 0, false};
    }
    const bool vu1 = unit == e_vu_unit::vu1;
    const unsigned size = vu1 ? 1024u : 256u;
    if (qword >= 0 && static_cast<unsigned>(qword) < size)
    {
        return {region::local, static_cast<unsigned>(qword), static_cast<unsigned>(qword) * 16u, false};
    }
    if (!vu1 && qword >= 0x400 && qword < 0x440)
    {
        const auto index = static_cast<unsigned>(qword - 0x400);
        const auto bank = index < 32 ? region::vu1_vf : index < 48 ? region::vu1_vi :
            index == 48 || index == 49 || index == 50 || (index >= 52 && index <= 55) ||
            index == 58 ? region::vu1_control : region::reserved;
        return {bank, index < 32 ? index : index < 48 ? index - 32 : index - 48,
            static_cast<unsigned>(qword) * 16u, false};
    }
    if (policy == e_vu_address_policy::observed_wrap)
    {
        const unsigned raw = static_cast<unsigned>(qword) & 0xfffu;
        // The pinned VU0 native micro implementation rejects the
        // entire bit-14 window; do not convert it into local memory.
        if (vu1 || (raw & 0x400u) == 0)
        {
            const unsigned index = raw & (size - 1u);
            return {region::local, index, index * 16u, true};
        }
    }
    return {region::unresolved, 0, 0, false};
}

// EE-VU pp.221-222: caller supplies stopped-state evidence and
// physical register snapshots, not forwarded microinstruction state.
// Control words are explicit snapshots (including TPC); unknown
// control side effects are not inferred from their memory layout.
struct s_vu1_aperture
{
    s_vu_register_file registers{};
    std::array<std::optional<std::uint32_t>, 16> control{};
    bool vu1_stopped{}, gif_stopped{};
};

constexpr std::optional<s_vu_vector> read_vu1_aperture(
    const s_vu1_aperture& aperture, const s_vu_memory_address& address)
{
    using region = e_vu_address_region;
    if (!aperture.vu1_stopped || address.alias)
    {
        return {};
    }
    if (address.region == region::vu1_vf && address.index < 32)
    {
        return aperture.registers.read_vf(address.index);
    }
    if (address.region == region::vu1_vi && address.index < 16)
    {
        return s_vu_vector{aperture.registers.read_vi(address.index),0,0,0};
    }
    if (address.region == region::vu1_control && address.index < 16 &&
        aperture.gif_stopped && aperture.control[address.index])
    {
        return s_vu_vector{*aperture.control[address.index],0,0,0};
    }
    return {};
}

constexpr bool write_vu1_aperture(s_vu1_aperture& aperture,
    const s_vu_memory_address& address, const s_vu_vector& value, unsigned mask)
{
    using region = e_vu_address_region;
    if (!aperture.vu1_stopped || address.alias || mask > 15)
    {
        return false;
    }
    if (address.region == region::vu1_vf && address.index < 32)
    {
        if (address.index != 0)
        {
            aperture.registers.vf[address.index] = specified_vu_vector_write(
                aperture.registers.read_vf(address.index), value, mask, address.index);
        }
        return true;
    }
    // Only the documented low 16-bit field is supported. Reject
    // writes selecting the padding rather than guessing bus behavior.
    if (address.region == region::vu1_vi && address.index < 16 && (mask & 7u) == 0)
    {
        if ((mask & 8u) != 0)
        {
            aperture.registers.write_vi(address.index, static_cast<std::uint16_t>(value[0]));
        }
        return true;
    }
    // Control writes need individually established side effects.
    return false;
}

// Explicit architectural x/y/z/w words, not host byte layout.
enum class e_vu_memory_op { lq, lqd, lqi, sq, sqd, sqi, ilw, ilwr, isw, iswr };
enum class e_vu_memory_error { invalid_operand, invalid_memory_size, outside_local, e_delay, aperture_context };

struct s_vu_memory_result
{
    unsigned qword, byte_offset, latency;
    bool vf_discarded;
    e_vu_address_region region{e_vu_address_region::local};
};

// The supplied span represents only the local VU data memory. Reject
// other addresses by default; explicit observed_wrap opts into the
// source-derived local alias projection. Canonical nonlocal access
// requires an explicitly supplied stopped-unit snapshot. This helper
// projects an untimed transfer; callers own physical publication. Operands are decoded register indices and signed Imm11.
// The upper destination, if present, suppresses the entire lower VF
// write on register identity, including disjoint masks.
constexpr std::expected<s_vu_memory_result, e_vu_memory_error> execute_vu_local_memory(
    s_vu_register_file& regs, std::span<s_vu_vector> memory, bool vu1,
    e_vu_memory_op op, unsigned base, unsigned data, unsigned mask,
    int offset = 0, std::optional<unsigned> upper_destination = {}, bool e_delay = false,
    e_vu_address_policy policy = e_vu_address_policy::canonical,
    s_vu1_aperture* aperture = nullptr)
{
    using o = e_vu_memory_op;
    using err = e_vu_memory_error;
    if (e_delay)
    {
        return std::unexpected(err::e_delay);
    }
    if (memory.size() != (vu1 ? 1024u : 256u))
    {
        return std::unexpected(err::invalid_memory_size);
    }
    const bool load_vector = op == o::lq || op == o::lqd || op == o::lqi;
    const bool store_vector = op == o::sq || op == o::sqd || op == o::sqi;
    const bool load_integer = op == o::ilw || op == o::ilwr;
    const bool store_integer = op == o::isw || op == o::iswr;
    const bool immediate = op == o::lq || op == o::sq || op == o::ilw || op == o::isw;
    const bool pre = op == o::lqd || op == o::sqd;
    const bool post = op == o::lqi || op == o::sqi;
    if (!valid_vu_execution_address_policy(policy) ||
        (!load_vector && !store_vector && !load_integer && !store_integer) ||
        base >= 16 || data >= ((load_vector || store_vector) ? 32u : 16u) ||
        mask > 15 || (load_integer && std::popcount(mask) != 1) ||
        (immediate ? (offset < -1024 || offset > 1023) : offset != 0) ||
        (upper_destination && *upper_destination >= 32))
    {
        return std::unexpected(err::invalid_operand);
    }
    const auto old_base = regs.read_vi(base);
    // VI0 is immutable even when used as an auto-update base.
    const auto pre_base = static_cast<std::uint16_t>(
        pre && base != 0 ? old_base - 1u : old_base);
    // The pinned VU0 address calculator subtracts before checking
    // VI0 writeback; VU1's interpreter reads VI0 after the discarded
    // decrement. Preserve the canonical bounded behavior by default.
    const int address = pre && base == 0 && !vu1 &&
        policy == e_vu_address_policy::observed_wrap ? -1 :
        static_cast<int>(pre_base) + offset;
    const auto mapped = project_vu_memory_address(vu1 ? e_vu_unit::vu1 : e_vu_unit::vu0, address, policy);
    const bool local = mapped.region == e_vu_address_region::local;
    if (!local && (!aperture || mapped.region == e_vu_address_region::unresolved ||
        mapped.region == e_vu_address_region::reserved))
    {
        return std::unexpected(err::outside_local);
    }
    const auto qword = mapped.index;
    const auto vector_input = store_vector ? regs.read_vf(data) : s_vu_vector{};
    const auto integer_input = store_integer ? regs.read_vi(data) : std::uint16_t{0};
    const bool discard = load_vector &&
        (data == 0 || (upper_destination && *upper_destination == data));
    s_vu_vector value{};
    if (local)
    {
        value = memory[qword];
    }
    else
    {
        const auto read = read_vu1_aperture(*aperture,mapped);
        if (!read)
        {
            return std::unexpected(err::aperture_context);
        }
        value = *read;
        if ((store_vector || store_integer) &&
            !write_vu1_aperture(*aperture,mapped,store_vector ? vector_input :
                s_vu_vector{integer_input,integer_input,integer_input,integer_input},mask))
        {
            return std::unexpected(err::aperture_context);
        }
    }
    if (pre)
    {
        regs.write_vi(base, pre_base);
    }
    if (load_vector && !discard)
    {
        regs.vf[data] = specified_vu_vector_write(regs.read_vf(data), value, mask, data);
    }
    if (local && store_vector)
    {
        memory[qword] = specified_vu_vector_write(memory[qword], vector_input, mask, 1);
    }
    if (load_integer)
    {
        for (unsigned lane = 0; lane < 4; ++lane)
        {
            if ((mask & (8u >> lane)) != 0)
            {
                regs.write_vi(data, static_cast<std::uint16_t>(value[lane]));
            }
        }
    }
    if (local && store_integer)
    {
        for (unsigned lane = 0; lane < 4; ++lane)
        {
            if ((mask & (8u >> lane)) != 0)
            {
                memory[qword][lane] = integer_input;
            }
        }
    }
    if (post)
    {
        regs.write_vi(base, static_cast<std::uint16_t>(old_base + 1u));
    }
    return s_vu_memory_result{mapped.byte_address / 16u, mapped.byte_address, 4, discard, mapped.region};
}

enum class e_vu_branch_op { b, bal, jr, jalr, ibeq, ibne, ibgez, ibgtz, iblez, ibltz };

struct s_vu_branch_result
{
    bool taken;
    unsigned delay_pc, next_pc;
    std::optional<std::uint16_t> link;
};

// Local microprogram branch projection. PC is a byte offset, VI
// indirect targets and links are pair indices. Caller must establish
// branch operand readiness and execute exactly one delay pair.
// Out-of-range targets/links and nested delay branches are not inferred.
constexpr std::optional<s_vu_branch_result> execute_vu_local_branch(
    s_vu_register_file& regs, bool vu1, e_vu_branch_op op, unsigned pc,
    unsigned source = 0, unsigned target_or_link = 0, int offset = 0,
    bool in_delay = false)
{
    using o = e_vu_branch_op;
    const unsigned size = vu1 ? 16384u : 4096u;
    const bool indirect = op == o::jr || op == o::jalr;
    const bool link = op == o::bal || op == o::jalr;
    if (in_delay || pc >= size || pc % 8u != 0 || pc + 16u >= size ||
        source >= 16 || target_or_link >= 16 ||
        (indirect ? offset != 0 : offset < -1024 || offset > 1023))
    {
        return {};
    }
    const auto a = regs.read_vi(source);
    const auto b = regs.read_vi(target_or_link);
    const bool negative = (a & 0x8000u) != 0;
    bool taken = false;
    switch (op)
    {
    case o::b: case o::bal: case o::jr: case o::jalr: taken = true; break;
    case o::ibeq: taken = a == b; break;
    case o::ibne: taken = a != b; break;
    case o::ibgez: taken = !negative; break;
    case o::ibgtz: taken = !negative && a != 0; break;
    case o::iblez: taken = negative || a == 0; break;
    case o::ibltz: taken = negative; break;
    default: return {};
    }
    const int target = indirect ? static_cast<int>(a) * 8 :
        static_cast<int>(pc + 8u) + offset * 8;
    if (taken && (target < 0 || static_cast<unsigned>(target) >= size))
    {
        return {};
    }
    const auto saved = static_cast<std::uint16_t>((pc + 16u) / 8u);
    if (link)
    {
        regs.write_vi(target_or_link, saved);
    }
    return s_vu_branch_result{taken, pc + 8u, taken ? static_cast<unsigned>(target) : pc + 16u,
        link ? std::optional<std::uint16_t>{saved} : std::nullopt};
}

// Explicit operand effects: these are architectural lane masks, not
// a claim that the partial selector observations cover every opcode.
struct s_vu_pair_dependencies
{
    std::array<unsigned, 32> upper_reads{}, lower_reads{};
    std::array<unsigned, 32> upper_writes{}, lower_writes{};
    unsigned vi_reads{}, vi_load_writes{};
};

struct s_vu_pair_clock
{
    s_vu_external_pipeline external{};
    std::array<std::array<unsigned, 4>, 32> vf_remaining{};
    std::array<unsigned, 16> vi_remaining{};
};

constexpr void advance_vu_register_dependencies(s_vu_pair_clock& clock, unsigned cycles)
{
    const auto elapse = [cycles](unsigned& remaining)
    {
        remaining = remaining > cycles ? remaining - cycles : 0;
    };
    for (auto& reg : clock.vf_remaining)
    {
        for (auto& lane : reg)
        {
            elapse(lane);
        }
    }
    for (auto& reg : clock.vi_remaining)
    {
        elapse(reg);
    }
}

constexpr void advance_vu_pair_clock(s_vu_pair_clock& clock, unsigned cycles)
{
    advance_vu_register_dependencies(clock, cycles);
    advance_vu_external(clock.external, cycles);
}

struct s_vu_pair_clock_result
{
    unsigned stall;
    std::uint32_t q, p;
    std::array<unsigned, 32> lower_discarded{};
};

// Integrate the documented ordinary-register RAW interlock with Q/P.
// Inputs describe actual decoded effects and arithmetic operands sampled
// at the eventual T stage; callers must resolve values independently.
// A successful issue consumes one cycle after the common stalled T
// stage. Results report visibility AT issue, not after that cycle.
// Only four-cycle ordinary VF and VI memory write readiness is modeled.
constexpr std::optional<s_vu_pair_clock_result> issue_vu_pair_clock(
    s_vu_pair_clock& clock, const s_vu_pair_dependencies& effects,
    e_vu_q_lower q_op, std::uint32_t a, std::uint32_t b,
    std::optional<s_vu_efu_result> efu, bool waitp, bool vu1,
    unsigned other_stall = 0)
{
    if ((effects.vi_reads | effects.vi_load_writes) > 0xffffu)
    {
        return {};
    }
    unsigned stall = other_stall;
    for (unsigned reg = 0; reg < 32; ++reg)
    {
        const auto read = effects.upper_reads[reg] | effects.lower_reads[reg];
        if ((read | effects.upper_writes[reg] | effects.lower_writes[reg]) > 15u)
        {
            return {};
        }
        if (reg == 0)
        {
            continue;
        }
        for (unsigned lane = 0; lane < 4; ++lane)
        {
            const auto remaining = clock.vf_remaining[reg][lane];
            if ((read & (8u >> lane)) != 0 && remaining > stall)
            {
                stall = remaining;
            }
        }
    }
    for (unsigned reg = 1; reg < 16; ++reg)
    {
        if ((effects.vi_reads & (1u << reg)) != 0 && clock.vi_remaining[reg] > stall)
        {
            stall = clock.vi_remaining[reg];
        }
    }
    // External resource stalls and ordinary RAW stalls are concurrent,
    // not added together. No mutation on invalid external operation.
    auto staged = clock;
    const auto external = issue_vu_external_pair(staged.external, q_op, a, b, efu, waitp, vu1, stall);
    if (!external)
    {
        return {};
    }
    advance_vu_register_dependencies(staged, external->stall);
    s_vu_pair_clock_result result{external->stall, external->q, external->p, {}};
    for (unsigned reg = 1; reg < 32; ++reg)
    {
        const auto upper = effects.upper_writes[reg];
        const auto lower = effects.lower_writes[reg];
        // Same-pair upper priority is whole-register, not lane overlap.
        if (upper != 0)
        {
            result.lower_discarded[reg] = lower;
        }
        const auto winner = upper != 0 ? upper : lower;
        for (unsigned lane = 0; lane < 4; ++lane)
        {
            if ((winner & (8u >> lane)) != 0)
            {
                staged.vf_remaining[reg][lane] = specified_vu_fmac_read_spacing;
            }
        }
    }
    for (unsigned reg = 1; reg < 16; ++reg)
    {
        if ((effects.vi_load_writes & (1u << reg)) != 0)
        {
            staged.vi_remaining[reg] = 4;
        }
    }
    advance_vu_pair_clock(staged, 1);
    clock = staged;
    return result;
}

// Ordinary register effects projected from the pinned operand inventory.
// This is a source-described projection; fixed-field and unit constraints
// are enforced only where independently documented. No completeness claim
// about special registers, flags, external units or physical legality.
struct s_vu_decoded_dependencies
{
    s_vu_pair_dependencies ordinary{};
    unsigned vi_writes{};
    unsigned branch_gap_writes{};
    bool reads_q{}, reads_p{}, reads_i{}, writes_i{};
};

constexpr std::optional<s_vu_decoded_dependencies> project_vu_pair_dependencies(
    std::uint32_t lower, std::uint32_t upper, e_vu_unit unit, bool e_delay = false)
{
    if (!valid_vu_execution_unit(unit))
    {
        return {};
    }
    const auto pair = decode_vu_pair(lower, upper);
    s_vu_decoded_dependencies result{};
    const auto lane_mask = [](std::string_view components)
    {
        unsigned mask = 0;
        for (const auto component : components)
        {
            switch (component)
            {
            case 'x': mask |= 8; break;
            case 'y': mask |= 4; break;
            case 'z': mask |= 2; break;
            case 'w': mask |= 1; break;
            default: break;
            }
        }
        return mask;
    };
    const auto project = [&](s_decoded decoded, bool is_upper)
    {
        if (decoded.status == e_selector_status::literal && !is_upper)
        {
            result.writes_i = true;
            return true;
        }
        if (!decoded.instruction ||
            specified_encoding_fields(*decoded.instruction, decoded.raw) == e_spec_constraint::outside ||
            specified_vu_operand_fields(*decoded.instruction, decoded.raw) == e_spec_constraint::outside ||
            specified_vu_vi_range(*decoded.instruction, decoded.raw) == e_spec_constraint::outside ||
            specified_vu_unit(*decoded.instruction, unit) == e_spec_constraint::outside ||
            specified_vu_e_delay(*decoded.instruction, e_delay) == e_spec_constraint::outside)
        {
            return false;
        }
        const auto& ins = *decoded.instruction;
        const auto name = ins.name;
        const auto mask = vu_destination_mask(decoded.raw, ins).value_or(15);
        auto& reads = is_upper ? result.ordinary.upper_reads : result.ordinary.lower_reads;
        auto& writes = is_upper ? result.ordinary.upper_writes : result.ordinary.lower_writes;
        for (const auto& operand : instruction_operands(ins))
        {
            const bool read = operand.access == e_access::read || operand.access == e_access::read_write;
            const bool write = operand.access == e_access::write || operand.access == e_access::read_write ||
                operand.access == e_access::masked_write || operand.access == e_access::write_xyz;
            if (operand.kind == e_operand_kind::vf || operand.kind == e_operand_kind::vf_component)
            {
                const auto reg = extract_operand(decoded.raw, operand);
                if (reg >= 32)
                {
                    return false;
                }
                unsigned lanes = mask;
                if (const auto component = operand_component(decoded.raw, operand))
                {
                    lanes = lane_mask(std::string_view(&*component, 1));
                }
                else if (!operand.components.empty())
                {
                    lanes = lane_mask(operand.components);
                }
                else if (name == "opmula" || name == "opmsub" || name == "clip")
                {
                    lanes = 14;
                }
                if (name == "mr32" && read)
                {
                    lanes = ((lanes >> 1u) | (lanes << 3u)) & 15u;
                }
                if (reg != 0)
                {
                    if (read)
                    {
                        reads[reg] |= lanes;
                    }
                    if (write)
                    {
                        writes[reg] |= operand.access == e_access::write_xyz ? 14u : lanes;
                    }
                }
            }
            else if (operand.kind == e_operand_kind::vi)
            {
                // Inventory uses a synthetic field for implicit VI1.
                const auto reg = operand.name == "vi1" ? 1u : extract_operand(decoded.raw, operand);
                if (reg >= 16)
                {
                    return false;
                }
                if (reg != 0)
                {
                    const auto bit = 1u << reg;
                    if (read)
                    {
                        result.ordinary.vi_reads |= bit;
                    }
                    if (write)
                    {
                        result.vi_writes |= bit;
                        if (name == "ilw" || name == "ilwr")
                        {
                            result.ordinary.vi_load_writes |= bit;
                        }
                        if (specified_vu_branch_operand_gap(ins) != 0)
                        {
                            result.branch_gap_writes |= bit;
                        }
                    }
                }
            }
            else if (operand.kind == e_operand_kind::control && read)
            {
                result.reads_q |= operand.name == "q";
                result.reads_p |= operand.name == "p";
                result.reads_i |= operand.name == "i";
            }
        }
        return true;
    };
    if ((e_delay && (upper & 0x40000000u) != 0) ||
        !project(pair.upper, true) || !project(pair.lower, false))
    {
        return {};
    }
    return result;
}

// Scoped one-delay-pair sequencer. It consumes control decisions, not
// instruction words, and never guesses nested branch/debug semantics.
struct s_vu_control_cursor
{
    unsigned pc{};
    std::optional<unsigned> after_delay{};
    bool end_pending{}, stopped{};
};

// The bounded cursor carries byte coordinates, never pair indices.
constexpr bool valid_vu_control_cursor(const s_vu_control_cursor& cursor, bool vu1)
{
    const unsigned size = vu1 ? 16384u : 4096u;
    return cursor.pc < size && cursor.pc % 8u == 0 &&
        (!cursor.after_delay || (*cursor.after_delay < size &&
            *cursor.after_delay % 8u == 0 && !cursor.end_pending)) &&
        (!cursor.stopped || (!cursor.after_delay && !cursor.end_pending));
}

constexpr bool retire_vu_control_pair(s_vu_control_cursor& cursor, bool vu1,
    std::optional<s_vu_branch_result> branch = {}, bool end = false)
{
    const unsigned size = vu1 ? 16384u : 4096u;
    if (cursor.stopped || !valid_vu_control_cursor(cursor,vu1) ||
        ((cursor.after_delay || cursor.end_pending) && (branch || end)) ||
        (branch && end))
    {
        return false;
    }
    if (branch && (branch->delay_pc != cursor.pc + 8u ||
        branch->delay_pc >= size || branch->next_pc >= size || branch->next_pc % 8u != 0))
    {
        return false;
    }
    if (cursor.after_delay)
    {
        cursor.pc = *cursor.after_delay;
        cursor.after_delay.reset();
    }
    else if (cursor.end_pending)
    {
        cursor.pc = (cursor.pc + 8u) % size;
        cursor.end_pending = false;
        cursor.stopped = true;
    }
    else
    {
        if (cursor.pc + 8u >= size && (branch || end))
        {
            return false;
        }
        cursor.pc = (cursor.pc + 8u) % size;
        if (branch)
        {
            cursor.after_delay = branch->next_pc;
        }
        cursor.end_pending = end;
    }
    return true;
}

// Projection only: caller supplies the resolved branch (if any) and
// the FBRST enable snapshot. No stop, pipeline drain, or INTC side
// effect is performed by this query. TPC is expressed in byte units.
struct s_vu_debug_stop_projection
{
    bool delay_pair{};
    std::optional<unsigned> resume_pc{};
    unsigned vpu_stat_stop_bits{};
    bool interrupt_request{};
};

constexpr std::optional<s_vu_debug_stop_projection> project_vu_debug_stop(
    const s_vu_control_cursor& cursor, e_vu_unit unit, std::uint32_t upper,
    std::uint32_t fbrst, std::optional<s_vu_branch_result> branch = {})
{
    if (!valid_vu_execution_unit(unit))
    {
        return {};
    }
    const bool vu1 = unit == e_vu_unit::vu1;
    const unsigned size = vu1 ? 16384u : 4096u;
    const auto control = specified_vu_pair_control(upper);
    if (!control.reserved_zero || cursor.stopped || !valid_vu_control_cursor(cursor,vu1) ||
        (control.literal && branch))
    {
        return {};
    }
    const auto gate = specified_vu_debug_gate(unit,upper,fbrst);
    if (!gate.d && !gate.t)
    {
        return s_vu_debug_stop_projection{};
    }
    // Reject combinations without established stop precedence or
    // boundary behaviour rather than choose a priority or wrap TPC.
    if ((gate.d && gate.t) || control.end || control.macro_release ||
        cursor.after_delay || cursor.end_pending || cursor.pc + 8u >= size)
    {
        return {};
    }
    auto staged = cursor;
    if (!retire_vu_control_pair(staged,vu1,branch))
    {
        return {};
    }
    const auto stop_bits = (gate.d ? 2u : 4u) << (vu1 ? 8u : 0u);
    return s_vu_debug_stop_projection{branch.has_value(),
        branch ? branch->next_pc : staged.pc,stop_bits,true};
}

// The register file here is the microinstruction-visible view. Ordinary
// IALU forwarding is reflected after one cycle; separately tracked
// S-stage publication supplies physical CCR and rounded ACC snapshots.
struct s_vu_vf_value
{
    unsigned reg, mask;
    s_vu_vector value;
};

struct s_vu_vi_value
{
    unsigned reg;
    std::uint16_t value;
};

// Per-issue flag effects, not a snapshot of sticky history. FMAC
// current bits replace the previous current bits; sticky contributions
// merge at retirement. CLIP stores a six-bit judgment, not stale history.
struct s_vu_flag_effects
{
    std::optional<s_vu_arithmetic_flags> fmac{};
    std::optional<unsigned> clip_judgment{}, clip_set{}, status_set{};
};

struct s_vu_pair_values
{
    std::optional<s_vu_vf_value> upper{}, lower{};
    std::optional<s_vu_vi_value> vi{};
    std::uint32_t q_a{}, q_b{};
    std::optional<s_vu_efu_result> efu{};
    std::optional<s_vu_vector> acc{};
    s_vu_flag_effects flags{};
};

struct s_vu_value_batch
{
    std::optional<s_vu_vf_value> upper{}, lower{};
    std::optional<s_vu_vi_value> vi{};
    s_vu_flag_effects flags{};
    bool vi_forwarded{};
    std::optional<s_vu_vector> acc{};
};

struct s_vu_timed_state
{
    s_vu_pair_clock clock{};
    s_vu_register_file registers{};
    // Index zero retires at the next cycle. Separate issue batches
    // preserve older writes even when a later pair targets that lane.
    std::array<s_vu_value_batch, 4> pending{};
    // Overrides exist only while an issued write is pending. This
    // retains compatibility with caller-initialized register snapshots.
    std::array<std::optional<std::uint16_t>,16> physical_vi{};
    std::optional<s_vu_vector> physical_acc{};
};

// The issue API never queues writes to architectural zero registers or
// empty VF masks. Validate every existing batch, even those not yet due.
constexpr bool valid_vu_pending_vf(const std::optional<s_vu_vf_value>& value)
{
    return !value || (value->reg > 0 && value->reg < 32 &&
        value->mask > 0 && value->mask <= 15);
}

constexpr bool valid_vu_pending_writebacks(const s_vu_timed_state& state)
{
    for (const auto& batch : state.pending)
    {
        if (!valid_vu_pending_vf(batch.upper) || !valid_vu_pending_vf(batch.lower) ||
            (batch.vi && (batch.vi->reg == 0 || batch.vi->reg >= 16)))
        {
            return false;
        }
    }
    return true;
}

// An older FDIV operation can publish I/D and sticky I/D in the
// same S cycle as a later FSSET. This is not a same-pair issue conflict.
// The current reference orders FDIV before FSSET provisionally.
constexpr bool vu_fdiv_fsset_coincident(const s_vu_timed_state& state)
{
    const auto& q = state.clock.external.q;
    return q.pending && q.remaining > 0 && q.remaining <= state.pending.size() &&
        state.pending[q.remaining - 1u].flags.status_set.has_value();
}

constexpr std::uint16_t read_vu_physical_vi(const s_vu_timed_state& state, unsigned reg)
{
    return reg == 0 || reg >= 16 ? 0 : state.physical_vi[reg].value_or(state.registers.read_vi(reg));
}

constexpr s_vu_vector read_vu_physical_acc(const s_vu_timed_state& state)
{
    return state.physical_acc.value_or(state.registers.acc);
}

// Maximum remaining physical publication delay for a register, not
// the micro-visible IALU readiness. Caller provides a valid index.
constexpr unsigned vu_physical_vi_remaining(const s_vu_timed_state& state, unsigned reg)
{
    unsigned remaining = 0;
    for (unsigned slot = 0; slot < state.pending.size(); ++slot)
    {
        if (state.pending[slot].vi && state.pending[slot].vi->reg == reg)
        {
            remaining = slot + 1u;
        }
    }
    return remaining;
}

// Preserve the void API: a malformed queue is a no-op, not partial retirement.
constexpr void advance_vu_value_writebacks(s_vu_timed_state& state, unsigned cycles)
{
    if (!valid_vu_pending_writebacks(state))
    {
        return;
    }
    const auto write = [&](const std::optional<s_vu_vf_value>& value)
    {
        if (value)
        {
            state.registers.vf[value->reg] = specified_vu_vector_write(
                state.registers.read_vf(value->reg), value->value, value->mask, value->reg);
        }
    };
    for (unsigned i = 0; i < cycles && i < state.pending.size(); ++i)
    {
        const auto& batch = state.pending[0];
        write(batch.lower);
        write(batch.upper);
        if (batch.vi)
        {
            const auto reg = batch.vi->reg;
            bool younger = false, younger_forwarded = false;
            for (unsigned slot = 1; slot < state.pending.size(); ++slot)
            {
                const auto& next = state.pending[slot];
                if (next.vi && next.vi->reg == reg)
                {
                    younger = true;
                    younger_forwarded |= next.vi_forwarded;
                }
            }
            state.physical_vi[reg] = younger ?
                std::optional<std::uint16_t>{batch.vi->value} : std::nullopt;
            if (!younger_forwarded)
            {
                state.registers.write_vi(reg,batch.vi->value);
            }
        }
        if (batch.acc)
        {
            bool younger = false;
            for (unsigned slot = 1; slot < state.pending.size(); ++slot)
            {
                younger |= state.pending[slot].acc.has_value();
            }
            state.physical_acc = younger ? batch.acc : std::nullopt;
        }
        const auto& flags = batch.flags;
        auto& status = state.clock.external.q.status;
        if (flags.fmac)
        {
            state.registers.mac = flags.fmac->mac & 0xffffu;
            status = (status & 0xff0u) | (flags.fmac->status & 0x3cfu);
        }
        if (flags.status_set)
        {
            status = specified_vu_fsset(status, *flags.status_set);
        }
        if (flags.clip_set)
        {
            state.registers.clip = *flags.clip_set & 0xffffffu;
        }
        else if (flags.clip_judgment)
        {
            state.registers.clip = ((state.registers.clip << 6u) | (*flags.clip_judgment & 63u)) & 0xffffffu;
        }
        state.registers.status = status;
        for (unsigned slot = 1; slot < state.pending.size(); ++slot)
        {
            state.pending[slot - 1] = state.pending[slot];
        }
        state.pending.back() = {};
    }
}

constexpr void advance_vu_timed(s_vu_timed_state& state, unsigned cycles)
{
    if (!valid_vu_pending_writebacks(state))
    {
        return;
    }
    // Preserve chronological ordering of Q and FMAC/flag retirement
    // within the bounded queue; the remainder can advance in bulk.
    const unsigned steps = cycles < state.pending.size() ? cycles :
        static_cast<unsigned>(state.pending.size());
    for (unsigned i = 0; i < steps; ++i)
    {
        advance_vu_pair_clock(state.clock, 1);
        advance_vu_value_writebacks(state, 1);
    }
    advance_vu_pair_clock(state.clock, cycles - steps);
    state.registers.status = state.clock.external.q.status;
}

constexpr bool vu_value_matches(const std::optional<s_vu_vf_value>& value,
    const std::array<unsigned, 32>& writes)
{
    if (!valid_vu_pending_vf(value))
    {
        return false;
    }
    for (unsigned reg = 1; reg < 32; ++reg)
    {
        const unsigned actual = value && value->reg == reg ? value->mask : 0;
        if (actual != writes[reg])
        {
            return false;
        }
    }
    return true;
}

// Two-pass issue separates readiness from evaluation. First plan the T
// stage with placeholder external results of the known nominal latency;
// then publish earlier writes and invoke a pure evaluator on the common
// T-stage snapshot. The second issue schedules actual Q/P values.
// Evaluators return no result for unsupported operations. No state is
// committed on a mismatch. At most one VF write per half and one VI
// write per pair are supported, plus explicit forwarded ACC and delayed
// flag effects. I and memory mutations are not implicit in the callback.
template<typename t_evaluate>
constexpr std::optional<s_vu_pair_clock_result> issue_vu_timed_values(
    s_vu_timed_state& state, const s_vu_decoded_dependencies& effects,
    e_vu_q_lower q_op, std::optional<unsigned> efu_latency, bool waitp,
    bool vu1, t_evaluate evaluate, unsigned other_stall = 0)
{
    if (!valid_vu_pending_writebacks(state))
    {
        return {};
    }
    auto staged = state;
    auto planned_clock = staged.clock;
    const auto placeholder = efu_latency ?
        std::optional<s_vu_efu_result>{{0, *efu_latency, false}} : std::nullopt;
    const auto plan = issue_vu_pair_clock(planned_clock, effects.ordinary, q_op,
        0, 0, placeholder, waitp, vu1, other_stall);
    if (!plan)
    {
        return {};
    }
    // A younger forwarded IALU result overlapping an unretired
    // memory load needs a separate physical/forwarded VI history.
    // Refuse this unresolved WAW case rather than overwrite it later.
    for (unsigned reg = 1; reg < 16; ++reg)
    {
        const auto bit = 1u << reg;
        if ((effects.vi_writes & bit) != 0 &&
            (effects.ordinary.vi_load_writes & bit) == 0 &&
            staged.clock.vi_remaining[reg] > plan->stall)
        {
            return {};
        }
    }
    advance_vu_timed(staged, plan->stall);
    const auto values = evaluate(static_cast<const s_vu_register_file&>(staged.registers),
        plan->q, plan->p);
    if (!values || !vu_value_matches(values->upper, effects.ordinary.upper_writes) ||
        !vu_value_matches(values->lower, effects.ordinary.lower_writes) ||
        values->efu.has_value() != efu_latency.has_value() ||
        (values->efu && values->efu->latency != *efu_latency))
    {
        return {};
    }
    // The raw executor and the public value interface must agree on
    // unresolved same-pair current STATUS precedence. Do not commit
    // stalls, older retirements or either half of this rejected pair.
    if (values->flags.fmac && values->flags.status_set)
    {
        return {};
    }
    if (values->vi && (values->vi->reg == 0 || values->vi->reg >= 16))
    {
        return {};
    }
    const unsigned vi_bit = values->vi ? 1u << values->vi->reg : 0;
    if (vi_bit != effects.vi_writes ||
        (effects.ordinary.vi_load_writes & ~vi_bit) != 0)
    {
        return {};
    }
    const auto issued = issue_vu_pair_clock(staged.clock, effects.ordinary, q_op,
        values->q_a, values->q_b, values->efu, waitp, vu1);
    if (!issued || issued->stall != 0 || issued->q != plan->q ||
        issued->p != plan->p)
    {
        return {};
    }
    // Same-pair register-level priority; earlier pending writes retain
    // their original retirement times. The issue cycle advances them.
    auto lower = values->lower;
    if (lower && issued->lower_discarded[lower->reg] != 0)
    {
        lower.reset();
    }
    const bool forwarded_vi = effects.ordinary.vi_load_writes == 0;
    if (values->vi && !staged.physical_vi[values->vi->reg])
    {
        staged.physical_vi[values->vi->reg] = staged.registers.read_vi(values->vi->reg);
    }
    if (values->acc && !staged.physical_acc)
    {
        staged.physical_acc = staged.registers.acc;
    }
    staged.pending.back() = {values->upper, lower, values->vi, values->flags,
        forwarded_vi, values->acc};
    advance_vu_value_writebacks(staged, 1);
    if (values->vi && effects.ordinary.vi_load_writes == 0)
    {
        staged.registers.write_vi(values->vi->reg, values->vi->value);
    }
    if (values->acc)
    {
        staged.registers.acc = *values->acc;
    }
    state = staged;
    auto result = *issued;
    result.stall = plan->stall;
    return result;
}
}
