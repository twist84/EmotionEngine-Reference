#include <ee_reference/vu_memory_overlap.hpp>

namespace ee = ee_reference;
using k = ee::e_vu_local_overlap;
using u = ee::e_vu_unit;
using p = ee::e_vu_address_policy;

int main()
{
    for (auto unit : {u::vu0,u::vu1})
    {
        const int size = unit == u::vu0 ? 256 : 1024;
        for (int a : {0,1,size - 1})
        {
            for (int b : {0,1,size - 1})
            {
                for (unsigned m = 0u; m < 16u; ++m)
                {
                    for (unsigned n = 0u; n < 16u; ++n)
                    {
                        for (unsigned rw = 0u; rw < 4u; ++rw)
                        {
                            const bool first_write = (rw & 1u) != 0u;
                            const bool second_write = (rw & 2u) != 0u;
                            const unsigned lanes = a == b ? m & n : 0u;
                            const auto expected = lanes == 0u ? k::disjoint :
                                rw == 0u ? k::read_only_overlap :
                                rw == 1u ? k::read_after_write :
                                rw == 2u ? k::write_after_read : k::write_after_write;
                            const auto result = ee::observe_vu_local_overlap(unit,
                                {a,m,first_write},{b,n,second_write});
                            if (result.kind != expected || result.overlapping_lanes != lanes ||
                                !result.earlier || !result.later || result.earlier->alias ||
                                result.later->alias || result.earlier->byte_address !=
                                    static_cast<unsigned>(a) * 16u ||
                                result.later->byte_address != static_cast<unsigned>(b) * 16u)
                            {
                                return 1;
                            }
                        }
                    }
                }
            }
        }
        const auto canonical = ee::observe_vu_local_overlap(unit,{0,15u,true},{size,15u,false});
        const auto wrapped = ee::observe_vu_local_overlap(unit,{0,15u,true},{size,15u,false},p::observed_wrap);
        if (canonical.kind != k::unresolved || canonical.overlapping_lanes ||
            wrapped.kind != k::read_after_write || !wrapped.later || !wrapped.later->alias ||
            wrapped.overlapping_lanes != 15u)
        {
            return 2;
        }
        const auto unknown = ee::observe_vu_local_overlap(unit,{{},15u,true},{0,15u,false});
        if (unknown.kind != k::unresolved || unknown.earlier || !unknown.later ||
            unknown.overlapping_lanes)
        {
            return 3;
        }
    }
    // Distinct symbolic base registers can hold the same qword value.
    const auto equal = ee::observe_vu_local_overlap(u::vu0,{5,8u,false},{5,8u,true});
    const auto aperture = ee::observe_vu_local_overlap(u::vu0,{0x400,15u,true},{0x400,15u,false});
    if (equal.kind != k::write_after_read || aperture.kind != k::unresolved ||
        !aperture.earlier || aperture.earlier->region != ee::e_vu_address_region::vu1_vf ||
        aperture.overlapping_lanes ||
        ee::observe_vu_local_overlap(u::vu0,{0,16u,true},{0,1u,false}).kind != k::invalid ||
        ee::observe_vu_local_overlap(static_cast<u>(99),{0,1u,true},{0,1u,false}).kind != k::invalid ||
        ee::observe_vu_local_overlap(u::vu1,{0,1u,true},{0,1u,false},static_cast<p>(99)).kind != k::invalid)
    {
        return 4;
    }
    return 0;
}
