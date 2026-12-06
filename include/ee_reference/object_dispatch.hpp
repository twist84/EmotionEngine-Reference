#pragma once

#include <ee_reference/ee_flow.hpp>
#include <ee_reference/indexed_switch.hpp>

#include <algorithm>

namespace ee_reference::analysis
{
struct s_dispatch_dependency
{
    std::uint32_t pc, word;
    unsigned base_register, result_register;
    std::int32_t offset;
    bool load;
};

struct s_object_dispatch
{
    std::uint32_t jump_pc, jump_word;
    unsigned source_register, root_register;
    bool link;
    std::vector<s_dispatch_dependency> dependencies;
};

// Lexical backward slice, not a reaching-definition or dominance proof.
// Only two LW operations and exact low-word register copies are followed.
// Unknown effects and control transfers stop the slice; no memory is read.
inline std::optional<s_object_dispatch> inspect_object_dispatch(
    std::span<const std::uint8_t> code, std::uint32_t base, std::size_t jump_index)
{
    if (base % 4u != 0 || code.size() % 4u != 0 ||
        code.size() > 0x100000000ULL - base || code.size() / 4u < 4u ||
        jump_index >= code.size() / 4u - 1u || jump_index < 2u)
    {
        return {};
    }
    const auto word_at = [&](std::size_t i) { return elf::detail::u32(code, i * 4u); };
    const auto pc_at = [&](std::size_t i) { return base + static_cast<std::uint32_t>(i * 4u); };
    const auto jump = word_at(jump_index);
    const auto jump_pc = pc_at(jump_index);
    const auto transfer = ee_transfer(jump_pc, jump);
    if (transfer.kind != e_ee_transfer::indirect || !transfer.source_register ||
        *transfer.source_register == 0 || *transfer.source_register == 31 ||
        (transfer.link && ((jump >> 11) & 31u) == *transfer.source_register) ||
        ee_transfer(jump_pc + 4u, word_at(jump_index + 1u)).kind != e_ee_transfer::linear)
    {
        return {};
    }
    auto needed = *transfer.source_register;
    s_object_dispatch result{jump_pc, jump, needed, 0, transfer.link, {}};
    unsigned loads = 0;
    for (std::size_t i = jump_index, count = 0; i != 0 && count < 16u; ++count)
    {
        --i;
        const auto word = word_at(i);
        const auto pc = pc_at(i);
        if (ee_transfer(pc, word).kind != e_ee_transfer::linear)
        {
            break;
        }
        const auto op = word >> 26;
        const auto rs = (word >> 21) & 31u;
        const auto rt = (word >> 16) & 31u;
        const auto rd = (word >> 11) & 31u;
        const auto function = word & 63u;
        if (word == 0)
        {
            continue;
        }
        if (op == 35u)
        {
            if (rt != needed)
            {
                continue;
            }
            if (rs == 0)
            {
                break;
            }
            result.dependencies.push_back({pc, word, rs, rt,
                static_cast<std::int16_t>(word & 0xffffu), true});
            needed = rs;
            if (++loads == 2u)
            {
                result.root_register = needed;
                std::reverse(result.dependencies.begin(), result.dependencies.end());
                return result;
            }
            continue;
        }
        // Known immediate GPR writes, including unrelated argument setup.
        if (op == 9u || op == 25u || (op >= 10u && op <= 15u))
        {
            if (rt != needed)
            {
                continue;
            }
            if ((op == 9u || op == 25u || op == 13u) && rs != 0 && (word & 0xffffu) == 0)
            {
                result.dependencies.push_back({pc, word, rs, rt, 0, false});
                needed = rs;
                continue;
            }
            break;
        }
        // ADDU, DADDU, OR: only a zero operand makes a copy.
        if (op == 0 && (word & 0x7c0u) == 0 &&
            (function == 33u || function == 45u || function == 37u))
        {
            if (rd != needed)
            {
                continue;
            }
            if ((rs == 0) != (rt == 0))
            {
                const auto source = rs == 0 ? rt : rs;
                result.dependencies.push_back({pc, word, source, rd, 0, false});
                needed = source;
                continue;
            }
        }
        break;
    }
    return {};
}

struct s_object_dispatch_scan
{
    std::vector<s_object_dispatch> sites;
    std::size_t words_examined = 0, sections_rejected = 0;
};

inline std::expected<s_object_dispatch_scan, e_discovery_error> scan_object_dispatch(
    const elf::c_file& file, s_switch_scan_limits limits = {4000000, 16384, 65536, 16000000})
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_discovery_error::unsupported_file);
    }
    s_object_dispatch_scan result;
    auto budget = limits.mapping_work;
    std::set<std::uint32_t> accepted;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type != 1u || (section.flags & 6u) != 6u || section.size == 0)
        {
            continue;
        }
        if (file.header().phnum > budget)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        budget -= file.header().phnum;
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
        for (std::size_t w = 2; w + 1u < words; ++w)
        {
            const auto word = elf::detail::u32(code->bytes, w * 4u);
            if ((word >> 26) != 0 || ((word & 63u) != 8u && (word & 63u) != 9u))
            {
                continue;
            }
            auto site = inspect_object_dispatch(code->bytes, section.addr, w);
            if (!site || accepted.contains(site->jump_pc))
            {
                continue;
            }
            if (result.sites.size() >= limits.sites || site->dependencies.size() > limits.entries)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            limits.entries -= site->dependencies.size();
            accepted.insert(site->jump_pc);
            result.sites.push_back(std::move(*site));
        }
    }
    std::sort(result.sites.begin(), result.sites.end(), [](const auto& lhs, const auto& rhs)
    {
        return lhs.jump_pc < rhs.jump_pc;
    });
    return result;
}
}
