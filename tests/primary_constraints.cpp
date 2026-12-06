#include <ee_reference/primary_constraints.hpp>
#include <ee_reference/vu_observations.hpp>
#include <ee_reference/coprocessor_access.hpp>

namespace ee = ee_reference;
using constraint = ee::e_spec_constraint;

static_assert(ee::specified_wired_value(47) == constraint::matches);
static_assert(ee::specified_wired_value(48) == constraint::outside);
static_assert(ee::specified_xitop(ee::e_vu_unit::vu0, 0xffffu) == 0xffu);
static_assert(ee::specified_xitop(ee::e_vu_unit::vu1, 0xffffu) == 0x3ffu);

int main()
{
    for (unsigned index = 0; index < 32; ++index)
    {
        if (ee::specified_fcr_index(false, index) !=
                (index == 0 || index == 31 ? constraint::matches : constraint::outside) ||
            ee::specified_fcr_index(true, index) !=
                (index == 31 ? constraint::matches : constraint::outside))
        {
            return 1;
        }
    }
    // The peer read aliases are deliberately not promoted to defined operands.
    if (ee::specified_fcr_index(false, 1) != constraint::outside ||
        !ee::observe_cfc1(1, 1, 0, 0x1234u))
    {
        return 2;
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
        if (!selected ||
            ee::specified_vu_unit(*selected, ee::e_vu_unit::vu0) !=
                (row.name == "xitop" ? constraint::matches : constraint::outside) ||
            ee::specified_vu_unit(*selected, ee::e_vu_unit::vu1) != constraint::matches)
        {
            return 3;
        }
        const bool external = row.name == "xitop" || row.name == "xtop" || row.name == "xgkick";
        if (ee::specified_vu_e_delay(*selected, true) !=
            (external ? constraint::outside : constraint::no_observation))
        {
            return 4;
        }
    }
    return 0;
}
