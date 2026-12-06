#pragma once

#include <ee_reference/jump_tables.hpp>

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
    const std::uint32_t length = post_delay ? 36 : 32;
    const auto code = map_executable(file, start, length);
    if (!code)
    {
        return {};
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
        rs(words[1]) != guard || rt(words[1]) != 0)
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
    const std::size_t s = post_delay ? 3 : 2;
    const auto scale = words[s], base = words[s + 1], add = words[s + 2];
    const auto load = words[s + 3], jump = words[s + 4];
    const auto scaled = rd(scale), base_reg = rt(base), address_reg = rd(add), target = rt(load);
    if ((scale & 0xffe007ffu) != 0x80u || rt(scale) != index || scaled == 0 ||
        base_reg == 0 || base_reg == scaled || (add & 0xfc0007ffu) != 0x21u ||
        !((rs(add) == scaled && rt(add) == base_reg) ||
          (rs(add) == base_reg && rt(add) == scaled)) || address_reg == 0 ||
        op(load) != 35 || rs(load) != address_reg || target == 0 ||
        rs(jump) != target ||
        !((jump & 0xfc1fffffu) == 8u || (jump & 0xfc1f07ffu) == 9u) ||
        words[s + 5] != 0)
    {
        return {};
    }
    std::int64_t table_address = 0;
    std::optional<std::uint32_t> used_gp;
    if (op(base) == 15 && rs(base) == 0)
    {
        table_address = static_cast<std::int64_t>(base & 0xffffu) * 65536;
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
    table_address += simm(load);
    if (table_address < 0 || table_address > 0xffffffffLL)
    {
        return {};
    }
    auto table = inspect_jump_table(file, static_cast<std::uint32_t>(table_address), count,
        e_table_encoding::absolute32);
    if (!table)
    {
        return {};
    }
    return s_indexed_switch{start, static_cast<std::uint32_t>(fallback),
        start + static_cast<std::uint32_t>(s + 4) * 4, code->file_offset, code->program_index,
        used_gp, std::move(words), std::move(*table)};
}
}
