#pragma once

#include <ee_reference/reference.hpp>

#include <array>

namespace ee_reference
{
// The wrapper calling a helper is not evidence of architectural
// availability or of the helper's complete behavior.
enum class e_vu_dispatch_observation { no_observation, calls_helper, empty_wrapper };

struct s_vu_dispatch_observation
{
    std::string_view name;
    unsigned vu0_line;
    unsigned vu1_line;
    e_vu_dispatch_observation vu0;
    e_vu_dispatch_observation vu1;
};

inline constexpr s_vu_dispatch_observation vu_dispatch_observations[] =
{
    {"mfp", 3013, 3377, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"waitp", 3014, 3378, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"esadd", 3015, 3379, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"ersadd", 3016, 3380, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"eleng", 3017, 3381, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"erleng", 3018, 3382, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"eatanxy", 3019, 3383, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"eatanxz", 3020, 3384, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"esum", 3021, 3385, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"ercpr", 3022, 3386, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"esqrt", 3023, 3387, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"ersqrt", 3024, 3388, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"esin", 3025, 3389, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"eatan", 3026, 3390, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"eexp", 3027, 3391, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"xitop", 3028, 3392, e_vu_dispatch_observation::calls_helper, e_vu_dispatch_observation::calls_helper},
    {"xgkick", 3029, 3393, e_vu_dispatch_observation::empty_wrapper, e_vu_dispatch_observation::calls_helper},
    {"xtop", 3030, 3394, e_vu_dispatch_observation::empty_wrapper, e_vu_dispatch_observation::calls_helper},
};

constexpr e_vu_dispatch_observation observe_vu_dispatch(const s_instruction& instruction, e_vu_unit unit)
{
    if (instruction.domain == e_domain::vu_lower)
    {
        for (const auto& record : vu_dispatch_observations)
        {
            if (record.name == instruction.name)
            {
                return unit == e_vu_unit::vu0 ? record.vu0 : record.vu1;
            }
        }
    }
    return e_vu_dispatch_observation::no_observation;
}

// A deliberately partial VF-lane and selected VI-load projection. These
// masks describe the pinned scoreboard observation, not architectural
// operand consumption, execution ordering or complete dependencies.
struct s_vu_lane_observation
{
    bool covered = false;
    std::array<unsigned, 32> read{};
    std::array<unsigned, 32> write{};
    std::optional<unsigned> vi_load;
};

constexpr unsigned vu_lane_bit(char component)
{
    switch (component)
    {
    case 'x': return 8;
    case 'y': return 4;
    case 'z': return 2;
    case 'w': return 1;
    default: return 0;
    }
}

constexpr s_vu_lane_observation observe_vu_lanes(s_decoded decoded)
{
    s_vu_lane_observation result;
    if (!decoded.instruction || decoded.status == e_selector_status::literal)
    {
        return result;
    }
    const auto& instruction = *decoded.instruction;
    const auto name = instruction.name;
    const auto upper = instruction.domain == e_domain::vu_upper;
    const auto lower = instruction.domain == e_domain::vu_lower;
    const auto word = decoded.raw;
    const auto mask = extract_bits(word, {21, 4});
    const auto fs = extract_bits(word, {11, 5});
    const auto ft = extract_bits(word, {16, 5});
    const auto fd = extract_bits(word, {6, 5});
    const auto add_read = [&](unsigned reg, unsigned lanes)
    {
        if (reg != 0)
        {
            result.read[reg] |= lanes;
        }
    };
    const auto add_write = [&](unsigned reg, unsigned lanes)
    {
        if (reg != 0)
        {
            result.write[reg] |= lanes;
        }
    };

    // Selected named upper forms only; do not extrapolate to unknown
    // selectors or the full ACC/flag dependency set.
    if (upper)
    {
        if (name == "nop")
        {
            result.covered = true;
        }
        else if (name == "clip")
        {
            add_read(fs, 14);
            add_read(ft, 1);
            result.covered = true;
        }
        else if (name == "opmula" || name == "opmsub")
        {
            add_read(fs, 14);
            add_read(ft, 14);
            if (name == "opmsub")
            {
                add_write(fd, 14);
            }
            result.covered = true;
        }
        else if (name == "add" || name == "sub" || name == "mul" ||
            name == "madd" || name == "msub" || name == "max" || name == "mini")
        {
            add_read(fs, mask);
            add_read(ft, mask);
            add_write(fd, mask);
            result.covered = true;
        }
        else if (name == "addx" || name == "addy" || name == "addz" || name == "addw")
        {
            add_read(fs, mask);
            add_read(ft, vu_lane_bit(name.back()));
            add_write(fd, mask);
            result.covered = true;
        }
    }
    else if (lower)
    {
        if (name == "move" || name == "mr32")
        {
            unsigned source_mask = mask;
            if (name == "mr32")
            {
                source_mask = 0;
                for (unsigned lane = 0; lane < 4; ++lane)
                {
                    if ((mask & (8u >> lane)) != 0)
                    {
                        source_mask |= 8u >> ((lane + 1) % 4);
                    }
                }
            }
            add_read(fs, source_mask);
            add_write(ft, mask);
            result.covered = true;
        }
        else if (name == "lq" || name == "lqi" || name == "lqd" || name == "mfp")
        {
            add_write(ft, mask);
            result.covered = true;
        }
        else if (name == "sq" || name == "sqi" || name == "sqd")
        {
            add_read(fs, mask);
            result.covered = true;
        }
        else if (name == "ilw" || name == "ilwr")
        {
            if ((ft & 15u) != 0)
            {
                result.vi_load = ft & 15u;
            }
            result.covered = true;
        }
        else if (name == "div" || name == "sqrt" || name == "rsqrt")
        {
            if (name != "sqrt")
            {
                add_read(fs, 8u >> extract_bits(word, {21, 2}));
            }
            add_read(ft, 8u >> extract_bits(word, {23, 2}));
            result.covered = true;
        }
    }
    return result;
}

struct s_vu_pair_lane_observation
{
    s_vu_lane_observation upper;
    s_vu_lane_observation lower;
    bool lower_literal;
    // Simultaneous write mask only; not a collision resolution rule.
    std::array<unsigned, 32> shared_write_lanes{};
};

constexpr s_vu_pair_lane_observation observe_vu_pair_lanes(std::uint32_t lower, std::uint32_t upper)
{
    const auto pair = decode_vu_pair(lower, upper);
    s_vu_pair_lane_observation result{observe_vu_lanes(pair.upper),
        observe_vu_lanes(pair.lower), pair.lower.status == e_selector_status::literal, {}};
    for (std::size_t reg = 0; reg < result.shared_write_lanes.size(); ++reg)
    {
        result.shared_write_lanes[reg] = result.upper.write[reg] & result.lower.write[reg];
    }
    return result;
}

// Pinned VU1 model delays in model cycles, not physical timing.
inline constexpr unsigned observed_vu1_vf_ready_delay = 4;
inline constexpr unsigned observed_vu1_vi_load_ready_delay = 4;
}
