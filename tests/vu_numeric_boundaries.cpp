#include <ee_reference/vu_micro_execution.hpp>
#include <ee_reference/vu_observed_arithmetic.hpp>

namespace ee = ee_reference;

namespace
{
// Independent conversion oracle: normalize integer magnitude by
// repeated shifts, without the candidate's pack/COP1 helpers.
constexpr std::uint32_t integer_to_float(std::uint32_t raw,unsigned fractional)
{
    if (raw == 0)
    {
        return 0;
    }
    const auto sign = raw & 0x80000000u;
    auto magnitude = sign != 0 ? 0u-raw : raw;
    int exponent = 150-static_cast<int>(fractional);
    for (; magnitude >= 0x1000000u; magnitude >>= 1u)
    {
        ++exponent;
    }
    for (; magnitude < 0x800000u; magnitude <<= 1u)
    {
        --exponent;
    }
    return sign | (static_cast<std::uint32_t>(exponent)<<23u) |
        (magnitude & 0x7fffffu);
}

constexpr std::uint32_t float_to_integer(std::uint32_t raw,unsigned fractional)
{
    const unsigned exponent = (raw>>23u)&255u;
    const bool negative = (raw>>31u)!=0;
    const std::uint64_t limit = negative ? 0x80000000ull : 0x7fffffffull;
    if (exponent == 0)
    {
        return 0;
    }
    const int shift = static_cast<int>(exponent+fractional)-150;
    std::uint64_t magnitude = (raw&0x7fffffu)|0x800000u;
    if (shift >= 8)
    {
        magnitude = limit;
    }
    else if (shift >= 0)
    {
        magnitude <<= static_cast<unsigned>(shift);
    }
    else if (shift <= -24)
    {
        magnitude = 0;
    }
    else
    {
        magnitude >>= static_cast<unsigned>(-shift);
    }
    if (magnitude > limit)
    {
        magnitude = limit;
    }
    const auto word = static_cast<std::uint32_t>(magnitude);
    return negative ? 0u-word : word;
}

constexpr std::uint32_t power_word(int power,bool negative)
{
    const auto sign = negative ? 0x80000000u : 0u;
    if (power < -126)
    {
        return sign;
    }
    if (power > 128)
    {
        return sign|0x7fffffffu;
    }
    return sign|(static_cast<std::uint32_t>(power+127)<<23u);
}
}

int main()
{
    constexpr std::array<unsigned,4> widths{0,4,12,15};
    constexpr std::array<std::uint32_t,8> fractions{
        0,1,2,0x3fffffu,0x400000u,0x400001u,0x7ffffeu,0x7fffffu};
    for (const auto fractional : widths)
    {
        // All exponent fields, both signs and mantissa boundaries.
        for (unsigned exponent = 0; exponent < 256; ++exponent)
        {
            for (const auto fraction : fractions)
            {
                for (unsigned sign = 0; sign < 2; ++sign)
                {
                    const auto raw = (sign<<31u)|(exponent<<23u)|fraction;
                    if (ee::evaluate_vu_fixed_candidate(false,raw,fractional) !=
                        float_to_integer(raw,fractional))
                    {
                        return 1;
                    }
                }
            }
        }
        // Integer magnitudes surrounding every power of two, including
        // both signed saturation boundaries and discarded low bits.
        for (unsigned bit = 0; bit < 32; ++bit)
        {
            const auto center = std::uint32_t{1}<<bit;
            for (const auto raw : {center-1u,center,center+1u,0u-center-1u,
                0u-center,0u-center+1u,0u,0xffffffffu})
            {
                if (ee::evaluate_vu_fixed_candidate(true,raw,fractional) !=
                    integer_to_float(raw,fractional))
                {
                    return 2;
                }
            }
        }
    }

    // Raw encoded FTOI/ITOF, all destination masks and fractions.
    // Check four-cycle publication and preservation of all three flags.
    constexpr auto unit = ee::e_vu_unit::vu0;
    constexpr ee::s_vu_vector values{0x4effffffu,0xcf000001u,0x3f7fffffu,0x7fffffffu};
    constexpr ee::s_vu_vector previous{1,2,3,4};
    for (unsigned index = 0; index < widths.size(); ++index)
    {
        for (bool to_float : {false,true})
        {
            for (unsigned mask = 0; mask < 16; ++mask)
            {
                ee::s_vu_micro_state state{};
                std::array<ee::s_vu_vector,256> memory{};
                state.timed.registers.vf[1] = values;
                state.timed.registers.vf[2] = previous;
                state.timed.registers.mac = 0x1234u;
                state.timed.registers.clip = 0x654321u;
                state.timed.clock.external.q.status = 0x789u;
                const unsigned upper = ((to_float ? 0x13cu : 0x17cu)+index) |
                    (mask<<21u)|(2u<<16u)|(1u<<11u);
                const auto issued = ee::execute_vu_micro_pair(state,memory,unit,0x8000033cu,upper);
                if (!issued || issued->stall != 0 || state.timed.registers.read_vf(2) != previous ||
                    !ee::advance_vu_micro_memory(state,memory,unit,3))
                {
                    return 3;
                }
                auto expected = previous;
                for (unsigned lane = 0; lane < 4; ++lane)
                {
                    if ((mask & (8u>>lane)) != 0)
                    {
                        expected[lane] = to_float ? integer_to_float(values[lane],widths[index]) :
                            float_to_integer(values[lane],widths[index]);
                    }
                }
                if (state.timed.registers.read_vf(2) != expected ||
                    state.timed.registers.mac != 0x1234u ||
                    state.timed.registers.clip != 0x654321u ||
                    state.timed.registers.status != 0x789u)
                {
                    return 4;
                }
            }
        }
    }

    // Exact powers of two, avoiding unestablished mantissa rounding.
    using op = ee::e_vu_fdiv_op;
    for (int a = -126; a <= 128; ++a)
    {
        for (int b = -126; b <= 128; ++b)
        {
            for (unsigned signs = 0; signs < 4; ++signs)
            {
                const bool sa = (signs&1u)!=0;
                const bool sb = (signs&2u)!=0;
                const auto div = ee::evaluate_vu_fdiv_candidate(op::div,
                    power_word(a,sa),power_word(b,sb));
                if (!div || div->bits != power_word(a-b,sa!=sb) ||
                    div->invalid || div->zero_division || div->latency != 7)
                {
                    return 5;
                }
                if (b%2 == 0)
                {
                    const auto rsqrt = ee::evaluate_vu_fdiv_candidate(op::rsqrt,
                        power_word(a,sa),power_word(b,sb));
                    if (!rsqrt || rsqrt->bits != power_word(a-b/2,sa) ||
                        rsqrt->invalid != sb || rsqrt->zero_division || rsqrt->latency != 13)
                    {
                        return 6;
                    }
                }
            }
        }
        if (a%2 == 0)
        {
            for (bool negative : {false,true})
            {
                const auto root = ee::evaluate_vu_fdiv_candidate(op::sqrt,0,power_word(a,negative));
                if (!root || root->bits != power_word(a/2,false) || root->invalid != negative ||
                    root->zero_division || root->latency != 7)
                {
                    return 7;
                }
            }
        }
    }
    // Source-observed contrasts, not newly measured hardware results.
    const auto underflow = ee::vu_observed_fp::add_word(0x00800001u,0x80800000u);
    if (!underflow.underflow || underflow.overflow ||
        ee::vu_observed_fp::exponent(underflow.bits) != 0)
    {
        return 8;
    }
    const auto ordinary = ee::evaluate_vu_observed_mac_lane(
        {0x7fffffffu,false},0x7fffffffu,0xbf800000u,false);
    const auto latched = ee::evaluate_vu_observed_mac_lane(
        {0x7fffffffu,true},0x7fffffffu,0xbf800000u,false);
    if (ordinary.final.overflow || !latched.final.overflow ||
        ordinary.final.bits == latched.final.bits || latched.final.bits != 0x7fffffffu)
    {
        return 9;
    }
    const auto product_overflow = ee::evaluate_vu_observed_mac_lane(
        {0x7fffffffu,true},0x7fffffffu,0x40000000u,true);
    if (!product_overflow.final.overflow || product_overflow.final.bits != 0xffffffffu)
    {
        return 10;
    }
    const auto zero_root = ee::evaluate_vu_observed_fdiv(op::sqrt,0,0x80000000u);
    const auto zero_reciprocal = ee::evaluate_vu_observed_fdiv(op::rsqrt,0x3f800000u,0x80000000u);
    const auto mathematical = ee::evaluate_vu_fdiv_candidate(op::rsqrt,0x3f800000u,0x80000000u);
    if (!zero_root || zero_root->bits != 0 || !zero_root->invalid || zero_root->zero_division ||
        !zero_reciprocal || zero_reciprocal->bits != 0x7fffffffu ||
        !zero_reciprocal->invalid || !zero_reciprocal->zero_division ||
        !mathematical || mathematical->invalid || !mathematical->zero_division)
    {
        return 11;
    }
    return 0;
}
