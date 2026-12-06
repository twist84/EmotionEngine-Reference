#pragma once

#include <ee_reference/ee_flow.hpp>
#include <ee_reference/indexed_switch.hpp>

namespace ee_reference::analysis
{
struct s_loaded_transfer
{
    std::uint32_t start, load_pc, jump_pc;
    std::size_t source_program;
    std::uint64_t source_file_offset;
    bool link;
    s_jump_table slot;
};

// Only contiguous LUI, optional ADDIU/ORI to the same base, LW, JR/JALR,
// ordinary delay. Read the slot as linked image evidence, not runtime
// memory. No dominance, alias, immutable storage or entry-point proof.
inline std::optional<s_loaded_transfer> inspect_loaded_transfer(
    const elf::c_file& file, std::uint32_t start)
{
    const auto prefix = map_executable(file, start, 8);
    if (!prefix)
    {
        return {};
    }
    const auto first = elf::detail::u32(prefix->bytes, 0);
    const auto second = elf::detail::u32(prefix->bytes, 4);
    const auto base = (first >> 16) & 31u;
    if ((first >> 21) != (15u << 5) || base == 0)
    {
        return {};
    }
    const auto op = second >> 26;
    const bool extended = (op == 9u || op == 13u) &&
        ((second >> 21) & 31u) == base && ((second >> 16) & 31u) == base;
    const auto code = map_executable(file, start, extended ? 20u : 16u);
    if (!code)
    {
        return {};
    }
    const std::size_t offset = extended ? 8u : 4u;
    const auto load = elf::detail::u32(code->bytes, offset);
    const auto jump = elf::detail::u32(code->bytes, offset + 4u);
    const auto delay = elf::detail::u32(code->bytes, offset + 8u);
    const auto load_pc = start + static_cast<std::uint32_t>(offset);
    const auto jump_pc = load_pc + 4u;
    const auto reg = (load >> 16) & 31u;
    const auto transfer = ee_transfer(jump_pc, jump);
    if ((load >> 26) != 35u || ((load >> 21) & 31u) != base || reg == 0 ||
        transfer.kind != e_ee_transfer::indirect || transfer.source_register != reg ||
        jump == 0x03e00008u || (transfer.link && ((jump >> 11) & 31u) == reg) ||
        ee_transfer(jump_pc + 4u, delay).kind != e_ee_transfer::linear)
    {
        return {};
    }
    c_address_block block;
    block.step(first, start);
    if (extended)
    {
        block.step(second, start + 4u);
    }
    const auto address = block.step(load, load_pc);
    if (!address || block.stopped())
    {
        return {};
    }
    auto slot = inspect_jump_table(file, address->address, 1, e_table_encoding::absolute32);
    if (!slot)
    {
        return {};
    }
    return s_loaded_transfer{start, load_pc, jump_pc, code->program_index,
        code->file_offset, transfer.link, std::move(*slot)};
}

struct s_indirect_evidence
{
    std::vector<s_loaded_transfer> loads;
    s_switch_scan switches;
    std::size_t words_examined = 0, sections_rejected = 0;
};

inline std::expected<s_indirect_evidence, e_discovery_error> scan_indirect_evidence(
    const elf::c_file& file, std::optional<std::uint32_t> gp = {},
    s_switch_scan_limits limits = {})
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_discovery_error::unsupported_file);
    }
    s_indirect_evidence result;
    auto budget = limits.mapping_work;
    const auto cost = std::size_t{file.header().phnum};
    const auto charge = [&](std::size_t n)
    {
        if (cost != 0 && n > budget / cost)
        {
            return false;
        }
        budget -= n * cost;
        return true;
    };
    std::set<std::uint32_t> accepted;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type != 1u || (section.flags & 6u) != 6u || section.size == 0)
        {
            continue;
        }
        if (!charge(1))
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        const auto code = map_executable(file, section.addr, section.size);
        if (!code || code->file_offset != section.offset)
        {
            ++result.sections_rejected;
            continue;
        }
        const auto words = code->bytes.size() / 4u;
        if (words > limits.words - result.words_examined)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        result.words_examined += words;
        for (std::size_t w = 0; w + 4u <= words; ++w)
        {
            const auto first = elf::detail::u32(code->bytes, w * 4u);
            const auto second = elf::detail::u32(code->bytes, (w + 1u) * 4u);
            if ((first >> 21) != (15u << 5) ||
                ((second >> 26) != 35u && (second >> 26) != 9u && (second >> 26) != 13u))
            {
                continue;
            }
            // Prefix, full shape, slot and target mapping.
            if (!charge(4))
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            const auto start = section.addr + static_cast<std::uint32_t>(w * 4u);
            auto load = inspect_loaded_transfer(file, start);
            if (!load || std::uint64_t{load->jump_pc} + 8u >
                std::uint64_t{section.addr} + section.size || accepted.contains(load->jump_pc))
            {
                continue;
            }
            if (result.loads.size() >= limits.sites || result.loads.size() >= limits.entries)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            accepted.insert(load->jump_pc);
            result.loads.push_back(std::move(*load));
        }
    }
    // The existing independent guarded-switch scan has its own word,
    // site, slot and mapping budgets. No inferred GP by default.
    auto switches = scan_indexed_switches(file, gp, limits);
    if (!switches)
    {
        return std::unexpected(switches.error());
    }
    result.switches = std::move(*switches);
    return result;
}
}
