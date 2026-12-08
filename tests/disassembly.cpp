#include <ee_reference/disassembly.hpp>

namespace ee = ee_reference;

int main()
{
    const auto add = ee::disassemble(ee::decode_ee(0x2443ffffu));
    if (add.text != "addiu r3, r2, -1")
    {
        return 1;
    }
    const auto load = ee::disassemble(ee::decode_ee(0x8c43fffcu));
    if (load.text != "lw r3, -4(r2)")
    {
        return 2;
    }
    const auto branch = ee::disassemble(ee::decode_ee(0x1043ffffu), {0x1000u});
    if (branch.text != "beq r2, r3, 0x00001000" || branch.target != 0x1000u)
    {
        return 3;
    }
    const auto vector = ee::disassemble(ee::decode_ee(0x4be31040u));
    if (vector.text != "vaddx.xyzw vf1, vf2, vf3.x")
    {
        return 4;
    }
    const auto pair = ee::decode_vu_pair(0x12345678u, 0x800002ffu);
    if (ee::disassemble(pair.upper).text != "nop" ||
        ee::disassemble(pair.lower).text != ".literal 0x12345678")
    {
        return 5;
    }
    const auto unknown = ee::disassemble(ee::decode_ee(0x4c000000u));
    if (unknown.text != ".word 0x4c000000" ||
        ee::disassembly_json(unknown).find("\"identity\":null") == std::string::npos)
    {
        return 6;
    }
    const auto lower = ee::disassemble(ee::decode(ee::e_domain::vu_lower, 0x81e3137cu));
    if (lower.text != "lqi.xyzw vf3, (vi2++)")
    {
        return 7;
    }
    if (ee::quote_json("\"\\\n") != "\"\\\"\\\\\\u000a\"")
    {
        return 8;
    }
    for (const auto& instruction : ee::all_instructions())
    {
        const auto rendered = ee::disassemble(ee::decode(instruction.domain, instruction.value));
        if (rendered.text.empty() || ee::disassembly_json(rendered).empty())
        {
            return 9;
        }
    }
    // EE-ISA pp.262,265,268: data source rt precedes shift-count rs.
    for (const auto base : {0x70000089u, 0x700000c9u, 0x700000e9u})
    {
        const auto decoded = ee::decode_ee(base | (1u << 21u) | (2u << 16u) | (3u << 11u));
        if (!decoded.instruction)
        {
            return 10;
        }
        const auto operands = ee::instruction_operands(*decoded.instruction);
        if (operands.size() != 3u || operands[0].name != "rd" ||
            operands[1].name != "rt" || operands[2].name != "rs" ||
            ee::extract_operand(decoded.raw, operands[0]) != 3u ||
            ee::extract_operand(decoded.raw, operands[1]) != 2u ||
            ee::extract_operand(decoded.raw, operands[2]) != 1u ||
            ee::disassemble(decoded).text != std::string(decoded.instruction->name) + " r3, r2, r1")
        {
            return 11;
        }
    }
    return 0;
}
