#include <ee_reference/primary_constraints.hpp>
#include <ee_reference/vu_observations.hpp>
#include <ee_reference/coprocessor_access.hpp>

namespace ee = ee_reference;
using constraint = ee::e_spec_constraint;

static_assert(ee::specified_wired_value(47) == constraint::matches);
static_assert(ee::specified_wired_value(48) == constraint::outside);
static_assert(ee::specified_xitop(ee::e_vu_unit::vu0, 0xffffu) == 0xffu);
static_assert(ee::specified_xitop(ee::e_vu_unit::vu1, 0xffffu) == 0x3ffu);

int main()
{
    for (unsigned index = 0; index < 32; ++index)
    {
        if (ee::specified_fcr_index(false, index) !=
                (index == 0 || index == 31 ? constraint::matches : constraint::outside) ||
            ee::specified_fcr_index(true, index) !=
                (index == 31 ? constraint::matches : constraint::outside))
        {
            return 1;
        }
    }
    // The peer read aliases are deliberately not promoted to defined operands.
    if (ee::specified_fcr_index(false, 1) != constraint::outside ||
        !ee::observe_cfc1(1, 1, 0, 0x1234u))
    {
        return 2;
    }
    for (const auto& row : ee::vu_dispatch_observations)
    {
        const ee::s_instruction* selected = nullptr;
        for (const auto& instruction : ee::all_instructions())
        {
            if (instruction.domain == ee::e_domain::vu_lower && instruction.name == row.name)
            {
                selected = &instruction;
            }
        }
        if (!selected ||
            ee::specified_vu_unit(*selected, ee::e_vu_unit::vu0) !=
                (row.name == "xitop" ? constraint::matches : constraint::outside) ||
            ee::specified_vu_unit(*selected, ee::e_vu_unit::vu1) != constraint::matches)
        {
            return 3;
        }
        const bool external = row.name == "xitop" || row.name == "xtop" || row.name == "xgkick";
        if (ee::specified_vu_e_delay(*selected, true) !=
            (external ? constraint::outside : constraint::no_observation))
        {
            return 4;
        }
    }
    for (const auto& row : ee::specified_encodings)
    {
        const auto decoded = ee::decode(row.domain, row.value);
        if (!decoded.instruction || decoded.instruction->name != row.name ||
            (row.mask & decoded.instruction->mask) != decoded.instruction->mask ||
            (row.value & decoded.instruction->mask) != decoded.instruction->value)
        {
            return 5;
        }
        for (unsigned bit = 0; bit < 32; ++bit)
        {
            const auto mask = std::uint32_t{1} << bit;
            const auto word = row.value ^ mask;
            if (ee::specified_encoding_fields(*decoded.instruction, word) !=
                ((row.mask & mask) ? constraint::outside : constraint::matches))
            {
                return 6;
            }
        }
        if (row.name == "iaddi" || row.name == "viaddi")
        {
            const auto operands = ee::instruction_operands(*decoded.instruction);
            bool found = false;
            for (const auto& operand : operands)
            {
                if (operand.kind != ee::e_operand_kind::signed_immediate)
                {
                    continue;
                }
                found = true;
                for (unsigned imm = 0; imm < 32; ++imm)
                {
                    const auto expected = static_cast<std::int64_t>(imm) - (imm >= 16 ? 32 : 0);
                    if (ee::immediate_value(row.value | (imm << 6u), operand) != expected)
                    {
                        return 7;
                    }
                }
            }
            if (!found)
            {
                return 8;
            }
        }
    }
    return 0;
}
