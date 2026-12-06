#include <ee_reference/vu_observed_arithmetic.hpp>

#include <iomanip>
#include <iostream>

namespace ee = ee_reference;

namespace
{
struct s_comparison
{
    unsigned total{}, unequal_words{}, unequal_flags{};
    bool first{};
    std::array<std::uint32_t,5> example{};

    void record(std::uint32_t a,std::uint32_t b,std::uint32_t acc,
        std::uint32_t mathematical,std::uint32_t observed,bool flags_differ = false)
    {
        ++total;
        unequal_words += static_cast<unsigned>(mathematical != observed);
        unequal_flags += static_cast<unsigned>(flags_differ);
        if (!first && mathematical != observed)
        {
            first = true;
            example = {a,b,acc,mathematical,observed};
        }
    }
};

constexpr std::uint32_t next_word(std::uint32_t& seed)
{
    seed ^= seed << 13u;
    seed ^= seed >> 17u;
    seed ^= seed << 5u;
    return seed;
}
}

int main()
{
    using op = ee::e_vu_vector_op;
    using fd = ee::e_vu_fdiv_op;
    using ee::vu_observed_fp::add_word;
    using ee::vu_observed_fp::multiply_word;
    constexpr std::array<std::string_view,10> names{
        "ADD","SUB","MUL","MADD","MSUB","DIV","SQRT","RSQRT","OPMULA","OPMSUB"};
    constexpr std::array<op,5> vector_ops{op::add,op::sub,op::mul,op::madd,op::msub};
    constexpr std::array<fd,3> div_ops{fd::div,fd::sqrt,fd::rsqrt};
    constexpr std::array<std::uint32_t,16> edges{
        0u,0x80000000u,1u,0x807fffffu,0x00800000u,0x00800001u,
        0x3f7fffffu,0x3f800000u,0x3f800001u,0xbf800000u,
        0x40000000u,0xc0000000u,0x7f000001u,0xff000001u,0x7fffffffu,0xffffffffu};
    std::array<s_comparison,10> reports{};
    std::uint32_t seed = 0x6e2d94a1u;
    constexpr unsigned samples = 4096u + 256u;
    for (unsigned index = 0; index < samples; ++index)
    {
        const auto a = index < 256u ? edges[index/16u] : next_word(seed);
        const auto b = index < 256u ? edges[index%16u] : next_word(seed);
        const auto acc = index < 256u ? edges[(index/16u+index%16u)%16u] : next_word(seed);
        const ee::s_vu_vector source{a,b,acc,0};
        const ee::s_vu_vector other{b,acc,a,0};
        const ee::s_vu_vector accumulator{acc,a,b,0};
        for (unsigned kind = 0; kind < vector_ops.size(); ++kind)
        {
            const auto mathematical = ee::evaluate_vu_vector_candidate(vector_ops[kind],
                ee::e_vu_operand::vector,source,other,0,accumulator,{},8,1,0,0);
            if (!mathematical)
            {
                return 1;
            }
            const auto observed = kind == 0 ? add_word(a,b) :
                kind == 1 ? add_word(a,b^0x80000000u) :
                kind == 2 ? multiply_word(a,b) :
                ee::evaluate_vu_observed_mac_lane({acc,false},a,b,kind == 4).final;
            // Compare the x lane MAC overflow/underflow bits only.
            // Product sticky and STATUS ordering are a separate audit.
            const bool mathematical_u = (mathematical->mac & 0x0800u) != 0;
            const bool mathematical_o = (mathematical->mac & 0x8000u) != 0;
            reports[kind].record(a,b,acc,mathematical->value[0],observed.bits,
                mathematical_u != observed.underflow || mathematical_o != observed.overflow);
        }
        for (unsigned kind = 0; kind < div_ops.size(); ++kind)
        {
            const auto mathematical = ee::evaluate_vu_fdiv_candidate(div_ops[kind],a,b);
            const auto observed = ee::evaluate_vu_observed_fdiv(div_ops[kind],a,b);
            if (!mathematical || !observed || mathematical->latency != observed->latency)
            {
                return 2;
            }
            reports[kind+5u].record(a,b,0,mathematical->bits,observed->bits,
                mathematical->invalid != observed->invalid ||
                mathematical->zero_division != observed->zero_division);
        }
        const auto outer = ee::evaluate_vu_outer_candidate(false,source,other,
            accumulator,{},14,0,0,0);
        const auto subtract = outer ? ee::evaluate_vu_outer_candidate(true,other,source,
            outer->value,{},14,1,0,0) : std::nullopt;
        if (!outer || !subtract)
        {
            return 3;
        }
        for (unsigned lane = 0; lane < 3; ++lane)
        {
            const auto s = (lane+1u)%3u;
            const auto t = (lane+2u)%3u;
            const auto product = multiply_word(source[s],other[t]);
            const auto difference = ee::evaluate_vu_observed_mac_lane(
                {product.bits,product.overflow},other[s],source[t],true).final;
            reports[8].record(source[s],other[t],accumulator[lane],
                outer->value[lane],product.bits);
            reports[9].record(other[s],source[t],product.bits,
                subtract->value[lane],difference.bits);
        }
    }

    // Exact algebraic discriminator:
    // (1 + 2^-23) * (1 - 2^-23) - 1 = -2^-46.
    // The mathematical candidate stages the product at 24 bits, so
    // the residual is instead -2^-24. Neither is a silicon claim.
    constexpr std::uint32_t lhs = 0x3f800001u, rhs = 0x3f7ffffeu;
    constexpr std::uint32_t negative_one = 0xbf800000u;
    constexpr std::uint32_t exact_fused = 0xa8800000u;
    const auto staged = ee::evaluate_vu_vector_candidate(op::madd,ee::e_vu_operand::vector,
        {lhs,0,0,0},{rhs,0,0,0},0,{negative_one,0,0,0},{},8,1,0,0);
    const auto observed = ee::evaluate_vu_observed_mac_lane({negative_one,false},lhs,rhs,false);
    if (!staged || staged->value[0] != 0xb3800000u || staged->value[0] == exact_fused)
    {
        return 4;
    }
    for (unsigned kind = 0; kind < reports.size(); ++kind)
    {
        const auto& report = reports[kind];
        if (report.total != samples * (kind >= 8 ? 3u : 1u) ||
            report.unequal_words > report.total || report.unequal_flags > report.total)
        {
            return 5;
        }
        std::cout << names[kind] << " samples=" << report.total
            << " unequal_words=" << report.unequal_words
            << " unequal_flags=";
        if (kind >= 8)
        {
            std::cout << "not_compared";
        }
        else
        {
            std::cout << report.unequal_flags;
        }
        if (report.first)
        {
            std::cout << " first(a,b,acc,math,observed)=";
            for (const auto word : report.example)
            {
                std::cout << ' ' << std::hex << std::setw(8) << std::setfill('0') << word;
            }
            std::cout << std::dec;
        }
        std::cout << '\n';
    }
    std::cout << "ACC discriminator math=" << std::hex << staged->value[0]
        << " observed=" << observed.final.bits << " exact_fused=" << exact_fused << '\n';
    return 0;
}
