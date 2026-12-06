#include <ee_reference/encoding_observations.hpp>

namespace ee = ee_reference;

int main()
{
    for (const auto& rule : ee::encoding_observations)
    {
        const ee::s_instruction* selected = nullptr;
        for (const auto& instruction : ee::all_instructions())
        {
            if (instruction.domain == ee::e_domain::r5900 && instruction.name == rule.name)
            {
                if (selected)
                {
                    return 1;
                }
                selected = &instruction;
            }
        }
        if (!selected || (selected->mask & rule.zero_mask) != 0 ||
            ee::find_encoding_observation(*selected) != &rule ||
            ee::observe_encoding_fields(*selected, selected->value) !=
                ee::e_encoding_observation_status::matches_observed_fields)
        {
            return 2;
        }
        for (unsigned bit = 0; bit < 32; ++bit)
        {
            const auto mask = std::uint32_t{1} << bit;
            const auto word = selected->value ^ mask;
            const auto expected = (mask & selected->mask) != 0
                ? ee::e_encoding_observation_status::selector_mismatch
                : (mask & rule.zero_mask) != 0
                    ? ee::e_encoding_observation_status::outside_observed_fields
                    : ee::e_encoding_observation_status::matches_observed_fields;
            if (ee::observe_encoding_fields(*selected, word) != expected)
            {
                return 3;
            }
        }
    }
    constexpr auto lui = ee::decode_ee(0x3c221234u);
    static_assert(lui.instruction && lui.instruction->name == "lui");
    static_assert(ee::observe_encoding_fields(*lui.instruction, lui.raw) ==
        ee::e_encoding_observation_status::outside_observed_fields);
    static_assert(ee::observed_support(*lui.instruction, lui.raw) == ee::e_support_status::no_observed_rule);
    constexpr auto addiu = ee::decode_ee(0x24840001u);
    static_assert(ee::observe_encoding_fields(*addiu.instruction, addiu.raw) ==
        ee::e_encoding_observation_status::no_observation);
    return 0;
}
