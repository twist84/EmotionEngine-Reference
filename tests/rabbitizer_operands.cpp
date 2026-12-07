#include <ee_reference/primary_constraints.hpp>
#include <ee_reference/reference.hpp>

#include <iomanip>
#include <iostream>
#include <set>

namespace ee = ee_reference;

// Independent bounded enumeration of four encoding families, plus
// noncanonical fields. Do not infer hardware legality from peer validity.
int main()
{
    std::set<std::uint32_t> words;
    for (unsigned a = 0; a < 32u; ++a)
    {
        for (unsigned b = 0; b < 32u; ++b)
        {
            for (unsigned imm = 0; imm < 32u; ++imm)
            {
                words.insert(0x4a000032u | (a << 16u) | (b << 11u) | (imm << 6u));
            }
            for (const auto base : {0x48200000u, 0x48a00000u})
            {
                for (unsigned interlock = 0; interlock < 2u; ++interlock)
                {
                    words.insert(base | (a << 16u) | (b << 11u) | interlock);
                }
            }
        }
        for (unsigned lane = 0; lane < 4u; ++lane)
        {
            words.insert(0x4a0003bdu | (a << 16u) | (lane << 23u));
        }
    }
    // Mutate individual reserved bits while retaining the selector.
    for (unsigned bit = 11u; bit <= 15u; ++bit)
    {
        words.insert(0x4a8103bdu | (1u << bit));
    }
    for (unsigned bit = 21u; bit <= 22u; ++bit)
    {
        words.insert(0x4a8103bdu | (1u << bit));
    }
    for (const auto base : {0x48221800u, 0x48a21800u})
    {
        for (unsigned bit = 1u; bit <= 10u; ++bit)
        {
            words.insert(base | (1u << bit));
        }
    }
    if (words.size() != 37019u)
    {
        return 1;
    }
    for (const auto word : words)
    {
        const auto decoded = ee::decode_ee(word);
        const auto* ins = decoded.instruction;
        if (ins == nullptr || (ins->name != "viaddi" && ins->name != "vsqrt" &&
            ins->name != "qmfc2" && ins->name != "qmtc2"))
        {
            return 2;
        }
        std::cout << std::hex << std::setw(8) << std::setfill('0') << word << std::dec
            << '\t' << ins->name
            << '\t' << static_cast<unsigned>(decoded.status)
            << '\t' << static_cast<unsigned>(ee::specified_encoding_fields(*ins,word))
            << '\t' << static_cast<unsigned>(ee::specified_vu_vi_range(*ins,word))
            << '\t';
        for (const auto& op : ee::instruction_operands(*ins))
        {
            std::cout << op.name << ':' << ee::extract_operand(word,op) << ':'
                << ee::extract_bits(word,op.component_bits) << ';';
        }
        std::cout << '\n';
    }
    return std::cout ? 0 : 3;
}
