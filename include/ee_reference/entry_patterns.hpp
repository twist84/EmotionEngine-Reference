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

constexpr bool delay_producer(e_ee_transfer kind)
{
    return kind == e_ee_transfer::jump || kind == e_ee_transfer::call ||
        kind == e_ee_transfer::conditional || kind == e_ee_transfer::indirect;
}
}

// Opt-in scan; results are independent of legacy ELF/symbol/JAL evidence.
// The full section must have a unique executable file-backed mapping.
// Frame lookahead is bounded to eight words after the allocation.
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
                // Search at most eight words after allocation. Only NOPs
                // and distinct, disjoint callee-saved register stores may
                // precede the RA save. No guessed stack aliases.
                std::array<detail::s_frame_save, 8> saves{};
                std::size_t saved = 0;
                for (std::size_t next = index + 1u; next < count && next - index <= saves.size(); ++next)
                {
                    if (word(next) == 0)
                    {
                        continue;
                    }
                    const auto save = detail::frame_save(word(next), frame);
                    if (!save)
                    {
                        break;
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
                        break;
                    }
                    saves[saved++] = *save;
                }
            }
            const bool boundary = index == 0 || (index >= 2u && word(index - 2u) == jr_ra &&
                ee_transfer(pc(index - 1u), word(index - 1u)).kind == e_ee_transfer::linear);
            if (!boundary || word(index) == 0)
            {
                continue;
            }
            bool useful = false;
            for (std::size_t end = index; end - index <= 16u && end + 1u < count; ++end)
            {
                const auto current = word(end);
                if (current == jr_ra)
                {
                    const auto delay = word(end + 1u);
                    if (detail::leaf_alu(delay) && (useful || delay != 0) &&
                        !append(e_entry_evidence::leaf_return, index, end))
                    {
                        return std::unexpected(e_discovery_error::work_limit);
                    }
                    break;
                }
                if (!detail::leaf_alu(current))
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
