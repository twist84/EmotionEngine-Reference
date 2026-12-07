#pragma once

#include <ee_reference/reference.hpp>

#include <array>

namespace ee_reference::analysis
{
enum class e_partial_access { load, store };

struct s_partial_access
{
    e_partial_access access;
    unsigned width, base, reg;
    bool left;
    int offset;
};

constexpr int signed_offset(std::uint32_t word)
{
    const auto raw = static_cast<int>(word & 0xffffu);
    return raw < 0x8000 ? raw : raw - 0x10000;
}

constexpr std::optional<s_partial_access> partial_access(std::uint32_t word)
{
    const auto opcode = word >> 26;
    const auto base = (word >> 21) & 31u;
    const auto reg = (word >> 16) & 31u;
    const auto offset = signed_offset(word);
    switch (opcode)
    {
    case 0x22: return s_partial_access{e_partial_access::load, 4, base, reg, true, offset};
    case 0x26: return s_partial_access{e_partial_access::load, 4, base, reg, false, offset};
    case 0x2a: return s_partial_access{e_partial_access::store, 4, base, reg, true, offset};
    case 0x2e: return s_partial_access{e_partial_access::store, 4, base, reg, false, offset};
    case 0x1a: return s_partial_access{e_partial_access::load, 8, base, reg, true, offset};
    case 0x1b: return s_partial_access{e_partial_access::load, 8, base, reg, false, offset};
    case 0x2c: return s_partial_access{e_partial_access::store, 8, base, reg, true, offset};
    case 0x2d: return s_partial_access{e_partial_access::store, 8, base, reg, false, offset};
    default: return std::nullopt;
    }
}

struct s_unaligned_pair
{
    std::size_t first, second;
    e_partial_access access;
    unsigned width, base, reg;
    int offset;
};

// The caller supplies a single straight-line block (no alternate entries
// or delay-slot boundaries). Only exact NOPs may intervene. This is
// evidence of complementary accesses, never permission to combine them.
constexpr std::optional<s_unaligned_pair> unaligned_pair(
    std::span<const std::uint32_t> block, std::size_t first)
{
    if (first >= block.size())
    {
        return std::nullopt;
    }
    const auto a = partial_access(block[first]);
    if (!a || (a->access == e_partial_access::load && (a->base == a->reg || a->reg == 0)))
    {
        return std::nullopt;
    }
    for (std::size_t second = first + 1;
         second < block.size() && second - first <= 5; ++second)
    {
        if (block[second] == 0)
        {
            continue;
        }
        const auto b = partial_access(block[second]);
        if (!b || a->access != b->access || a->width != b->width ||
            a->base != b->base || a->reg != b->reg || a->left == b->left)
        {
            return std::nullopt;
        }
        const int left = a->left ? a->offset : b->offset;
        const int right = a->left ? b->offset : a->offset;
        if (left - right == static_cast<int>(a->width) - 1)
        {
            return s_unaligned_pair{first, second, a->access, a->width, a->base, a->reg, right};
        }
        return std::nullopt;
    }
    return std::nullopt;
}

enum class e_address_access { load, store };

struct s_address_hint
{
    e_address_access access;
    unsigned base, reg, width;
    std::uint32_t address;
    std::size_t origin;
    bool partial;
};

struct s_constant
{
    std::uint32_t low_word;
    // Index of the last modeled defining instruction; no value for seeds.
    std::optional<std::size_t> origin;
};

using t_address_constants = std::array<std::optional<s_constant>, 32>;

// Low-32-bit address observations only. No full GPR, memory or exception
// execution model. Unsupported words stop the block scan. The caller
// establishes entry, straight-line flow and any initial GP evidence.
class c_address_block
{
public:
    constexpr explicit c_address_block(std::optional<std::uint32_t> gp = {})
    {
        m_registers[0] = s_constant{0, {}};
        if (gp)
        {
            m_registers[28] = s_constant{*gp, {}};
        }
    }

    constexpr std::optional<s_constant> constant(unsigned reg) const
    {
        return reg < m_registers.size() ? m_registers[reg] : std::nullopt;
    }

    // Additive snapshot interface for bounded graph analysis. The caller
    // establishes the provenance of the supplied low words.
    static constexpr c_address_block from_constants(const t_address_constants& constants)
    {
        c_address_block block;
        block.m_registers = constants;
        block.m_registers[0] = s_constant{0, {}};
        return block;
    }

    constexpr const t_address_constants& constants() const { return m_registers; }

    constexpr bool stopped() const { return m_stopped; }

    constexpr std::optional<s_address_hint> step(std::uint32_t word, std::size_t index)
    {
        if (m_stopped)
        {
            return std::nullopt;
        }
        const unsigned op = word >> 26;
        const unsigned rs = (word >> 21) & 31u;
        const unsigned rt = (word >> 16) & 31u;
        const unsigned rd = (word >> 11) & 31u;
        const auto imm = word & 0xffffu;
        const auto base = m_registers[rs];
        const auto write = [&](unsigned dest, std::optional<std::uint32_t> value)
        {
            if (dest != 0)
            {
                m_registers[dest] = value ? std::optional<s_constant>{{*value, index}} : std::nullopt;
            }
        };
        if (word == 0)
        {
            return std::nullopt;
        }
        if (op == 0x0f && rs == 0)
        {
            write(rt, imm << 16);
            return std::nullopt;
        }
        if (op == 0x09 || op == 0x19 || op == 0x0d || op == 0x0c || op == 0x0e)
        {
            std::optional<std::uint32_t> value;
            if (base)
            {
                const auto lhs = base->low_word;
                if (op == 0x09 || op == 0x19)
                {
                    value = lhs + static_cast<std::uint32_t>(signed_offset(word));
                }
                else if (op == 0x0d)
                {
                    value = lhs | imm;
                }
                else if (op == 0x0c)
                {
                    value = lhs & imm;
                }
                else
                {
                    value = lhs ^ imm;
                }
            }
            write(rt, value);
            return std::nullopt;
        }
        // Exact non-trapping register operations; reject nonzero shift field.
        if (op == 0 && (word & 0x7c0u) == 0)
        {
            const unsigned fct = word & 63u;
            if (fct == 0x21 || fct == 0x2d || fct == 0x25)
            {
                std::optional<std::uint32_t> value;
                if (base && m_registers[rt])
                {
                    const auto rhs = m_registers[rt]->low_word;
                    value = fct == 0x25 ? base->low_word | rhs : base->low_word + rhs;
                }
                write(rd, value);
                return std::nullopt;
            }
        }
        unsigned width = 0;
        bool load = false;
        const auto partial = partial_access(word);
        if (partial)
        {
            width = partial->width;
            load = partial->access == e_partial_access::load;
        }
        else
        {
            switch (op)
            {
            case 0x20: case 0x24: width = 1; load = true; break;
            case 0x21: case 0x25: width = 2; load = true; break;
            case 0x23: case 0x27: width = 4; load = true; break;
            case 0x37: width = 8; load = true; break;
            case 0x1e: width = 16; load = true; break;
            case 0x28: width = 1; break;
            case 0x29: width = 2; break;
            case 0x2b: width = 4; break;
            case 0x3f: width = 8; break;
            case 0x1f: width = 16; break;
            default: break;
            }
        }
        if (width != 0)
        {
            if (load)
            {
                write(rt, std::nullopt);
            }
            if (base)
            {
                return s_address_hint{load ? e_address_access::load : e_address_access::store,
                    rs, rt, width, base->low_word + static_cast<std::uint32_t>(signed_offset(word)),
                    index, partial.has_value()};
            }
            return std::nullopt;
        }
        m_stopped = true;
        return std::nullopt;
    }

private:
    t_address_constants m_registers{};
    bool m_stopped = false;
};
}
