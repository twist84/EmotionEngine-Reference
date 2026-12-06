#include <ee_reference/fpu_candidate.hpp>

#include <array>

namespace ee = ee_reference;
using op = ee::e_fpu_candidate_op;

constexpr std::uint32_t bits(op operation, std::uint32_t a, std::uint32_t b = 0)
{
    return ee::evaluate_fpu_candidate(operation, a, b, 0)->bits;
}

static_assert(bits(op::cvt_s_w, 0x7fffffffu) == 0x4effffffu);
static_assert(bits(op::cvt_s_w, 0x80000000u) == 0xcf000000u);
static_assert(bits(op::add, 0x3f800000u, 0x40000000u) == 0x40400000u);
static_assert(bits(op::sub, 0x3f800000u, 0x00800000u) == 0x3f7fffffu);
static_assert(bits(op::sqrt, 0x40000000u) == 0x3fb504f3u);
static_assert(bits(op::sqrt, 0x7fffffffu) == 0x5fb504f3u);
static_assert(bits(op::sqrt, 0x80000000u) == 0u);

int main()
{
    constexpr auto flags = 0x0183c079u;
    for (unsigned sign_a = 0; sign_a < 2; ++sign_a)
    {
        for (unsigned sign_b = 0; sign_b < 2; ++sign_b)
        {
            const auto a = sign_a << 31u;
            const auto b = sign_b << 31u;
            if (bits(op::add, a, b) != (a & b) ||
                bits(op::sub, a, b) != (a & (b ^ 0x80000000u)) ||
                bits(op::mul, a, b) != (a ^ b) ||
                bits(op::div, a, b) != ((a ^ b) | 0x7fffffffu) ||
                bits(op::min, a, b) != (a | b) || bits(op::max, a, b) != (a & b))
            {
                return 1;
            }
        }
    }
    for (unsigned exp = 1; exp <= 255; ++exp)
    {
        for (unsigned sign = 0; sign < 2; ++sign)
        {
            for (const auto fraction : std::array{0u, 1u, 0x3fffffu, 0x7fffffu})
            {
                const auto a = (sign << 31u) | (exp << 23u) | fraction;
                if (bits(op::add, a, 0) != a || bits(op::sub, a, a) != 0 ||
                    bits(op::mul, a, 0x3f800000u) != a ||
                    bits(op::div, a, 0x3f800000u) != a ||
                    bits(op::div, a, a) != 0x3f800000u)
                {
                    return 2;
                }
                const auto doubled = exp == 255 ? (sign << 31u) | 0x7fffffffu : a + 0x800000u;
                const auto halved = exp == 1 ? sign << 31u : a - 0x800000u;
                const auto m = ee::evaluate_fpu_candidate(op::mula, a, 0x40000000u, flags);
                const auto d = ee::evaluate_fpu_candidate(op::div, a, 0x40000000u, flags);
                if (!m || m->bits != doubled || m->destination != ee::e_fpu_candidate_destination::acc ||
                    m->fcr31 != ee::specified_fpu_flags(flags, 0xc000u, exp == 255 ? 0x8000u : 0u) ||
                    !d || d->bits != halved || d->fcr31 != ee::specified_fpu_flags(flags, 0x30000u, 0))
                {
                    return 3;
                }
            }
        }
    }
    for (unsigned exp = 1; exp <= 255; exp += 2)
    {
        const auto a = exp << 23u;
        const auto expected = ((exp - 1u) / 2u + 64u) << 23u;
        if (bits(op::sqrt, a) != expected)
        {
            return 4;
        }
    }
    const auto negative_sqrt = ee::evaluate_fpu_candidate(op::sqrt, 0xbf800000u, 0, 0);
    if (!negative_sqrt || negative_sqrt->bits != 0x3f800000u ||
        negative_sqrt->fcr31 != 0x01020041u ||
        ee::evaluate_fpu_candidate(static_cast<op>(255), 0, 0, 0))
    {
        return 5;
    }
    using acc_op = ee::e_fpu_acc_candidate_op;
    constexpr acc_op acc_ops[]{acc_op::madd, acc_op::msub, acc_op::madda, acc_op::msuba};
    for (unsigned i = 0; i < 4; ++i)
    {
        const auto regular = ee::evaluate_fpu_acc_candidate(acc_ops[i], 0x40000000u,
            0x40000000u, 0x40000000u, 0);
        const auto saturated = ee::evaluate_fpu_acc_candidate(acc_ops[i], 0xffffffffu,
            0x7fffffffu, 0x7fffffffu, 0);
        const auto retained = ee::evaluate_fpu_acc_candidate(acc_ops[i], 0xffffffffu,
            0x3f800000u, 0x3f800000u, 0);
        if (!regular || regular->bits != (i % 2u == 0 ? 0x40c00000u : 0xc0000000u) ||
            regular->destination != (i >= 2 ? ee::e_fpu_candidate_destination::acc :
                ee::e_fpu_candidate_destination::fpr) ||
            !saturated || saturated->bits != (i % 2u == 0 ? 0x7fffffffu : 0xffffffffu) ||
            !retained || retained->bits != 0xffffffffu)
        {
            return 6;
        }
    }
    if (bits(op::rsqrt, 0x40400000u, 0x40400000u) != 0x3fddb3d7u ||
        bits(op::rsqrt, 0x7fffffffu, 0x7fffffffu) != 0x5fb504f2u ||
        bits(op::rsqrt, 0x3f800000u, 0x41c80000u) != 0x3e4cccccu ||
        bits(op::rsqrt, 0x80000000u, 0x80000000u) != 0xffffffffu ||
        ee::evaluate_fpu_acc_candidate(static_cast<acc_op>(255), 0, 0, 0, 0))
    {
        return 7;
    }
    return 0;
}
