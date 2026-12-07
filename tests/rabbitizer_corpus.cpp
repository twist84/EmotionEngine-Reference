#include <ee_reference/ee_encoding_audit.hpp>
#include <ee_reference/ee_flow.hpp>
#include <ee_reference/primary_constraints.hpp>
#include <ee_reference/reference.hpp>

#include <array>
#include <iomanip>
#include <iostream>
#include <set>

namespace ee = ee_reference;

// Sidecar only: the default H3.2 stream remains byte-identical.
int main(int argc, char** argv)
{
    const bool context = argc == 2 && std::string_view(argv[1]) == "--context";
    if (argc != 1 && !context)
    {
        return 3;
    }
    std::set<std::uint32_t> words;
    std::size_t leaves = 0u;
    for (const auto& ins : ee::all_instructions())
    {
        if (ins.domain != ee::e_domain::r5900 && ins.domain != ee::e_domain::cop2_macro)
        {
            continue;
        }
        ++leaves;
        words.insert(ins.value);
        for (unsigned bit = 0u; bit < 32u; ++bit)
        {
            words.insert(ins.value ^ (std::uint32_t{1} << bit));
        }
        for (const auto pattern : {0xffffffffu,0x55555555u,0xaaaaaaaau,0x01234567u})
        {
            words.insert(ins.value | (pattern & ~ins.mask));
        }
    }
    // Directed aggregate fields and noncanonical contexts, not a
    // complete enumeration of all 32-bit instruction words.
    for (unsigned field = 0u; field < 32u; ++field)
    {
        words.insert(0x0000000fu | (field << 6u));
        words.insert(0x70000030u | (field << 6u));
        words.insert(0x70000031u | (field << 6u));
        words.insert(0x4a030032u | (field << 6u));
        words.insert(0x48220000u | (field << 11u));
        words.insert(0x48220001u | (field << 11u));
    }
    // Independent positive controls and known unsupported generic MIPS
    // encodings; recognition is not the same as instruction legality.
    for (const auto raw : {0x00221820u,0x00851821u,0x4a030432u,0x4bc209ffu,
        0x4b8209ffu,0x4a02017du,0x0022001cu,0xc0220000u,0xe0220000u})
    {
        words.insert(raw);
    }
    if (leaves == 0u || words.size() > 65536u)
    {
        return 1;
    }
    std::set<std::string_view> identities;
    for (const auto raw : words)
    {
        const auto decoded = ee::decode_ee(raw);
        const auto* ins = decoded.instruction;
        if (ins != nullptr)
        {
            identities.insert(ins->identity);
        }
        const auto primary = ins != nullptr ?
            ee::specified_encoding_fields(*ins,raw) : ee::e_spec_constraint::no_observation;
        const auto vi = ins != nullptr ?
            ee::specified_vu_vi_range(*ins,raw) : ee::e_spec_constraint::no_observation;
        if (context)
        {
            const auto audit = ee::audit_ee_word_encoding(raw);
            const auto operand = ins != nullptr ? ee::specified_vu_operand_fields(*ins,raw) :
                ee::e_spec_constraint::no_observation;
            auto format = ee::e_spec_constraint::no_observation;
            if (ins != nullptr && ins->name == "pmfhl" && primary == ee::e_spec_constraint::matches)
            {
                format = audit.pmfhl_format ? ee::e_spec_constraint::matches : ee::e_spec_constraint::outside;
            }
            const auto flow = ee::analysis::ee_transfer(0x00100000u,raw);
            std::cout << std::hex << std::setw(8) << std::setfill('0') << raw << std::dec
                << '\t' << static_cast<unsigned>(operand)
                << '\t' << static_cast<unsigned>(format)
                << '\t' << static_cast<unsigned>(audit.branch_link_source)
                << '\t' << static_cast<unsigned>(audit.packed_shift_range)
                << '\t' << static_cast<unsigned>(audit.register_jump_source)
                << '\t' << static_cast<unsigned>(audit.fcr_index)
                << '\t' << static_cast<unsigned>(flow.kind)
                << '\t' << flow.likely << '\t' << flow.link
                << '\t' << (ins != nullptr ? ins->effect_hints : "")
                << '\t';
            if (ins != nullptr)
            {
                for (const auto& op : ee::instruction_operands(*ins))
                {
                    // Raw encoded units, including fields of noncanonical words.
                    std::cout << op.name << ':' << static_cast<unsigned>(op.kind)
                        << ':' << static_cast<unsigned>(op.access)
                        << ':' << ee::extract_operand(raw,op)
                        << ':' << ee::extract_bits(raw,op.component_bits) << ';';
                }
            }
            std::cout << '\n';
            continue;
        }
        std::cout << std::hex << std::setw(8) << std::setfill('0') << raw << std::dec
            << '\t' << (ins != nullptr ? ins->identity : "-")
            << '\t' << (ins != nullptr ? ins->name : "-")
            << '\t' << static_cast<unsigned>(decoded.status)
            << '\t' << static_cast<unsigned>(primary)
            << '\t' << static_cast<unsigned>(vi) << '\n';
    }
    std::cerr << "EE leaves: " << leaves << "; reached identities: " << identities.size()
        << "; unique words: " << words.size() << '\n';
    return identities.size() == leaves && std::cout ? 0 : 2;
}
