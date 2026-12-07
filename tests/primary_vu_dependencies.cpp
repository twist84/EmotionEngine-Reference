#include <ee_reference/primary_vu_dependencies.hpp>

namespace ee = ee_reference;

int main()
{
    using b = ee::e_primary_vu_bank;
    using p = ee::e_primary_vu_producer;
    using d = ee::e_primary_vu_dependency;
    for (unsigned pending = 0u; pending < 32u; ++pending)
    {
        for (unsigned next = 0u; next < 32u; ++next)
        {
            for (unsigned a = 0u; a < 16u; ++a)
            {
                for (unsigned z = 0u; z < 16u; ++z)
                {
                    const ee::s_primary_vu_operand from{b::vf,pending,a},to{b::vf,next,z};
                    const bool same = pending != 0u && pending == next && a != 0u && z != 0u;
                    const bool overlap = same && (a & z) != 0u;
                    if (ee::primary_vu_dependency(false,false,from,to,p::fmac,false) !=
                            (overlap ? d::wait_writeback : d::no_wait) ||
                        ee::primary_vu_dependency(false,true,from,to,p::fmac,false) != d::no_wait ||
                        ee::primary_vu_dependency(false,false,from,to,p::fmac,true) !=
                            (overlap ? d::unspecified : d::no_wait) ||
                        ee::primary_vu_dependency(true,false,from,to,p::fmac,true) !=
                            (same ? d::wait_writeback : d::no_wait))
                    {
                        return 1;
                    }
                }
            }
        }
    }
    for (unsigned reg = 0u; reg < 16u; ++reg)
    {
        const ee::s_primary_vu_operand vi{b::vi,reg,0u},vf{b::vf,reg,8u};
        if (ee::primary_vu_dependency(false,false,vi,vi,p::integer_load,false) !=
                (reg != 0u ? d::wait_writeback : d::no_wait) ||
            ee::primary_vu_dependency(false,false,vi,vi,p::integer_calculation,false) != d::no_wait ||
            ee::primary_vu_dependency(false,false,vi,vi,p::integer_load,true) !=
                (reg != 0u ? d::unspecified : d::no_wait) ||
            ee::primary_vu_dependency(true,false,vi,vf,p::integer_calculation,false) !=
                (reg != 0u ? d::wait_writeback : d::no_wait) ||
            ee::primary_vu_dependency(false,false,vi,vf,p::integer_calculation,false) != d::no_wait)
        {
            return 2;
        }
    }
    using w = ee::e_primary_vu_writer;
    for (unsigned bits = 0u; bits < 8u; ++bits)
    {
        const auto result = ee::primary_vu_write_priority((bits & 1u) != 0u,(bits & 2u) != 0u,(bits & 4u) != 0u);
        const auto expected = bits >= 4u ? std::optional<w>{w::cop2} :
            bits >= 2u ? std::optional<w>{w::upper} : bits == 1u ? std::optional<w>{w::lower} : std::nullopt;
        if (result != expected)
        {
            return 3;
        }
    }
    using e = ee::e_primary_vu_flag_effect;
    constexpr unsigned results[] = {0u,15u,15u,0u,48u,16u,48u,0u,0u};
    constexpr unsigned sticky[] = {0u,960u,960u,0u,3072u,1024u,3072u,0u,4032u};
    for (unsigned i = 0u; i < 10u; ++i)
    {
        const auto flags = ee::primary_vu_flag_fields(static_cast<e>(i));
        if (flags.has_value() != (i < 9u))
        {
            return 4;
        }
        if (flags && (flags->status_result != results[i] || flags->status_sticky != sticky[i] ||
            flags->mac != (i == 1u || i == 2u ? 65535u : 0u) ||
            flags->clip != (i == 3u || i == 7u ? 16777215u : 0u) ||
            flags->status_clear != (i == 5u ? 32u : 0u) ||
            flags->product_sticky != (i == 2u) || flags->clip_replace != (i == 7u) ||
            flags->sticky_replace != (i == 8u)))
        {
            return 5;
        }
    }
    using c = ee::e_primary_vu_flag_collision;
    for (unsigned upper = 0u; upper < 9u; ++upper)
    {
        for (unsigned lower = 0u; lower < 9u; ++lower)
        {
            const auto expected = upper > 3u || (lower > 0u && lower < 4u) ? c::unspecified :
                upper == 3u && lower == 7u ? c::lower_clip_replaces :
                (upper == 1u || upper == 2u) && lower == 8u ? c::unresolved_status : c::independent;
            if (ee::primary_vu_flag_collision(static_cast<e>(upper),static_cast<e>(lower)) != expected)
            {
                return 6;
            }
        }
    }
    constexpr unsigned writeback[] = {4u,4u,4u,7u,7u,13u};
    for (unsigned i = 0u; i < 7u; ++i)
    {
        const auto pub = ee::primary_vu_publication(static_cast<ee::e_primary_vu_publication>(i));
        if (pub.has_value() != (i < 6u) ||
            (pub && (pub->t_to_writeback != writeback[i] ||
                pub->t_to_ordinary_operand != (i == 1u ? 1u : writeback[i]))))
        {
            return 7;
        }
    }
    if (ee::primary_vu_dependency(false,false,{b::vf,32u,1u},{b::vf,1u,1u},p::fmac,false) != d::unspecified ||
        ee::primary_vu_dependency(false,false,{b::special,0u,0u},{b::special,0u,0u},p::other,false) != d::unspecified)
    {
        return 8;
    }
    return 0;
}
