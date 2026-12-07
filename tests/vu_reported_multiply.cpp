#include <ee_reference/vu_observed_arithmetic.hpp>

#include <iostream>

namespace ee = ee_reference;

namespace
{
struct s_reported_case
{
    std::uint32_t fs,ft,recorded,mathematical;
};

// PS2Recomp issue 165, comment 7071094624, 2026-11-21.
// Two explicit operand/result pairs, not the full seven-case corpus.
constexpr s_reported_case cases[] = {
    {0x3f800001u,0x3f808000u,0x3f808001u,0x3f808001u},
    {0x3f800000u,0x43018000u,0x43017fffu,0x43018000u}
};
}

int main()
{
    unsigned mathematical_matches = 0u, observed_matches = 0u;
    for (const auto& row : cases)
    {
        for (const auto operand : {ee::e_vu_operand::vector,ee::e_vu_operand::x})
        {
            const auto mathematical = ee::evaluate_vu_vector_candidate(ee::e_vu_vector_op::mul,
                operand,{row.fs,0,0,0},{row.ft,0,0,0},0,{},{},8,1,0,0);
            if (!mathematical || mathematical->value[0] != row.mathematical)
            {
                return 1;
            }
        }
        mathematical_matches += static_cast<unsigned>(row.mathematical == row.recorded);
        const auto observed = ee::vu_observed_fp::multiply_word(row.fs,row.ft);
        if (observed.bits != row.recorded)
        {
            return 2;
        }
        ++observed_matches;
    }
    // Synthetic operand-order differential, not an additional authenticated
    // hardware input/output pair from the incomplete source table.
    if (ee::vu_observed_fp::multiply_word(0x43018000u,0x3f800000u).bits != 0x43018000u)
    {
        return 3;
    }
    std::cout << "Reported distinct operand/result pairs: 2; mathematical matches: "
        << mathematical_matches << "; source-observed matches: " << observed_matches << '\n';
    return mathematical_matches == 1u && observed_matches == 2u ? 0 : 4;
}
