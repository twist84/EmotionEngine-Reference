#pragma once

#include "candidate_browser.hpp"
#include <ee_reference/primary_vu_placement.hpp>

namespace ee_ida
{
inline constexpr std::size_t max_instruction_records = 4096;
enum class e_instruction_mode { ee, vu0, vu1 };
enum class e_instruction_error { invalid_range, invalid_pc, work_limit, unavailable_byte };

struct s_instruction_row
{
    std::uint64_t ea;
    std::uint32_t pc;
    ee::s_disassembly disassembly;
    std::optional<std::uint32_t> pair_controls;
    std::uint64_t snapshot_ea;
    std::array<std::uint8_t, 8> snapshot{};
    unsigned snapshot_size;
};

struct s_instruction_report
{
    e_instruction_mode mode;
    std::vector<s_instruction_row> rows;
};

inline std::string instruction_operands_text(const ee::s_decoded& decoded)
{
    std::string result;
    if (decoded.instruction != nullptr)
    {
        for (const auto& operand : ee::instruction_operands(*decoded.instruction))
        {
            if (!result.empty())
            {
                result += "; ";
            }
            result += operand.name;
            result += "=";
            result += ee::format_operand(decoded.raw, operand);
            result += " (";
            result += ee::access_name(operand.access);
            result += ")";
        }
    }
    return result;
}

template<typename t_read>
std::expected<s_instruction_report, e_instruction_error> inspect_instructions(
    e_instruction_mode mode, std::uint64_t start, std::size_t count,
    std::uint32_t pc, t_read read)
{
    using enum e_instruction_error;
    if (mode != e_instruction_mode::ee && mode != e_instruction_mode::vu0 &&
        mode != e_instruction_mode::vu1)
    {
        return std::unexpected(invalid_range);
    }
    if (count == 0 || count > max_instruction_records)
    {
        return std::unexpected(work_limit);
    }
    const bool scalar = mode == e_instruction_mode::ee;
    const unsigned stride = scalar ? 4u : 8u;
    const auto unit = mode == e_instruction_mode::vu1 ? ee::e_vu_unit::vu1 : ee::e_vu_unit::vu0;
    const std::uint64_t limit = scalar ? 0x100000000ULL : ee::primary_vu_memory(unit, true)->size_bytes;
    const auto extent = std::uint64_t{count} * stride;
    if (start % 4u != 0 || start > UINT64_MAX - extent)
    {
        return std::unexpected(invalid_range);
    }
    if (pc % stride != 0 || pc >= limit || extent > limit - pc)
    {
        return std::unexpected(invalid_pc);
    }
    s_instruction_report report{mode, {}};
    report.rows.reserve(count * (scalar ? 1u : 2u));
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto ea = start + i * stride;
        const auto guest_pc = pc + static_cast<std::uint32_t>(i * stride);
        std::array<std::uint8_t, 8> bytes{};
        for (unsigned j = 0; j < stride; ++j)
        {
            const auto byte = read(ea + j);
            if (!byte)
            {
                return std::unexpected(unavailable_byte);
            }
            bytes[j] = *byte;
        }
        const auto word = [&](unsigned offset)
        {
            std::uint32_t raw = 0;
            for (unsigned j = 0; j < 4; ++j)
            {
                raw |= std::uint32_t{bytes[offset + j]} << (8u * j);
            }
            return raw;
        };
        const ee::s_disassembly_options options{guest_pc, unit};
        if (scalar)
        {
            report.rows.push_back({ea, guest_pc, ee::disassemble(ee::decode_ee(word(0)), options),
                {}, ea, bytes, stride});
        }
        else
        {
            const auto pair = ee::decode_vu_pair(word(0), word(4));
            report.rows.push_back({ea + 4u, guest_pc, ee::disassemble(pair.upper, options),
                pair.control_bits, ea, bytes, stride});
            report.rows.push_back({ea, guest_pc, ee::disassemble(pair.lower, options),
                pair.control_bits, ea, bytes, stride});
        }
    }
    return report;
}

template<typename t_read>
bool instruction_snapshot_matches(const s_instruction_row& row, t_read read)
{
    for (unsigned i = 0; i < row.snapshot_size; ++i)
    {
        const auto current = read(row.snapshot_ea + i);
        if (!current || *current != row.snapshot[i])
        {
            return false;
        }
    }
    return true;
}
}
