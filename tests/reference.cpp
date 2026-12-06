#include <ee_reference/reference.hpp>

#include <array>
#include <iostream>

namespace ee = ee_reference;

static_assert(ee::schema_version == 1);
static_assert(ee::all_instructions().size() == 551);
static_assert(ee::sign_extend(0x80000000u, 32) == -2147483648LL);
static_assert(ee::ee_branch_target(0x1000u, 0xffffu) == 0x1000u);
static_assert(ee::ee_jump_target(0x0ffffffcu, 0) == 0x10000000u);
static_assert(ee::decode_ee(0x4a000000u).instruction->name == "vaddx");
static_assert(ee::decode_vu_pair(0xffffffffu, 0x80000000u).lower.status ==
              ee::e_selector_status::literal);
static_assert(ee::decode_ee(0x00210008u).status ==
              ee::e_selector_status::outside_observed_support);

static_assert(ee::decode_ee(0x00210008u).instruction->name == "jr");
static_assert(ee::observed_support(*ee::decode_ee(0x00000008u).instruction, 0x00210008u) ==
              ee::e_support_status::outside_observed_rules);
static_assert(ee::decode_ee(0x4000c801u).instruction->name == "mfc0");
static_assert(ee::observed_support(*ee::decode_ee(0x40000000u).instruction, 0x4000c801u) ==
              ee::e_support_status::matches_observed_rules);
static_assert(ee::decode_ee(0x40000001u).instruction->name == "mfc0");
static_assert(ee::observed_support(*ee::decode_ee(0x40000000u).instruction, 0x40000001u) ==
              ee::e_support_status::outside_observed_rules);
static_assert(ee::decode_ee(0x44c00800u).instruction->name == "ctc1");
static_assert(ee::observed_support(*ee::decode_ee(0x44c00000u).instruction, 0x44c00800u) ==
              ee::e_support_status::outside_observed_rules);
static_assert(ee::decode_ee(0x44c0f800u).instruction->name == "ctc1");
static_assert(ee::observed_support(*ee::decode_ee(0x44c00000u).instruction, 0x44c0f800u) ==
              ee::e_support_status::matches_observed_rules);
static_assert(ee::decode_ee(0x48200001u).instruction->name == "qmfc2");
static_assert(ee::observed_support(*ee::decode_ee(0x48200000u).instruction, 0x48200001u) ==
              ee::e_support_status::matches_observed_rules);
static_assert(ee::decode_ee(0x48200002u).instruction->name == "qmfc2");
static_assert(ee::observed_support(*ee::decode_ee(0x48200000u).instruction, 0x48200002u) ==
              ee::e_support_status::outside_observed_rules);
static_assert(ee::decode_ee(0x07f00000u).instruction->name == "bltzal");
static_assert(ee::observed_support(*ee::decode_ee(0x04100000u).instruction, 0x07f00000u) ==
              ee::e_support_status::outside_observed_rules);

static_assert(ee::numeric_register_name(ee::e_operand_kind::vf, 31) == "vf31");
static_assert(ee::numeric_register_name(ee::e_operand_kind::vi, 16).empty());
static_assert(ee::vu_branch_target(ee::e_vu_unit::vu0, 0xff8u, 0) == 0);
static_assert(ee::vu_branch_target(ee::e_vu_unit::vu1, 0, 0x7feu) == 0x3ff8u);
static_assert(ee::vu_destination_mask(0x4a800000u, *ee::decode_ee(0x4a000000u).instruction) == 4u);

int main()
{
    std::array<unsigned, 4> counts{};
    for (const auto& instruction : ee::all_instructions())
    {
        ++counts[static_cast<std::size_t>(instruction.domain)];
        const auto decoded = ee::decode(instruction.domain, instruction.value);
        if (decoded.instruction != &instruction ||
            ee::find_instruction(instruction.identity) != &instruction ||
            ee::instruction_operands(instruction).size() != instruction.operand_count ||
            ee::instruction_source(instruction.domain).empty())
        {
            std::cerr << instruction.identity << '\n';
            return 1;
        }
        for (const auto& operand : ee::instruction_operands(instruction))
        {
            const auto raw = ee::extract_operand(0xffffffffu, operand);
            if (operand.width != 0 && operand.width < 32 && raw >= (1u << operand.width))
            {
                std::cerr << instruction.identity << ": operand width\n";
                return 2;
            }
        }
    }
    if (counts != std::array<unsigned, 4>{267, 120, 95, 69})
    {
        return 3;
    }
    const auto macro = ee::decode_ee(0x4a000000u);
    const auto ops = ee::instruction_operands(*macro.instruction);
    if (ops.size() != 3 || ops[2].component != "x")
    {
        return 4;
    }
    const ee::s_operand split{"imm", ee::e_operand_kind::unsigned_immediate,
        ee::e_access::read, {0, 11}, {21, 4}, {0, 0}, "", "", "", "", 15, 0, 0};
    if (ee::immediate_value(0x01e007ffu, split) != 32767)
    {
        return 5;
    }
    return 0;
}
