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

// Explicit architectural x/y/z/w words, not host byte layout.
enum class e_vu_memory_op { lq, lqd, lqi, sq, sqd, sqi, ilw, ilwr, isw, iswr };
enum class e_vu_memory_error { invalid_operand, invalid_memory_size, outside_local, e_delay };

struct s_vu_memory_result
{
    unsigned qword, byte_offset, latency;
    bool vf_discarded;
};

// The supplied span represents only the local VU data memory. Reject
// other addresses rather than guessing aliasing, VU0's VU1 aperture,
// or wrapping. Operands are decoded register indices and signed Imm11.
// The upper destination, if present, suppresses the entire lower VF
// write on register identity, including disjoint masks.
constexpr std::expected<s_vu_memory_result, e_vu_memory_error> execute_vu_local_memory(
    s_vu_register_file& regs, std::span<s_vu_vector> memory, bool vu1,
    e_vu_memory_op op, unsigned base, unsigned data, unsigned mask,
    int offset = 0, std::optional<unsigned> upper_destination = {}, bool e_delay = false)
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
    if ((!load_vector && !store_vector && !load_integer && !store_integer) ||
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
    const int address = static_cast<int>(pre_base) + offset;
    if (address < 0 || static_cast<unsigned>(address) >= memory.size())
    {
        return std::unexpected(err::outside_local);
    }
    const auto qword = static_cast<unsigned>(address);
    const auto vector_input = store_vector ? regs.read_vf(data) : s_vu_vector{};
    const auto integer_input = store_integer ? regs.read_vi(data) : std::uint16_t{0};
    const bool discard = load_vector &&
        (data == 0 || (upper_destination && *upper_destination == data));
    if (pre)
    {
        regs.write_vi(base, pre_base);
    }
    if (load_vector && !discard)
    {
        regs.vf[data] = specified_vu_vector_write(regs.read_vf(data), memory[qword], mask, data);
    }
    if (store_vector)
    {
        memory[qword] = specified_vu_vector_write(memory[qword], vector_input, mask, 1);
    }
    if (load_integer)
    {
        for (unsigned lane = 0; lane < 4; ++lane)
        {
            if ((mask & (8u >> lane)) != 0)
            {
                regs.write_vi(data, static_cast<std::uint16_t>(memory[qword][lane]));
            }
        }
    }
    if (store_integer)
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
    return s_vu_memory_result{qword, qword * 16u, 4, discard};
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
}
