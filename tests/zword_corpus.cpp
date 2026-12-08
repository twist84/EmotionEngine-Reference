#include <ee_reference/disassembly.hpp>
#include <ee_reference/ee_encoding_audit.hpp>
#include <ee_reference/primary_constraints.hpp>

#include <charconv>
#include <iostream>
#include <set>
#include <string>

namespace ee = ee_reference;

int main()
{
    constexpr std::size_t max_words = 65536u;
    constexpr std::uint32_t pc = 0x00100000u;
    std::set<std::uint32_t> words;
    std::string line;
    for (; std::getline(std::cin, line);)
    {
        std::uint32_t word{};
        const auto parsed = std::from_chars(line.data(), line.data() + line.size(), word, 16);
        if (line.size() != 8u || parsed.ec != std::errc{} ||
            parsed.ptr != line.data() + line.size() || !words.insert(word).second ||
            words.size() > max_words)
        {
            return 1;
        }
    }
    if (!std::cin.eof() || words.empty())
    {
        return 2;
    }
    for (unsigned field = 0u; field < 32u; ++field)
    {
        words.insert(0x4a000039u | (field << 11u));
        for (unsigned component = 0u; component < 4u; ++component)
        {
            const auto word = 0x4a0003bdu | (field << 16u) | (component << 23u);
            words.insert(word);
            words.insert(word | 0x00200000u);
        }
        for (const auto base : {0x48420000u, 0x48c20000u, 0x48220000u, 0x48a20000u})
        {
            words.insert(base | (field << 11u));
            words.insert(base | (field << 11u) | 1u);
            words.insert(base | (field << 11u) | 2u);
        }
        words.insert(0x46000084u | (field << 16u));
        words.insert(0x4a030832u | (field << 6u));
    }
    for (unsigned mask = 0u; mask < 16u; ++mask)
    {
        words.insert(0x4a020bfeu | (mask << 21u));
        words.insert(0x4a020bffu | (mask << 21u));
    }
    for (const auto base : {0x04180000u, 0x04190000u})
    {
        for (const auto immediate : {0u, 7u, 8u, 15u, 16u, 0x7fffu, 0x8000u, 0xffffu})
        {
            words.insert(base | immediate);
        }
    }
    for (unsigned low = 0u; low < 2048u; ++low)
    {
        for (const auto base : {0x4002c000u, 0x4002c800u, 0x4082c000u, 0x4082c800u})
        {
            words.insert(base | low);
        }
    }
    words.insert(0x4a0003bfu);
    if (words.size() > max_words)
    {
        return 3;
    }
    std::set<std::string_view> identities;
    std::size_t leaves = 0u;
    for (const auto& instruction : ee::all_instructions())
    {
        if (instruction.domain == ee::e_domain::r5900 || instruction.domain == ee::e_domain::cop2_macro)
        {
            ++leaves;
        }
    }
    for (const auto word : words)
    {
        const auto decoded = ee::decode_ee(word);
        const auto* ins = decoded.instruction;
        if (ins)
        {
            identities.insert(ins->identity);
        }
        const auto fixed = ins ? ee::specified_encoding_fields(*ins, word) : ee::e_spec_constraint::no_observation;
        const auto vi = ins ? ee::specified_vu_vi_range(*ins, word) : ee::e_spec_constraint::no_observation;
        const auto operand = ins ? ee::specified_vu_operand_fields(*ins, word) : ee::e_spec_constraint::no_observation;
        const auto audit = ee::audit_ee_word_encoding(word);
        std::cout << "{\"word\":" << word
            << ",\"fixed_fields\":" << static_cast<unsigned>(fixed)
            << ",\"vi_range\":" << static_cast<unsigned>(vi)
            << ",\"operand_fields\":" << static_cast<unsigned>(operand)
            << ",\"packed_shift_range\":" << static_cast<unsigned>(audit.packed_shift_range)
            << ",\"fcr_index\":" << static_cast<unsigned>(audit.fcr_index)
            << ",\"branch_link_source\":" << static_cast<unsigned>(audit.branch_link_source)
            << ",\"register_jump_source\":" << static_cast<unsigned>(audit.register_jump_source)
            << ",\"instruction\":" << ee::disassembly_json(ee::disassemble(decoded, {pc}), pc)
            << "}\n";
    }
    std::cerr << "EE leaves: " << leaves << "; reached: " << identities.size()
        << "; unique words: " << words.size() << '\n';
    return leaves != 0u && identities.size() == leaves && std::cout ? 0 : 4;
}
