#include <ee_reference/gs_ordered_dependencies.hpp>

#include <array>

namespace d=ee_reference::devices;

int main()
{
    const std::array<d::s_gs_pixel_location,1> low{{{0u,0u,24u}}};
    const std::array<d::s_gs_pixel_location,1> high{{{3u,0u,8u}}};
    const std::array<d::s_gs_pixel_location,1> next{{{4u,0u,24u}}};
    const std::array<d::s_gs_pixel_location,1> separate{{{256u,0u,24u}}};
    const auto l=d::c_gs_storage_footprint::build(low);
    const auto h=d::c_gs_storage_footprint::build(high);
    const auto n=d::c_gs_storage_footprint::build(next);
    const auto s=d::c_gs_storage_footprint::build(separate);
    if (!l || !h || !n || !s)
    {
        return 1;
    }
    using access=d::s_gs_storage_access;
    const std::array accesses{access{nullptr,&*l},access{&*l,nullptr},
        access{&*h,&*h},access{&*n,nullptr},access{&*l,&*l},
        access{&*s,nullptr}};
    const auto result=d::observe_gs_ordered_dependencies(accesses);
    if (!result || result->size()!=9u)
    {
        return 2;
    }
    const auto& first=(*result)[0];
    if (first.earlier!=0u || first.later!=1u || first.raw.overlapping_bits!=24u ||
        first.war.common_blocks || first.waw.common_blocks)
    {
        return 3;
    }
    const auto& second=(*result)[1];
    if (second.earlier!=0u || second.later!=2u ||
        second.raw.common_words!=1u || second.raw.overlapping_bits!=0u ||
        second.raw.common_blocks!=1u || second.raw.common_block_mask_candidates!=0u ||
        second.waw.common_words!=1u || second.waw.overlapping_bits!=0u)
    {
        return 4;
    }
    const auto& third=(*result)[2];
    if (third.earlier!=1u || third.later!=2u || third.war.common_words!=1u ||
        third.war.overlapping_bits!=0u)
    {
        return 5;
    }
    const auto& fourth=(*result)[3];
    if (fourth.earlier!=0u || fourth.later!=3u ||
        fourth.raw.common_words!=0u || fourth.raw.common_block_mask_candidates!=1u ||
        fourth.raw.overlapping_bits!=0u)
    {
        return 6;
    }
    const auto& final=(*result)[8];
    if (final.earlier!=3u || final.later!=4u || final.war.common_block_mask_candidates!=1u ||
        final.war.overlapping_bits!=0u)
    {
        return 7;
    }
    const auto& waw=(*result)[5];
    if (waw.earlier!=0u || waw.later!=4u || waw.raw.overlapping_bits!=24u ||
        waw.waw.overlapping_bits!=24u)
    {
        return 8;
    }
    using error=d::e_gs_dependency_error;
    const std::array bad{access{}};
    auto failed=d::observe_gs_ordered_dependencies(bad);
    if (failed || failed.error()!=error::invalid_access)
    {
        return 9;
    }
    std::array<access,257> large{};
    failed=d::observe_gs_ordered_dependencies(large);
    if (failed || failed.error()!=error::access_limit)
    {
        return 10;
    }
    const auto pair=std::span(accesses).first(2u);
    failed=d::observe_gs_ordered_dependencies(pair,515u);
    if (failed || failed.error()!=error::work_limit)
    {
        return 11;
    }
    const auto bounded=d::observe_gs_ordered_dependencies(pair,516u);
    if (!bounded || bounded->size()!=1u)
    {
        return 12;
    }
    const std::array readers{access{&*l,nullptr},access{&*l,nullptr}};
    const auto read_only=d::observe_gs_ordered_dependencies(readers,0u);
    if (!read_only || !read_only->empty())
    {
        return 13;
    }
    const auto empty=d::observe_gs_ordered_dependencies({},0u);
    return empty && empty->empty()?0:14;
}
