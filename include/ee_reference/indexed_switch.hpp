#pragma once

#include <ee_reference/jump_tables.hpp>

#include <set>

namespace ee_reference::analysis
{
struct s_indexed_switch
{
    std::uint32_t start, fallback, jump_pc;
    std::uint64_t file_offset;
    std::size_t program;
    std::optional<std::uint32_t> gp;
    std::vector<std::uint32_t> words;
    s_jump_table table;
};

// Recognize only an explicitly selected, contiguous guard/dispatch idiom.
// No dominance, alternate-entry, register-value, or ownership proof.
inline std::optional<s_indexed_switch> inspect_indexed_switch(
    const elf::c_file& file, std::uint32_t start, std::optional<std::uint32_t> gp = {})
{
    const auto prefix = map_executable(file, start, 12);
    if (!prefix)
    {
        return {};
    }
    const bool post_delay = elf::detail::u32(prefix->bytes, 8) == 0;
    std::uint32_t length = post_delay ? 36 : 32;
    auto code = map_executable(file, start, length);
    if (!code)
    {
        return {};
    }
    const std::size_t s = post_delay ? 3 : 2;
    const auto first_base = elf::detail::u32(code->bytes, (s + 1) * 4);
    const auto next = elf::detail::u32(code->bytes, (s + 2) * 4);
    const auto base_register = (first_base >> 16) & 31u;
    const bool extended_base = (first_base >> 26) == 15 && (next >> 26) == 9 &&
        ((next >> 21) & 31u) == base_register && ((next >> 16) & 31u) == base_register;
    if (extended_base)
    {
        length += 4;
        code = map_executable(file, start, length);
        if (!code)
        {
            return {};
        }
    }
    const bool relative = (elf::detail::u32(code->bytes, length - 8) & 0xfc0007ffu) == 0x21u;
    if (relative)
    {
        length += 4;
        code = map_executable(file, start, length);
        if (!code)
        {
            return {};
        }
    }
    std::vector<std::uint32_t> words;
    for (std::uint32_t i = 0; i < length; i += 4)
    {
        words.push_back(elf::detail::u32(code->bytes, i));
    }
    const auto op = [](std::uint32_t w) { return w >> 26; };
    const auto rs = [](std::uint32_t w) { return (w >> 21) & 31u; };
    const auto rt = [](std::uint32_t w) { return (w >> 16) & 31u; };
    const auto rd = [](std::uint32_t w) { return (w >> 11) & 31u; };
    const auto simm = [](std::uint32_t w) -> std::int64_t
    {
        return static_cast<std::int64_t>(w & 0xffffu) -
            ((w & 0x8000u) != 0 ? 65536 : 0);
    };
    const auto index = rs(words[0]), guard = rt(words[0]);
    const auto count = words[0] & 0xffffu;
    if (op(words[0]) != 11 || index == 0 || guard == 0 || guard == index ||
        count == 0 || count >= 0x8000 || op(words[1]) != 4 ||
        !((rs(words[1]) == guard && rt(words[1]) == 0) ||
          (rs(words[1]) == 0 && rt(words[1]) == guard)))
    {
        return {};
    }
    const auto fallback = static_cast<std::int64_t>(start) + 8 + simm(words[1]) * 4;
    if (fallback < 0 || fallback > 0xffffffffLL ||
        (fallback >= start && fallback < static_cast<std::int64_t>(start) + length) ||
        !map_executable(file, static_cast<std::uint32_t>(fallback), 4))
    {
        return {};
    }
    const auto add_index = s + (extended_base ? 3u : 2u);
    const auto scale = words[s], base = words[s + 1], add = words[add_index];
    const auto load = words[add_index + 1];
    const auto jump_index = add_index + (relative ? 3u : 2u);
    const auto jump = words[jump_index];
    const auto scaled = rd(scale), base_reg = rt(base), address_reg = rd(add), target = rt(load);
    if ((scale & 0xffe007ffu) != 0x80u || rt(scale) != index || scaled == 0 ||
        base_reg == 0 || base_reg == scaled || (add & 0xfc0007ffu) != 0x21u ||
        !((rs(add) == scaled && rt(add) == base_reg) ||
          (rs(add) == base_reg && rt(add) == scaled)) || address_reg == 0 ||
        op(load) != 35 || rs(load) != address_reg || target == 0 ||
        !((jump & 0xfc1fffffu) == 8u || (jump & 0xfc1f07ffu) == 9u) ||
        words[jump_index + 1] != 0)
    {
        return {};
    }
    auto jump_reg = target;
    if (relative)
    {
        const auto combine = words[add_index + 2];
        // The original base must still be live after the address ADDU and LW.
        if (base_reg == address_reg || base_reg == target ||
            !((rs(combine) == target && rt(combine) == base_reg) ||
              (rs(combine) == base_reg && rt(combine) == target)) || rd(combine) == 0)
        {
            return {};
        }
        jump_reg = rd(combine);
    }
    if (rs(jump) != jump_reg)
    {
        return {};
    }
    std::int64_t table_address = 0;
    std::optional<std::uint32_t> used_gp;
    if (op(base) == 15 && rs(base) == 0)
    {
        table_address = static_cast<std::int64_t>(base & 0xffffu) * 65536;
        if (extended_base)
        {
            table_address += simm(words[s + 2]);
            if (table_address < 0 || table_address > 0xffffffffLL)
            {
                return {};
            }
        }
    }
    else if (op(base) == 9 && rs(base) == 28 && gp && guard != 28 && scaled != 28)
    {
        table_address = static_cast<std::int64_t>(*gp) + simm(base);
        used_gp = gp;
    }
    else
    {
        return {};
    }
    std::optional<std::uint32_t> relative_base;
    if (relative)
    {
        if (table_address < 0 || table_address > 0xffffffffLL)
        {
            return {};
        }
        relative_base = static_cast<std::uint32_t>(table_address);
    }
    table_address += simm(load);
    if (table_address < 0 || table_address > 0xffffffffLL)
    {
        return {};
    }
    auto table = inspect_jump_table(file, static_cast<std::uint32_t>(table_address), count,
        relative ? e_table_encoding::signed_relative32 : e_table_encoding::absolute32, relative_base);
    if (!table)
    {
        return {};
    }
    return s_indexed_switch{start, static_cast<std::uint32_t>(fallback),
        start + static_cast<std::uint32_t>(jump_index) * 4, code->file_offset, code->program_index,
        used_gp, std::move(words), std::move(*table)};
}

struct s_switch_scan_limits
{
    std::size_t words = 4000000;
    std::size_t sites = 4096;
    std::size_t entries = 65536;
    std::size_t mapping_work = 16000000;
};

struct s_switch_scan
{
    std::vector<s_indexed_switch> sites;
    std::size_t sections_examined = 0;
    std::size_t sections_rejected = 0;
    std::size_t words_examined = 0;
    std::size_t entries = 0;
};

// Scan only allocated executable PROGBITS with a consistent, unique
// linked mapping. No fallback to arbitrary data or sectionless segments.
inline std::expected<s_switch_scan, e_discovery_error> scan_indexed_switches(
    const elf::c_file& file, std::optional<std::uint32_t> gp = {},
    s_switch_scan_limits limits = {})
{
    if (file.header().kind() != elf::e_file_kind::executable)
    {
        return std::unexpected(e_discovery_error::unsupported_file);
    }
    s_switch_scan result;
    std::set<std::uint32_t> accepted;
    auto budget = limits.mapping_work;
    const auto cost = std::size_t{file.header().phnum};
    const auto charge = [&](std::size_t mappings)
    {
        if (cost != 0 && mappings > budget / cost)
        {
            return false;
        }
        budget -= mappings * cost;
        return true;
    };
    for (std::size_t i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type != 1u || (section.flags & 6u) != 6u || section.size == 0)
        {
            continue;
        }
        ++result.sections_examined;
        if (!charge(1))
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        const auto mapping = map_executable(file, section.addr, section.size);
        if (!mapping || mapping->file_offset != section.offset)
        {
            ++result.sections_rejected;
            continue;
        }
        const auto words = std::size_t{section.size} / 4;
        if (words > limits.words - result.words_examined)
        {
            return std::unexpected(e_discovery_error::work_limit);
        }
        result.words_examined += words;
        for (std::size_t w = 0; w + 8 <= words; ++w)
        {
            const auto guard = elf::detail::u32(mapping->bytes, w * 4);
            const auto branch = elf::detail::u32(mapping->bytes, (w + 1) * 4);
            const auto count = guard & 0xffffu;
            if ((guard >> 26) != 11 || count == 0 || count >= 0x8000 ||
                (branch >> 26) != 4 ||
                !((((branch >> 21) & 31u) == ((guard >> 16) & 31u) && ((branch >> 16) & 31u) == 0) ||
                  (((branch >> 16) & 31u) == ((guard >> 16) & 31u) && ((branch >> 21) & 31u) == 0)))
            {
                continue;
            }
            const auto address = section.addr + static_cast<std::uint32_t>(w * 4);
            if (accepted.contains(address))
            {
                continue;
            }
            // Upper bound: prefix, body, two optional extensions, fallback, table and each slot.
            if (!charge(std::size_t{count} + 6))
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            auto site = inspect_indexed_switch(file, address, gp);
            if (!site || site->words.size() > words - w)
            {
                continue;
            }
            if (result.sites.size() >= limits.sites ||
                site->table.entries.size() > limits.entries - result.entries)
            {
                return std::unexpected(e_discovery_error::work_limit);
            }
            result.entries += site->table.entries.size();
            accepted.insert(address);
            result.sites.push_back(std::move(*site));
        }
    }
    return result;
}
}
