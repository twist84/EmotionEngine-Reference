#pragma once

#include <ee_reference/discovery.hpp>

#include <array>
#include <expected>
#include <optional>

namespace ee_reference::analysis
{
enum class e_fixed_stride_error { invalid_bound, work_limit };

struct s_fixed_stride_target
{
    std::uint32_t index;
    std::optional<std::uint32_t> address, word;
    std::optional<std::size_t> program;
    std::optional<std::uint64_t> file_offset;
    std::optional<e_mapping_error> mapping_error;
};

struct s_fixed_stride_transfer
{
    std::uint32_t start, jump_pc, base, stride;
    unsigned index_register, target_register;
    std::size_t program;
    std::uint64_t file_offset;
    std::array<std::uint32_t,6> words;
    std::optional<std::uint32_t> supplied_count;
    std::vector<s_fixed_stride_target> targets;
};

// A lexical shape, not a proven reaching definition or bound. Only
// LUI; ADDIU/ORI; SLL; ADDU; JR; NOP in one unique executable mapping.
// No guessed extent, wraparound candidates, or inferred ownership.
inline std::expected<std::optional<s_fixed_stride_transfer>,e_fixed_stride_error>
inspect_fixed_stride_transfer(const elf::c_file& file,std::uint32_t start,
    std::optional<std::uint32_t> count = {},std::size_t max_entries = 4096u,
    std::size_t max_mapping_work = 16000000u)
{
    using e = e_fixed_stride_error;
    if (count && *count == 0u)
    {
        return std::unexpected(e::invalid_bound);
    }
    const auto cost = std::size_t{file.header().phnum};
    if ((count && (*count > max_entries || *count > 4096u)) ||
        cost > max_mapping_work ||
        (cost != 0u && count && *count > (max_mapping_work - cost) / cost))
    {
        return std::unexpected(e::work_limit);
    }
    const auto mapping = map_executable(file,start,24u);
    if (!mapping)
    {
        return std::nullopt;
    }
    std::array<std::uint32_t,6> w{};
    for (std::size_t i = 0u; i < w.size(); ++i)
    {
        w[i] = elf::detail::u32(mapping->bytes,i*4u);
    }
    const auto rs = [](std::uint32_t n) { return (n >> 21u) & 31u; };
    const auto rt = [](std::uint32_t n) { return (n >> 16u) & 31u; };
    const auto rd = [](std::uint32_t n) { return (n >> 11u) & 31u; };
    const auto base_reg = rt(w[0]);
    const auto index = rt(w[2]);
    const auto scaled = rd(w[2]);
    const auto shift = (w[2] >> 6u) & 31u;
    const auto target = rd(w[3]);
    const auto extension = w[1] >> 26u;
    if ((w[0] >> 21u) != (15u << 5u) || base_reg == 0u ||
        (extension != 9u && extension != 13u) ||
        rs(w[1]) != base_reg || rt(w[1]) != base_reg ||
        (w[2] & 0xffe0003fu) != 0u || shift < 2u ||
        index == 0u || index == base_reg || scaled == 0u || scaled == base_reg ||
        (w[3] & 0xfc0007ffu) != 0x21u || target == 0u ||
        !((rs(w[3]) == base_reg && rt(w[3]) == scaled) ||
          (rs(w[3]) == scaled && rt(w[3]) == base_reg)) ||
        w[4] != ((target << 21u) | 8u) || w[5] != 0u)
    {
        return std::nullopt;
    }
    const auto hi = std::int64_t{w[0] & 0xffffu} * 65536;
    const auto lo = std::int64_t{w[1] & 0xffffu};
    const auto base = extension == 13u ? (hi | lo) :
        hi + lo - ((lo & 0x8000) != 0 ? 65536 : 0);
    if (base < 0 || base > 0xffffffffLL || (base & 3) != 0)
    {
        return std::nullopt;
    }
    s_fixed_stride_transfer result{start,start+16u,static_cast<std::uint32_t>(base),
        std::uint32_t{1} << shift,index,target,mapping->program_index,mapping->file_offset,w,count,{}};
    for (std::uint32_t i = 0u; count && i < *count; ++i)
    {
        s_fixed_stride_target entry{i,{},{},{},{},{}};
        const auto address = std::uint64_t{result.base} + std::uint64_t{i} * result.stride;
        if (address > 0xffffffffULL)
        {
            entry.mapping_error = e_mapping_error::invalid_range;
        }
        else
        {
            entry.address = static_cast<std::uint32_t>(address);
            const auto code = map_executable(file,*entry.address,4u);
            if (!code)
            {
                entry.mapping_error = code.error();
            }
            else
            {
                entry.word = elf::detail::u32(code->bytes,0u);
                entry.program = code->program_index;
                entry.file_offset = code->file_offset;
            }
        }
        result.targets.push_back(entry);
    }
    return std::optional<s_fixed_stride_transfer>{std::move(result)};
}
}
