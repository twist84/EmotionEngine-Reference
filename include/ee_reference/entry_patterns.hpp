#pragma once

#include <ee_reference/ee_flow.hpp>

#include <array>

namespace ee_reference::analysis
{
namespace detail
{
// Narrow syntactic ABI candidates, not instruction execution or ABI proof.
constexpr std::uint32_t frame_allocation(std::uint32_t word)
{
    const auto op = word >> 26;
    if ((op != 9u && op != 25u) || ((word >> 16) & 0x3ffu) != 0x3bdu ||
        (word & 0x8000u) == 0)
    {
        return 0;
    }
    const auto size = 0x10000u - (word & 0xffffu);
    return size % 16u == 0 ? size : 0;
}

struct s_frame_save
{
    std::uint32_t reg, offset, width;
};

constexpr std::optional<s_frame_save> frame_save(std::uint32_t word, std::uint32_t size)
{
    const auto reg = (word >> 16) & 31u;
    const auto op = word >> 26;
    const auto width = op == 43u ? 4u : op == 63u ? 8u : op == 31u ? 16u : 0u;
    const auto offset = word & 0xffffu;
    if (((word >> 21) & 31u) != 29u ||
        !((reg >= 16u && reg <= 23u) || reg == 30u || reg == 31u) ||
        width == 0 || offset % width != 0 || offset + width > size)
    {
        return std::nullopt;
    }
    return s_frame_save{reg, offset, width};
}

constexpr bool leaf_alu(std::uint32_t word)
{
    if (word == 0)
    {
        return true;
    }
    const auto op = word >> 26;
    const auto rs = (word >> 21) & 31u;
    const auto rt = (word >> 16) & 31u;
    const auto rd = (word >> 11) & 31u;
    // Restrict destinations to volatile integer registers. No memory,
    // trapping arithmetic, calls, stack changes or return-address writes.
    const auto volatile_reg = [](std::uint32_t reg)
    {
        return (reg >= 2u && reg <= 15u) || reg == 24u || reg == 25u;
    };
    if (op == 9u || op == 12u || op == 13u || op == 14u || op == 25u)
    {
        return volatile_reg(rt);
    }
    if (op == 15u)
    {
        return rs == 0 && volatile_reg(rt);
    }
    const auto fn = word & 63u;
    return op == 0 && ((word >> 6) & 31u) == 0 && volatile_reg(rd) &&
        (fn == 33u || fn == 35u || (fn >= 36u && fn <= 39u) ||
         fn == 42u || fn == 43u || fn == 45u || fn == 47u);
}

// Additional branch-free leaf evidence, with no stack accesses or writes
// to nonvolatile GPRs. Memory accesses may trap or alias at runtime;
// this is a syntactic candidate, not an execution or ABI guarantee.
constexpr bool leaf_memory_alu(std::uint32_t word)
{
    if (leaf_alu(word))
    {
        return true;
    }
    const auto op = word >> 26;
    const auto rs = (word >> 21) & 31u;
    const auto rt = (word >> 16) & 31u;
    const auto rd = (word >> 11) & 31u;
    const auto fn = word & 63u;
    const auto volatile_reg = [](std::uint32_t reg)
    {
        return (reg >= 2u && reg <= 15u) || reg == 24u || reg == 25u;
    };
    if (op == 10u || op == 11u)
    {
        return volatile_reg(rt);
    }
    if (op == 32u || op == 33u || op == 35u || op == 36u || op == 37u || op == 39u || op == 55u)
    {
        return rs != 29u && volatile_reg(rt);
    }
    if (op == 40u || op == 41u || op == 43u || op == 63u)
    {
        return (volatile_reg(rs) || rs == 28u) && (volatile_reg(rt) || rt == 0);
    }
    return op == 0 && rs == 0 && volatile_reg(rd) &&
        (fn == 0u || fn == 2u || fn == 3u || fn == 56u || fn == 58u ||
         fn == 59u || fn == 60u || fn == 62u || fn == 63u);
}

// Permit only explicit non-trapping setup operations with a known GPR
// destination. A callee-saved destination is writable only after its save.
// Loads may read non-stack memory. Changes to SP/RA are refused.
constexpr bool frame_setup(std::uint32_t word, std::uint32_t saved_registers)
{
    const auto op = word >> 26;
    const auto rs = (word >> 21) & 31u;
    const auto rt = (word >> 16) & 31u;
    const auto rd = (word >> 11) & 31u;
    const auto writable = [saved_registers](std::uint32_t reg)
    {
        return (reg >= 2u && reg <= 15u) || reg == 24u || reg == 25u ||
            ((reg >= 16u && reg <= 23u) || reg == 30u ?
                (saved_registers & (1u << reg)) != 0 : false);
    };
    if (op == 9u || op == 10u || op == 11u || op == 12u || op == 13u || op == 14u || op == 25u)
    {
        return writable(rt);
    }
    if (op == 15u)
    {
        return rs == 0 && writable(rt);
    }
    if (op == 32u || op == 33u || op == 35u || op == 36u || op == 37u || op == 39u || op == 55u)
    {
        return rs != 29u && writable(rt);
    }
    const auto fn = word & 63u;
    if (op == 0 && rs == 0 && writable(rd) &&
        (fn == 0u || fn == 2u || fn == 3u || fn == 56u || fn == 58u ||
         fn == 59u || fn == 60u || fn == 62u || fn == 63u))
    {
        return true;
    }
    return op == 0 && ((word >> 6) & 31u) == 0 && writable(rd) &&
        (fn == 33u || fn == 35u || (fn >= 36u && fn <= 39u) ||
         fn == 42u || fn == 43u || fn == 45u || fn == 47u);
}

constexpr bool delay_producer(e_ee_transfer kind)
{
    return kind == e_ee_transfer::jump || kind == e_ee_transfer::call ||
        kind == e_ee_transfer::conditional || kind == e_ee_transfer::indirect;
}
}

// Opt-in scan; results are independent of legacy ELF/symbol/JAL evidence.
// The full section must have a unique executable file-backed mapping.
// Frame lookahead is bounded to sixteen words after the allocation.
// Leaf candidates start at the section boundary or immediately after an
// exact JR RA with a recognized linear delay. Lookahead is fixed at 16
// body words plus the return and delay, so total scan work remains bounded.
inline std::expected<s_entry_candidates, e_discovery_error> discover_entry_patterns(
    const elf::c_file& file, s_discovery_limits limits = {})
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_discovery_error::unsupported_file);
    }
    s_entry_candidates result;
    auto budget = limits.mapping_work;
    const auto cost = std::size_t{file.header().phnum};
    constexpr std::uint32_t jr_ra = 0x03e00008u;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type != 1u || (section.flags & 6u) != 6u || section.size == 0)
        {
            continue;
        }
        if (budget < cost)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        budget -= cost;
        const auto code = map_executable(file, section.addr, section.size);
        if (!code || code->file_offset != section.offset)
        {
            ++result.rejected_entries;
            continue;
        }
        const auto count = code->bytes.size() / 4u;
        if (count > limits.words - result.words_examined)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        result.words_examined += count;
        const auto word = [&](std::size_t index)
        {
            return elf::detail::u32(code->bytes, index * 4u);
        };
        const auto pc = [&](std::size_t index)
        {
            return section.addr + static_cast<std::uint32_t>(index * 4u);
        };
        const auto append = [&](e_entry_evidence evidence, std::size_t index, std::size_t source)
        {
            if (result.entries.size() >= limits.entries)
            {
                return false;
            }
            result.entries.push_back({evidence, pc(index), {}, {}, code->program_index,
                code->file_offset + index * 4u, {}, {}, pc(source), word(source)});
            return true;
        };
        for (std::size_t index = 0; index + 1u < count; ++index)
        {
            const auto frame = detail::frame_allocation(word(index));
            if (frame != 0 &&
                (index == 0 || !detail::delay_producer(ee_transfer(pc(index - 1u), word(index - 1u)).kind)))
            {
                // Search at most sixteen words after allocation. Permit
                // bounded setup between distinct disjoint saves; a normal
                // nonlinking conditional branch may save RA in its delay.
                std::array<detail::s_frame_save, 16> saves{};
                std::size_t saved = 0;
                std::uint32_t saved_registers = 0;
                std::uint32_t argument_bases = 0;
                for (std::size_t next = index + 1u; next < count && next - index <= saves.size(); ++next)
                {
                    if (word(next) == 0)
                    {
                        continue;
                    }
                    auto save = detail::frame_save(word(next), frame);
                    if (!save)
                    {
                        const auto current = word(next);
                        const auto op = current >> 26;
                        const auto rs = (current >> 21) & 31u;
                        const auto rt = (current >> 16) & 31u;
                        const auto rd = (current >> 11) & 31u;
                        const auto fn = current & 63u;
                        if (detail::frame_setup(current, saved_registers))
                        {
                            const auto dest = op == 0 ? rd : rt;
                            argument_bases &= ~(1u << dest);
                            if (op == 0 && (fn == 33u || fn == 37u || fn == 45u) &&
                                ((rs >= 4u && rs <= 7u && rt == 0) ||
                                 (rt >= 4u && rt <= 7u && rs == 0)) &&
                                (saved_registers & (1u << dest)) != 0)
                            {
                                argument_bases |= 1u << dest;
                            }
                            continue;
                        }
                        // An observed argument copy into an already saved
                        // base corroborates a narrow non-stack store shape.
                        // Actual memory aliasing is not established.
                        if (op == 43u && (argument_bases & (1u << rs)) != 0 &&
                            (rt == 0 || (rt >= 2u && rt <= 15u) || rt == 24u || rt == 25u))
                        {
                            continue;
                        }
                        const auto transfer = ee_transfer(pc(next), word(next));
                        if (transfer.kind != e_ee_transfer::conditional || transfer.likely || transfer.link ||
                            next + 1u >= count || next + 1u - index > saves.size())
                        {
                            break;
                        }
                        ++next;
                        save = detail::frame_save(word(next), frame);
                        if (!save || save->reg != 31u)
                        {
                            break;
                        }
                    }
                    bool conflicts = false;
                    for (std::size_t prior = 0; prior < saved; ++prior)
                    {
                        const auto old = saves[prior];
                        if (old.reg == save->reg ||
                            (old.offset < save->offset + save->width && save->offset < old.offset + old.width))
                        {
                            conflicts = true;
                            break;
                        }
                    }
                    if (conflicts)
                    {
                        break;
                    }
                    if (save->reg == 31u)
                    {
                        if (!append(e_entry_evidence::stack_frame, index, next))
                        {
                            return std::unexpected(e_discovery_error::work_limit);
                        }
                        // Also retain a short volatile ALU prefix at an
                        // aligned terminal boundary; never remove the
                        // allocation candidate or guess through branches.
                        for (std::size_t prefix = 1; prefix <= 3u && prefix <= index; ++prefix)
                        {
                            const auto first = index - prefix;
                            if (word(first) == 0 || !detail::leaf_alu(word(first)))
                            {
                                break;
                            }
                            if (pc(first) % 8u != 0)
                            {
                                continue;
                            }
                            bool start_boundary = first == 0;
                            for (std::size_t padding = 0; padding <= 3u && first >= padding + 2u; ++padding)
                            {
                                if (padding != 0 && word(first - padding) != 0)
                                {
                                    break;
                                }
                                const auto previous = first - padding - 2u;
                                if ((word(previous) == jr_ra || (word(previous) >> 26) == 2u) &&
                                    ee_transfer(pc(previous + 1u), word(previous + 1u)).kind == e_ee_transfer::linear)
                                {
                                    start_boundary = true;
                                    break;
                                }
                            }
                            if (start_boundary && !append(e_entry_evidence::stack_frame, first, next))
                            {
                                return std::unexpected(e_discovery_error::work_limit);
                            }
                        }
                        break;
                    }
                    saves[saved++] = *save;
                    saved_registers |= 1u << save->reg;
                }
            }
            // Narrow aligned argument-setup tail stub. Two complete address
            // constructions, two immediate arguments and an exact J, with
            // mapped executable callback-like argument and jump target.
            // No claim about the callee's semantics or runtime registration.
            const bool tail_boundary = index == 0 || (index >= 2u &&
                word(index - 2u) == jr_ra &&
                ee_transfer(pc(index - 1u), word(index - 1u)).kind == e_ee_transfer::linear) ||
                (index != 0 && word(index - 1u) == 0 && (index < 2u ||
                    !detail::delay_producer(ee_transfer(pc(index - 2u), word(index - 2u)).kind) ||
                    word(index - 2u) == jr_ra || (word(index - 2u) >> 26) == 2u));
            if (tail_boundary && pc(index) % 16u == 0 && count - index >= 7u &&
                (word(index) >> 16) == 0x3c04u && (word(index + 1u) >> 16) == 0x3c05u &&
                (word(index + 2u) >> 16) == 0x2484u && (word(index + 3u) >> 16) == 0x24a5u &&
                (word(index + 4u) >> 16) == 0x2406u && (word(index + 5u) >> 26) == 2u &&
                (word(index + 6u) >> 16) == 0x2407u)
            {
                if (cost > budget / 2u)
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
                budget -= cost * 2u;
                const auto low = word(index + 3u) & 0xffffu;
                const auto argument = (word(index + 1u) << 16) + low -
                    ((low & 0x8000u) != 0 ? 0x10000u : 0u);
                const auto target = ee_jump_target(pc(index + 5u), word(index + 5u));
                const auto argument_code = map_executable(file, argument, 4);
                const auto target_code = map_executable(file, target, 4);
                if (argument_code && target_code && target != pc(index) &&
                    decode_ee(elf::detail::u32(argument_code->bytes, 0)).status == e_selector_status::recognized &&
                    decode_ee(elf::detail::u32(target_code->bytes, 0)).status == e_selector_status::recognized &&
                    !append(e_entry_evidence::tail_stub, index, index + 5u))
                {
                    return std::unexpected(e_discovery_error::work_limit);
                }
            }
            const bool boundary = index == 0 || (index >= 2u && word(index - 2u) == jr_ra &&
                ee_transfer(pc(index - 1u), word(index - 1u)).kind == e_ee_transfer::linear);
            if (word(index) == 0)
            {
                continue;
            }
            bool extended_boundary = index == 0;
            if (pc(index) % 8u == 0)
            {
                // First nonzero word after a terminal-looking transfer,
                // ordinary delay and up to three NOP padding words. A
                // direct J can also be an internal edge: no ownership proof.
                for (std::size_t padding = 0; padding <= 3u && index >= padding + 2u; ++padding)
                {
                    if (padding != 0 && word(index - padding) != 0)
                    {
                        break;
                    }
                    const auto previous = index - padding - 2u;
                    if ((word(previous) == jr_ra || (word(previous) >> 26) == 2u) &&
                        ee_transfer(pc(previous + 1u), word(previous + 1u)).kind == e_ee_transfer::linear)
                    {
                        extended_boundary = true;
                        break;
                    }
                }
            }
            if (!boundary && !extended_boundary)
            {
                continue;
            }
            bool useful = false;
            bool narrow = boundary;
            bool extended = extended_boundary;
            for (std::size_t end = index; end - index <= 16u && end + 1u < count; ++end)
            {
                const auto current = word(end);
                if (current == jr_ra)
                {
                    const auto delay = word(end + 1u);
                    const bool original = narrow && detail::leaf_alu(delay) && (useful || delay != 0);
                    const bool additional = extended && useful && detail::leaf_memory_alu(delay);
                    if ((original || additional) &&
                        !append(e_entry_evidence::leaf_return, index, end))
                    {
                        return std::unexpected(e_discovery_error::work_limit);
                    }
                    break;
                }
                narrow = narrow && detail::leaf_alu(current);
                extended = extended && detail::leaf_memory_alu(current);
                if (!narrow && !extended)
                {
                    break;
                }
                useful = useful || current != 0;
            }
        }
    }
    return result;
}
}
