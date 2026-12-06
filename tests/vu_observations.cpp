#include <ee_reference/vu_observations.hpp>

namespace ee = ee_reference;

constexpr std::uint32_t vf_fields(unsigned mask, unsigned ft, unsigned fs)
{
    return (mask << 21u) | (ft << 16u) | (fs << 11u);
}

constexpr auto add = ee::observe_vu_pair_lanes(0x8000033cu | vf_fields(8, 3, 4),
    vf_fields(8, 2, 1) | (3u << 6u));
static_assert(add.upper.covered && add.lower.covered);
static_assert(add.upper.read[1] == 8 && add.upper.read[2] == 8);
static_assert(add.upper.write[3] == 8 && add.lower.read[4] == 8);
static_assert(add.shared_write_lanes[3] == 8);
constexpr auto literal = ee::observe_vu_pair_lanes(0x8000033cu | vf_fields(8, 3, 4),
    0x80000000u | vf_fields(8, 2, 1) | (3u << 6u));
static_assert(literal.lower_literal && !literal.lower.covered && literal.shared_write_lanes[3] == 0);
constexpr auto clip = ee::observe_vu_lanes(ee::decode(ee::e_domain::vu_upper, 0x1ffu | vf_fields(0, 2, 1)));
static_assert(clip.read[1] == 14 && clip.read[2] == 1);
constexpr auto zero = ee::observe_vu_lanes(ee::decode(ee::e_domain::vu_upper, 0x01e00000u));
static_assert(zero.covered && zero.write[0] == 0 && zero.read[0] == 0);
constexpr auto load = ee::observe_vu_lanes(ee::decode(ee::e_domain::vu_lower, 0x08020000u));
static_assert(load.vi_load == 2u);
static_assert(ee::observed_vu1_vf_ready_delay == 4 && ee::observed_vu1_vi_load_ready_delay == 4);

int main()
{
    for (unsigned mask = 0; mask < 16; ++mask)
    {
        const auto observation = ee::observe_vu_lanes(ee::decode(ee::e_domain::vu_lower,
            0x8000033du | vf_fields(mask, 2, 1)));
        unsigned expected = 0;
        for (unsigned lane = 0; lane < 4; ++lane)
        {
            if ((mask & (8u >> lane)) != 0)
            {
                expected |= 8u >> ((lane + 1) % 4);
            }
        }
        if (!observation.covered || observation.read[1] != expected || observation.write[2] != mask)
        {
            return 1;
        }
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
        if (!selected || ee::observe_vu_dispatch(*selected, ee::e_vu_unit::vu0) != row.vu0 ||
            ee::observe_vu_dispatch(*selected, ee::e_vu_unit::vu1) != row.vu1)
        {
            return 2;
        }
    }
    constexpr auto kick = ee::decode(ee::e_domain::vu_lower, 0x800006fcu);
    static_assert(ee::observe_vu_dispatch(*kick.instruction, ee::e_vu_unit::vu0) ==
        ee::e_vu_dispatch_observation::empty_wrapper);
    static_assert(ee::observe_vu_dispatch(*kick.instruction, ee::e_vu_unit::vu1) ==
        ee::e_vu_dispatch_observation::calls_helper);
    return 0;
}
