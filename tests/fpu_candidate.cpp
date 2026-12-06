#include <ee_reference/cop1_execution.hpp>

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
    using local_status = ee::e_cop1_local_status;
    // Every arithmetic/comparison selector, using explicit independent
    // expected words and the actual encoded register positions.
    struct s_case
    {
        std::uint32_t word, expected;
        unsigned destination; // 0 FPR, 1 ACC, 2 condition
    };
    constexpr std::array cases{
        s_case{0x460208c0u,0x40c00000u,0u}, // ADD 4+2
        s_case{0x460208c1u,0x40000000u,0u},
        s_case{0x460208c2u,0x41000000u,0u},
        s_case{0x460208c3u,0x40000000u,0u},
        s_case{0x460100c4u,0x40000000u,0u}, // SQRT uses FT
        s_case{0x460020c5u,0x40800000u,0u},
        s_case{0x460020c6u,0xc0800000u,0u},
        s_case{0x460020c7u,0x40800000u,0u},
        s_case{0x460108d6u,0x40000000u,0u},
        s_case{0x46020818u,0x40c00000u,1u},
        s_case{0x46020819u,0x40000000u,1u},
        s_case{0x4602081au,0x41000000u,1u},
        s_case{0x460208dcu,0x41800000u,0u},
        s_case{0x460208ddu,0u,0u},
        s_case{0x4602081eu,0x41800000u,1u},
        s_case{0x4602081fu,0u,1u},
        s_case{0x460008e4u,4u,0u},
        s_case{0x460208e8u,0x40800000u,0u},
        s_case{0x460208e9u,0x40000000u,0u},
        s_case{0x46020830u,0u,2u},
        s_case{0x46010832u,0x00800000u,2u},
        s_case{0x46011034u,0x00800000u,2u},
        s_case{0x46020836u,0u,2u},
        s_case{0x468028e0u,0x40800000u,0u}};
    for (const auto& item : cases)
    {
        ee::s_cop1_local_state state{};
        state.fpr[0] = 0xdeadbeefu;
        state.fpr[1] = 0x40800000u;
        state.fpr[2] = 0x40000000u;
        state.fpr[3] = 0x12345678u;
        state.fpr[4] = 0xc0800000u;
        state.fpr[5] = 4u;
        state.acc = 0x41000000u;
        auto expected = state;
        if (item.destination == 0u)
        {
            expected.fpr[3] = item.expected;
        }
        else if (item.destination == 1u)
        {
            expected.acc = item.expected;
        }
        else
        {
            expected.fcr31 |= item.expected;
        }
        if (ee::retire_cop1_candidate(state,item.word,true).status != local_status::completed ||
            state != expected)
        {
            return 8;
        }
        const auto before = state;
        if (ee::retire_cop1_candidate(state,item.word,false).status != local_status::unusable ||
            state != before)
        {
            return 9;
        }
    }
    // All nine architecturally meaningful FCR31 flags, independent
    // masks for direct arithmetic, division, comparisons and MOV.
    for (unsigned raw = 0u; raw < 512u; ++raw)
    {
        ee::s_cop1_local_state state{};
        const auto prior = 0x01000001u | ((raw & 15u) << 3u) |
            ((raw & 0xf0u) << 10u) | ((raw & 0x100u) << 15u);
        state.fcr31 = prior;
        state.fpr[1] = 0x7fffffffu;
        state.fpr[2] = 0x40000000u;
        if (ee::retire_cop1_candidate(state,0x460208c2u,true).status != local_status::completed ||
            state.fcr31 != ((prior & ~0xc000u) | 0x8010u))
        {
            return 10;
        }
        state.fpr[2] = 0u;
        const auto overflow_flags = state.fcr31;
        if (ee::retire_cop1_candidate(state,0x460208c3u,true).status != local_status::completed ||
            state.fcr31 != ((overflow_flags & ~0x30000u) | 0x10020u))
        {
            return 11;
        }
        const auto div_flags = state.fcr31;
        if (ee::retire_cop1_candidate(state,0x46020830u,true).status != local_status::completed ||
            state.fcr31 != (div_flags & ~0x800000u) ||
            ee::retire_cop1_candidate(state,0x460008c6u,true).status != local_status::completed ||
            state.fcr31 != (div_flags & ~0x800000u))
        {
            return 12;
        }
    }
    ee::s_cop1_local_state state{};
    state.revision = 0x34u;
    state.fpr[1] = 0x87654321u;
    const auto read = ee::retire_cop1_candidate(state,0x44020800u,true);
    const auto control = ee::retire_cop1_candidate(state,0x44420000u,true);
    const auto suppressed = ee::retire_cop1_candidate(state,0x44000800u,true);
    if (!read.gpr || read.gpr->index != 2u || read.gpr->low64 != 0xffffffff87654321ull ||
        !control.gpr || control.gpr->low64 != 0x2e34u || suppressed.gpr ||
        ee::retire_cop1_candidate(state,0x44820800u,true).status != local_status::need_gpr ||
        ee::retire_cop1_candidate(state,0x44820800u,true,0x1234567801020304ull).status != local_status::completed ||
        state.fpr[1] != 0x01020304u ||
        ee::retire_cop1_candidate(state,0x44800000u,true).status != local_status::completed ||
        ee::retire_cop1_candidate(state,0x44c2f800u,true,0xffffffffull).status != local_status::completed ||
        state.fcr31 != 0x0183c079u)
    {
        return 13;
    }
    const auto before = state;
    for (const auto word : {0x460208c4u,0x460208c5u,0x460208d8u,0x46020870u,
        0x468128e0u,0x44420800u,0x44c20000u,0x44020801u})
    {
        if (ee::retire_cop1_candidate(state,word,true).status != local_status::invalid_fields ||
            state != before)
        {
            return 14;
        }
    }
    for (unsigned selector = 0u; selector < 4u; ++selector)
    {
        for (unsigned condition = 0u; condition < 2u; ++condition)
        {
            state.fcr31 = 0x01000001u | (condition << 23u);
            for (unsigned immediate = 0u; immediate < 65536u; ++immediate)
            {
                const auto word = 0x45000000u | (selector << 16u) | immediate;
                const auto branch = ee::retire_cop1_candidate(state,word,true,{},0xfffffffcu);
                const bool taken = condition == (selector % 2u);
                const auto signed_offset = static_cast<int>(immediate) -
                    (immediate >= 32768u ? 65536 : 0);
                if (branch.status != local_status::branch_boundary || !branch.branch ||
                    branch.branch->taken != taken ||
                    branch.branch->execute_delay != (taken || selector < 2u) ||
                    branch.branch->successor != (taken ? static_cast<std::uint32_t>(signed_offset * 4) : 4u))
                {
                    return 15;
                }
            }
        }
    }
    if (ee::retire_cop1_candidate(state,0x45040000u,true).status != local_status::invalid_fields ||
        ee::retire_cop1_candidate(state,0x45000000u,true,{},0u,true).status != local_status::invalid_fields ||
        ee::retire_cop1_candidate(state,0xc4000000u,true).status != local_status::external_memory ||
        ee::retire_cop1_candidate(state,0xe4000000u,true).status != local_status::external_memory)
    {
        return 16;
    }
    // Two sequences described by the pinned PCSX2 recompiler
    // differ only in whether the ACC-producing operation overflowed.
    ee::s_cop1_local_state latched{};
    latched.acc_overflow = false;
    latched.fpr[1] = 0xffffffffu;
    latched.fpr[2] = 0u;
    latched.fpr[3] = 0x7fffffffu;
    latched.fpr[4] = 0x3f800000u;
    constexpr auto adda = 0x46020818u; // fs1,ft2
    constexpr auto madd = 0x4604195cu; // fd5,fs3,ft4
    if (ee::retire_cop1_candidate(latched,adda,true).status != local_status::completed ||
        latched.acc != 0xffffffffu || latched.acc_overflow != false ||
        ee::retire_cop1_candidate(latched,madd,true).status != local_status::completed ||
        latched.fpr[5] != 0u || (latched.fcr31 & 0x8000u) != 0u ||
        latched.acc != 0xffffffffu || latched.acc_overflow != false)
    {
        return 17;
    }
    latched.fpr[2] = 0xffffffffu;
    if (ee::retire_cop1_candidate(latched,adda,true).status != local_status::completed ||
        latched.acc != 0xffffffffu || latched.acc_overflow != true ||
        ee::retire_cop1_candidate(latched,0x44c0f800u,true).status != local_status::completed ||
        latched.acc_overflow != true || latched.fcr31 != 0x01000001u ||
        ee::retire_cop1_candidate(latched,madd,true).status != local_status::completed ||
        latched.fpr[5] != 0xffffffffu || latched.acc_overflow != true ||
        (latched.fcr31 & 0x8010u) != 0x8010u)
    {
        return 18;
    }
    // Product overflow wins over the prior saturated ACC. For MSUB,
    // the product sign is inverted in this model, as in the peer.
    for (unsigned i = 0u; i < 4u; ++i)
    {
        const auto product = ee::evaluate_fpu_acc_latched_candidate(acc_ops[i],
            0xffffffffu,true,0x7fffffffu,0x40000000u,0u);
        const auto finite = ee::evaluate_fpu_acc_latched_candidate(acc_ops[i],
            i % 2u == 0u ? 0xffffffffu : 0x7fffffffu,false,
            0x7fffffffu,0x3f800000u,0u);
        if (!product || product->bits != (i % 2u == 0u ? 0x7fffffffu : 0xffffffffu) ||
            (product->fcr31 & 0x8010u) != 0x8010u ||
            !finite || finite->bits != 0u || (finite->fcr31 & 0xc000u) != 0u)
        {
            return 19;
        }
    }
    latched.fpr[1] = 0x3f800000u;
    latched.fpr[2] = 0x3f800000u;
    if (ee::retire_cop1_candidate(latched,adda,true).status != local_status::completed ||
        latched.acc != 0x40000000u || latched.acc_overflow != false ||
        (latched.fcr31 & 0x8000u) != 0u || (latched.fcr31 & 0x10u) == 0u)
    {
        return 20;
    }
    // A malformed supplied latch/word combination refuses the
    // accumulation without mutating any destination or flag.
    latched.acc_overflow = true;
    const auto malformed = latched;
    if (ee::retire_cop1_candidate(latched,madd,true).status != local_status::unsupported ||
        latched != malformed)
    {
        return 21;
    }
    return 0;
}
