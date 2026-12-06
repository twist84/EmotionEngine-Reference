#include <ee_reference/vu_state.hpp>

namespace ee = ee_reference;

int main()
{
    using op = ee::e_vu_integer_op;
    for (unsigned a = 0; a <= 65535u; ++a)
    {
        const auto v = static_cast<std::uint16_t>(a);
        if (ee::specified_vu_integer(op::add, v, 1, 1) != static_cast<std::uint16_t>(a + 1u) ||
            ee::specified_vu_integer(op::sub, v, 1, 1) != static_cast<std::uint16_t>(a - 1u) ||
            ee::specified_vu_integer(op::bit_and, v, 0xaaaa, 1) != (a & 0xaaaau) ||
            ee::specified_vu_integer(op::bit_or, v, 0x5555, 1) != (a | 0x5555u))
        {
            return 1;
        }
        for (int imm = -16; imm <= 15; ++imm)
        {
            if (ee::specified_vu_integer(op::addi, v, imm, 1) !=
                static_cast<std::uint16_t>(a + static_cast<unsigned>(imm)))
            {
                return 2;
            }
        }
    }
    if (ee::specified_vu_integer(op::addi, 0, -17, 1) ||
        ee::specified_vu_integer(op::addiu, 0, 32768, 1) ||
        ee::specified_vu_integer(op::add, 1, 2, 16) ||
        ee::specified_vu_integer(op::add, 1, 2, 0) != 0u)
    {
        return 3;
    }
    for (unsigned mask = 0; mask < 16; ++mask)
    {
        for (unsigned raw = 0; raw < 65536u; ++raw)
        {
            std::array<ee::s_vu_lane_flags, 4> lanes{};
            unsigned expected = 0;
            for (unsigned i = 0; i < 4; ++i)
            {
                const unsigned v = (raw >> (i * 4u)) & 15u;
                lanes[i] = {(v & 1u) != 0, (v & 2u) != 0, (v & 4u) != 0, (v & 8u) != 0};
                if ((mask & (8u >> i)) != 0)
                {
                    expected |= v;
                }
            }
            const auto actual = ee::specified_vu_fmac_flags(mask, lanes, 0x30u, lanes);
            if (actual.status != (0x30u | expected | (expected << 6u)))
            {
                return 4;
            }
            for (unsigned flag = 0; flag < 4; ++flag)
            {
                for (unsigned i = 0; i < 4; ++i)
                {
                    const auto bit = 8u >> i;
                    const auto actual_bit = (actual.mac >> (flag * 4u)) & bit;
                    const auto expected_bit = (raw & (1u << (i * 4u + flag))) != 0 ? (mask & bit) : 0u;
                    if (actual_bit != expected_bit)
                    {
                        return 5;
                    }
                }
            }
        }
        const ee::s_vu_vector a{1, 2, 3, 4}, b{5, 6, 7, 8};
        const auto result = ee::specified_vu_vector_write(a, b, mask, 1);
        for (unsigned i = 0; i < 4; ++i)
        {
            if (result[i] != ((mask & (8u >> i)) != 0 ? b[i] : a[i]) ||
                ee::specified_vu_vector_write(a, b, mask, 0) != ee::specified_vf0)
            {
                return 6;
            }
        }
    }
    for (unsigned prior = 0; prior < 4096; ++prior)
    {
        for (unsigned bits = 0; bits < 4; ++bits)
        {
            if (ee::specified_vu_fdiv_flags(prior, (bits & 1u) != 0, (bits & 2u) != 0) !=
                ((prior & ~0x30u) | (bits << 4u) | (bits << 10u)))
            {
                return 7;
            }
        }
        if (ee::specified_vu_fsset(prior, 0xaaa) != ((prior & 63u) | 0xa80u))
        {
            return 8;
        }
    }
    for (unsigned outcome = 0; outcome < 27; ++outcome)
    {
        auto v = outcome;
        unsigned expected = 0;
        ee::s_vu_vector xyz{};
        for (unsigned i = 0; i < 3; ++i)
        {
            const auto sign = v % 3u;
            xyz[i] = sign == 0 ? 0x3f800000u : sign == 1 ? 0x40000000u : 0xc0000000u;
            expected |= sign << (i * 2u);
            v /= 3;
        }
        if (ee::specified_vu_clip(0xffffffu, xyz, 0xbf800000u) != (0xffffc0u | expected))
        {
            return 9;
        }
    }
    // Verify the entire nonzero LFSR period, not just four sample steps.
    std::uint32_t r = 1;
    for (unsigned i = 1; i <= 0x7fffffu; ++i)
    {
        r = ee::specified_vu_rnext(r);
        if (r == 0 || ((r == 1) != (i == 0x7fffffu)))
        {
            return 10;
        }
    }
    if (ee::specified_vu_rnext(0) != 0 || ee::specified_vu_rget(0) != 0x3f800000u ||
        ee::specified_vu_rinit(0xffffffffu) != 0x7fffffu ||
        ee::specified_vu_rxor(0x7fffffu, 0xffffffffu) != 0)
    {
        return 11;
    }
    for (const unsigned fractional : {0u, 4u, 12u, 15u})
    {
        for (unsigned i = 0; i < 65536u; ++i)
        {
            const auto positive = ee::evaluate_vu_fixed_candidate(true, i, fractional);
            const auto negative = ee::evaluate_vu_fixed_candidate(true, 0u - i, fractional);
            if (!positive || !negative ||
                ee::evaluate_vu_fixed_candidate(false, *positive, fractional) != i ||
                ee::evaluate_vu_fixed_candidate(false, *negative, fractional) != 0u - i)
            {
                return 12;
            }
        }
    }
    if (ee::evaluate_vu_fixed_candidate(false, 0x7fffffffu, 15) != 0x7fffffffu ||
        ee::evaluate_vu_fixed_candidate(false, 0xffffffffu, 15) != 0x80000000u ||
        ee::evaluate_vu_fixed_candidate(true, 0, 1))
    {
        return 13;
    }
    using vop = ee::e_vu_vector_op;
    using operand = ee::e_vu_operand;
    constexpr ee::s_vu_vector x{0x3f800000u, 0x40000000u, 0x40400000u, 0x40800000u};
    constexpr ee::s_vu_vector y{0x3f800000u, 0x3f800000u, 0x40000000u, 0x40000000u};
    constexpr ee::s_vu_vector expected_add{0x40000000u, 0x40400000u, 0x40a00000u, 0x40c00000u};
    constexpr ee::s_vu_vector expected_mul{0x3f800000u, 0x40000000u, 0x40c00000u, 0x41000000u};
    for (unsigned mask = 0; mask < 16; ++mask)
    {
        const auto a = ee::evaluate_vu_vector_candidate(vop::add, operand::vector,
            x, y, 0, x, y, mask, 1, 0xffffu, 0xfffu);
        const auto m = ee::evaluate_vu_vector_candidate(vop::mul, operand::vector,
            x, y, 0, x, y, mask, 0, 0xffffu, 0xfffu, true);
        const auto z = ee::evaluate_vu_vector_candidate(vop::sub, operand::vector,
            x, x, 0, x, y, mask, 0, 0xffffu, 0);
        const auto b = ee::evaluate_vu_vector_candidate(vop::add, operand::x,
            x, y, 0, x, y, mask, 1, 0, 0);
        const auto s = ee::evaluate_vu_vector_candidate(vop::add, operand::scalar,
            x, y, y[0], x, y, mask, 1, 0, 0);
        if (!a || a->value != ee::specified_vu_vector_write(y, expected_add, mask, 1) ||
            a->mac != 0 || a->status != 0xff0u ||
            !m || m->value != ee::specified_vu_vector_write(x, expected_mul, mask, 1) ||
            !z || z->value != ee::specified_vf0 || z->mac != mask ||
            z->status != (mask != 0 ? 65u : 0u) ||
            !b || !s || b->value != s->value)
        {
            return 14;
        }
    }
    const auto nonflag = ee::evaluate_vu_vector_candidate(vop::max, operand::vector,
        x, y, 0, x, y, 15, 1, 0xabcd, 0x123);
    const auto product = ee::evaluate_vu_vector_candidate(vop::madd, operand::vector,
        x, y, 0, x, y, 15, 1, 0, 0);
    if (!nonflag || nonflag->mac != 0xabcdu || nonflag->status != 0x123u ||
        !product || product->value != ee::s_vu_vector{0x40000000u, 0x40800000u, 0x41100000u, 0x41400000u} ||
        ee::evaluate_vu_vector_candidate(vop::add, operand::vector, x, y, 0, x, y, 16, 1, 0, 0))
    {
        return 15;
    }

    // Cross product of (1,2,3) and (1,1,2) is (1,1,-1).
    const auto outer = ee::evaluate_vu_outer_candidate(false, x, y, x, y, 14, 0, 0, 0);
    if (!outer || outer->value != ee::s_vu_vector{0x40800000u, 0x40400000u, 0x3f800000u, x[3]})
    {
        return 16;
    }
    const auto cross = ee::evaluate_vu_outer_candidate(true, y, x, outer->value, y, 14, 1, 0, 0);
    const auto discarded = ee::evaluate_vu_outer_candidate(true, y, x, outer->value, y, 14, 0, 0, 0);
    if (!cross || cross->value != ee::s_vu_vector{0x3f800000u, 0x3f800000u, 0xbf800000u, y[3]} ||
        cross->mac != 0x20u || cross->status != 0x82u || !discarded ||
        discarded->value != ee::specified_vf0 || discarded->mac != cross->mac)
    {
        return 17;
    }
    for (unsigned mask = 0; mask < 16; ++mask)
    {
        if (ee::evaluate_vu_outer_candidate(false, x, y, x, y, mask, 0, 0, 0).has_value() != (mask == 14))
        {
            return 18;
        }
    }
    using fd = ee::e_vu_fdiv_op;
    const auto div = ee::evaluate_vu_fdiv_candidate(fd::div, 0x40800000u, 0x40000000u);
    const auto sqrt = ee::evaluate_vu_fdiv_candidate(fd::sqrt, 0, 0xc0800000u);
    const auto rsqrt = ee::evaluate_vu_fdiv_candidate(fd::rsqrt, 0x3f800000u, 0x40800000u);
    if (!div || div->bits != 0x40000000u || div->latency != 7 || div->invalid || div->zero_division ||
        !sqrt || sqrt->bits != 0x40000000u || !sqrt->invalid || sqrt->zero_division ||
        !rsqrt || rsqrt->bits != 0x3f000000u || rsqrt->latency != 13)
    {
        return 19;
    }
    for (const auto a : {0u, 0x80000000u, 0x3f800000u, 0xbf800000u})
    {
        for (const auto b : {0u, 0x80000000u})
        {
            const auto d = ee::evaluate_vu_fdiv_candidate(fd::div, a, b);
            const bool zero = ee::specified_fpu_zero(a);
            if (!d || d->bits != (0x7fffffffu | ((a ^ b) & 0x80000000u)) ||
                d->invalid != zero || d->zero_division == zero)
            {
                return 20;
            }
        }
    }
    using qop = ee::e_vu_q_lower;
    for (unsigned elapsed = 0; elapsed <= 13; ++elapsed)
    {
        ee::s_vu_q_pipeline q{0x3f800000u, 0, {}, 0};
        const auto first = ee::issue_vu_q_pair(q, qop::div, 0x40800000u, 0x40000000u);
        ee::advance_vu_q(q, elapsed);
        const auto read = ee::issue_vu_q_pair(q, qop::other, 0, 0);
        const auto wait = ee::issue_vu_q_pair(q, qop::waitq, 0, 0);
        if (!first || first->upper_q != 0x3f800000u || first->stall != 0 ||
            !read || read->stall != 0 || read->upper_q != (elapsed < 7 ? 0x3f800000u : 0x40000000u) ||
            !wait || wait->stall != (elapsed < 7 ? 7u - elapsed : 0u) ||
            wait->upper_q != 0x40000000u || q.pending || q.remaining != 0)
        {
            return 21;
        }
    }
    ee::s_vu_q_pipeline q{};
    const auto issue = ee::issue_vu_q_pair(q, qop::rsqrt, 0x3f800000u, 0);
    q.status = 0x82u; // intervening FMAC flags must survive FDIV publication
    ee::advance_vu_q(q, 4);
    const auto next = ee::issue_vu_q_pair(q, qop::sqrt, 0, 0x40800000u, 3);
    if (!issue || !next || next->stall != 9 || next->upper_q != 0x7fffffffu ||
        q.status != 0x8a2u || !q.pending || q.remaining != 7)
    {
        return 22;
    }
    ee::advance_vu_q(q, 7);
    if (q.q != 0x40000000u || q.status != 0x882u || q.pending)
    {
        return 23;
    }

    using ef = ee::e_vu_efu_op;
    constexpr ee::s_vu_vector simple{0x40400000u, 0x40800000u, 0, 0x3f800000u};
    constexpr std::array<ef, 13> ops{ef::eatan, ef::eatanxy, ef::eatanxz, ef::eexp,
        ef::eleng, ef::ercpr, ef::erleng, ef::ersadd, ef::ersqrt, ef::esadd,
        ef::esin, ef::esqrt, ef::esum};
    constexpr std::array<unsigned, 13> latencies{54,54,54,44,18,12,24,18,18,11,29,12,12};
    for (unsigned i = 0; i < ops.size(); ++i)
    {
        const auto v = ee::evaluate_vu_efu_candidate(ops[i], simple, 2, true);
        if (!v || v->latency != latencies[i] ||
            ee::evaluate_vu_efu_candidate(ops[i], simple, 2, false) ||
            ee::evaluate_vu_efu_candidate(ops[i], simple, 4, true))
        {
            return 24;
        }
    }
    const auto length = ee::evaluate_vu_efu_candidate(ef::eleng, simple, 0, true);
    const auto sum = ee::evaluate_vu_efu_candidate(ef::esadd, simple, 0, true);
    const auto all = ee::evaluate_vu_efu_candidate(ef::esum, simple, 0, true);
    const auto exponential = ee::evaluate_vu_efu_candidate(ef::eexp, simple, 2, true);
    const auto sine = ee::evaluate_vu_efu_candidate(ef::esin, simple, 2, true);
    const auto arctangent = ee::evaluate_vu_efu_candidate(ef::eatan, simple, 3, true);
    if (!length || length->bits != 0x40a00000u || !sum || sum->bits != 0x41c80000u ||
        !all || all->bits != 0x41000000u || !exponential || exponential->bits != 0x3f800000u ||
        !sine || sine->bits != 0 || !arctangent || arctangent->bits != 0x3f490fdbu)
    {
        return 25;
    }
    ee::s_vu_external_pipeline external{};
    const auto issue_p = ee::issue_vu_external_pair(external, qop::other, 0, 0, sum, false, true);
    const auto issue_q = ee::issue_vu_external_pair(external, qop::div, 0x40800000u, 0x40000000u,
        {}, false, true, 1);
    const auto early_p = ee::issue_vu_external_pair(external, qop::other, 0, 0, {}, false, true);
    const auto next_p = ee::issue_vu_external_pair(external, qop::other, 0, 0, length, false, true);
    if (!issue_p || !issue_q || !early_p || early_p->p != 0 ||
        !next_p || next_p->stall != 9 || next_p->p != 0 ||
        next_p->q != 0x40000000u || !external.p.retiring || external.p.remaining != 18)
    {
        return 26;
    }
    ee::advance_vu_external(external, 1);
    const auto wait_p = ee::issue_vu_external_pair(external, qop::other, 0, 0, {}, true, true);
    if (!wait_p || wait_p->stall != 16 || wait_p->p != sum->bits || external.p.remaining != 1)
    {
        return 27;
    }
    ee::advance_vu_external(external, 1);
    if (external.p.p != length->bits || external.p.pending || external.p.retiring ||
        ee::issue_vu_external_pair(external, qop::waitq, 0, 0, {}, true, true) ||
        ee::issue_vu_external_pair(external, qop::other, 0, 0, sum, false, false))
    {
        return 28;
    }
    constexpr auto forward = ee::vu_observed_fp::multiply(0x3f800000u, 0x3f490fdbu);
    constexpr auto reverse = ee::vu_observed_fp::multiply(0x3f490fdbu, 0x3f800000u);
    const auto observed_atan = ee::evaluate_vu_efu_observed_candidate(ef::eatan, simple, 3, true);
    const auto observed_zero = ee::evaluate_vu_efu_observed_candidate(ef::eatan, simple, 2, true);
    if (forward != 0x3f490fdau || reverse != 0x3f490fdbu ||
        !observed_atan || observed_atan->bits != forward ||
        !observed_zero || observed_zero->bits != 0x33e60000u ||
        ee::vu_observed_fp::root(0x40800000u) != 0x40000000u ||
        ee::vu_observed_fp::quotient(0x40800000u, 0x40000000u) != 0x40000000u ||
        ee::vu_observed_fp::add(0x80000000u, 0x80000000u) != 0x80000000u ||
        ee::evaluate_vu_efu_observed_candidate(ef::eatan, simple, 3, false))
    {
        return 29;
    }
    return 0;
}
