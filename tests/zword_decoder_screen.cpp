#include <ee_reference/primary_constraints.hpp>
#include <ee_reference/reference.hpp>

#include <initializer_list>

namespace ee = ee_reference;

namespace
{
using e_constraint = ee::e_spec_constraint;

const ee::s_operand* operand(const ee::s_instruction& instruction, std::string_view name)
{
    for (const auto& entry : ee::instruction_operands(instruction))
    {
        if (entry.name == name)
        {
            return &entry;
        }
    }
    return nullptr;
}

bool fixed(std::uint32_t word, std::string_view name, e_constraint expected)
{
    const auto decoded = ee::decode_ee(word);
    return decoded.instruction && decoded.instruction->name == name &&
        ee::specified_encoding_fields(*decoded.instruction, word) == expected;
}
}

// Directed native evidence for the pinned Zword source screen.
// This does not execute or emulate the peer decoder.
int main()
{
    for (unsigned fs = 0u; fs < 32u; ++fs)
    {
        const auto word = 0x4a000039u | (fs << 11u);
        if (!fixed(word, "vcallmsr", fs == 27u ? e_constraint::matches : e_constraint::outside))
        {
            return 1;
        }
        const auto decoded = ee::decode_ee(word);
        const auto* cmsar = operand(*decoded.instruction, "cmsar0");
        if (!cmsar || cmsar->kind != ee::e_operand_kind::control ||
            cmsar->access != ee::e_access::read || cmsar->first.width != 0u)
        {
            return 2;
        }
    }
    for (unsigned ft = 0u; ft < 32u; ++ft)
    {
        for (unsigned component = 0u; component < 4u; ++component)
        {
            const auto word = 0x4a0003bdu | (ft << 16u) | (component << 23u);
            if (!fixed(word, "vsqrt", e_constraint::matches) ||
                !fixed(word | 0x00200000u, "vsqrt", e_constraint::outside))
            {
                return 3;
            }
            const auto decoded = ee::decode_ee(word);
            const auto* source = operand(*decoded.instruction, "ft");
            if (!source || source->kind != ee::e_operand_kind::vf_component ||
                ee::extract_operand(word, *source) != ft ||
                ee::extract_bits(word, source->component_bits) != component)
            {
                return 4;
            }
        }
    }
    if (!fixed(0x4a0003bfu, "vwaitq", e_constraint::matches))
    {
        return 5;
    }
    for (unsigned mask = 0u; mask < 16u; ++mask)
    {
        const auto load = 0x4a020bfeu | (mask << 21u);
        const auto store = load | 1u;
        const auto l = ee::decode_ee(load);
        const auto s = ee::decode_ee(store);
        const bool one_hot = mask == 1u || mask == 2u || mask == 4u || mask == 8u;
        if (!l.instruction || l.instruction->name != "vilwr" ||
            ee::specified_vu_operand_fields(*l.instruction, load) !=
                (one_hot ? e_constraint::matches : e_constraint::outside) ||
            !s.instruction || s.instruction->name != "viswr" ||
            ee::specified_vu_operand_fields(*s.instruction, store) != e_constraint::no_observation)
        {
            return 6;
        }
    }
    for (unsigned immediate = 0u; immediate <= 0xffffu; ++immediate)
    {
        for (const auto base : {0x04180000u, 0x04190000u})
        {
            const auto word = base | immediate;
            const auto decoded = ee::decode_ee(word);
            if (!decoded.instruction ||
                decoded.instruction->name != (base == 0x04180000u ? "mtsab" : "mtsah"))
            {
                return 7;
            }
            const auto* value = operand(*decoded.instruction, "immediate");
            if (!value || value->kind != ee::e_operand_kind::unsigned_immediate ||
                value->width != 16u || value->effective_width != (base == 0x04180000u ? 4u : 3u) ||
                ee::extract_operand(word, *value) != immediate ||
                ee::immediate_value(word, *value) != immediate)
            {
                return 8;
            }
        }
    }
    for (unsigned immediate = 0u; immediate < 32u; ++immediate)
    {
        const auto word = 0x4a030832u | (immediate << 6u);
        const auto decoded = ee::decode_ee(word);
        if (!decoded.instruction || decoded.instruction->name != "viaddi")
        {
            return 9;
        }
        const auto* value = operand(*decoded.instruction, "immediate");
        const auto expected = static_cast<int>(immediate) - (immediate >= 16u ? 32 : 0);
        if (!value || value->kind != ee::e_operand_kind::signed_immediate ||
            value->width != 5u || ee::immediate_value(word, *value) != expected)
        {
            return 10;
        }
    }
    for (unsigned ft = 0u; ft < 32u; ++ft)
    {
        const auto word = 0x46000084u | (ft << 16u);
        if (!fixed(word, "sqrt_s", e_constraint::matches))
        {
            return 11;
        }
        const auto decoded = ee::decode_ee(word);
        const auto* source = operand(*decoded.instruction, "ft");
        if (!source || source->kind != ee::e_operand_kind::fpr ||
            ee::extract_operand(word, *source) != ft || operand(*decoded.instruction, "fs"))
        {
            return 12;
        }
    }
    return 0;
}
