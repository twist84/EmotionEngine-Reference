#include <ee_reference/gs_storage_overlap.hpp>

namespace d=ee_reference::devices;

int main()
{
    const auto color=d::observe_gs_rectangle_storage({0,1,1},0,0,8,8);
    const auto high=d::observe_gs_rectangle_storage({0,1,0x1b},0,0,8,8);
    const auto full=d::observe_gs_rectangle_storage({0,1,0},0,0,8,8);
    const auto low_nibble=d::observe_gs_rectangle_storage({0,1,0x24},0,0,8,8);
    const auto high_nibble=d::observe_gs_rectangle_storage({0,1,0x2c},0,0,8,8);
    if (!color || !high || !full || !low_nibble || !high_nibble)
    {
        return 1;
    }
    const auto separate=d::compare_gs_storage(*color,*high);
    if (separate.common_pages!=1u || separate.common_blocks!=1u ||
        separate.common_words!=64u || separate.common_block_mask_candidates!=0u ||
        separate.overlapping_bits!=0u || d::compare_gs_storage(*full,*color).overlapping_bits!=1536u ||
        d::compare_gs_storage(*full,*high).overlapping_bits!=512u ||
        d::compare_gs_storage(*low_nibble,*high_nibble).overlapping_bits!=0u ||
        d::compare_gs_storage(*high,*high_nibble).overlapping_bits!=256u)
    {
        return 2;
    }
    const auto a=d::observe_gs_rectangle_storage({0,1,0},0,0,1,1);
    const auto b=d::observe_gs_rectangle_storage({0,1,0},1,0,1,1);
    const auto c=d::observe_gs_rectangle_storage({0,1,0},8,0,1,1);
    if (!a || !b || !c)
    {
        return 3;
    }
    const auto coarse=d::compare_gs_storage(*a,*b);
    const auto same_page=d::compare_gs_storage(*a,*c);
    if (coarse.common_blocks!=1u || coarse.common_block_mask_candidates!=1u ||
        coarse.common_words!=0u || coarse.overlapping_bits!=0u ||
        same_page.common_pages!=1u || same_page.common_blocks!=0u)
    {
        return 4;
    }
    // A valid raw payload may straddle word/block boundaries.
    const std::array<d::s_gs_pixel_location,3> straddle{{{255,0,32},{255,0,32},{259,0,8}}};
    const auto mask=d::c_gs_storage_footprint::build(straddle,0x00ffffffu);
    if (!mask || mask->words().size()!=1u || mask->words()[0].word!=64u ||
        mask->words()[0].mask!=0x00ffffffu || mask->blocks().size()!=1u)
    {
        return 5;
    }
    const auto wrap=d::observe_gs_rectangle_storage({16383,1,0},8,0,1,1);
    const auto depth=d::observe_gs_rectangle_storage({24,1,0x30},0,0,1,1);
    const auto xy_wrap=d::observe_gs_rectangle_storage({0,1,0},2047,0,2,1);
    if (!wrap || !depth || !xy_wrap || d::compare_gs_storage(*a,*wrap).overlapping_bits!=32u ||
        d::compare_gs_storage(*a,*depth).overlapping_bits!=32u ||
        d::compare_gs_storage(*a,*xy_wrap).overlapping_bits!=32u)
    {
        return 6;
    }
    // Independent bit-array oracle for all pairings of 13 formats,
    // including mixed-width and high-half/nibble aliases.
    for (unsigned p=0u;p<64u;++p)
    {
        if (!d::gs_pixel_geometry(p)) { continue; }
        for (unsigned q=0u;q<64u;++q)
        {
            if (!d::gs_pixel_geometry(q)) { continue; }
            const auto first=d::observe_gs_rectangle_storage({0,2,p},0,0,17,9);
            const auto second=d::observe_gs_rectangle_storage({0,2,q},3,1,13,11);
            if (!first || !second) { return 7; }
            std::array<bool,65536> bits_a{},bits_b{};
            for (unsigned y=0u;y<9u;++y)
            {
                for (unsigned x=0u;x<17u;++x)
                {
                    const auto loc=*d::gs_page_pixel(p,x,y);
                    const auto begin=loc.byte_offset*8u+loc.bit_offset;
                    for (unsigned i=0u;i<loc.payload_bits;++i) { bits_a[begin+i]=true; }
                }
            }
            for (unsigned y=1u;y<12u;++y)
            {
                for (unsigned x=3u;x<16u;++x)
                {
                    const auto loc=*d::gs_page_pixel(q,x,y);
                    const auto begin=loc.byte_offset*8u+loc.bit_offset;
                    for (unsigned i=0u;i<loc.payload_bits;++i) { bits_b[begin+i]=true; }
                }
            }
            unsigned expected=0u;
            for (std::size_t i=0u;i<bits_a.size();++i)
            {
                if (bits_a[i] && bits_b[i]) { ++expected; }
            }
            const auto observed=d::compare_gs_storage(*first,*second);
            if (observed.overlapping_bits!=expected ||
                (expected!=0u && observed.common_block_mask_candidates==0u))
            {
                return 8;
            }
        }
    }
    const std::array<d::s_gs_pixel_location,1> invalid{{{4194303u,0u,32u}}};
    if (d::c_gs_storage_footprint::build(invalid) ||
        d::observe_gs_rectangle_storage({0,1,0},0,0,65537,1) ||
        d::observe_gs_rectangle_storage({0,1,0},2048,0,1,1) ||
        d::observe_gs_rectangle_storage({0,1,0x12},0,0,1,1) ||
        d::observe_gs_rectangle_storage({0,1,0},0,0,0,1))
    {
        return 9;
    }
    const auto empty=d::observe_gs_rectangle_storage({0,1,0},0,0,1,1,0u);
    return empty && empty->words().empty() && empty->blocks().empty() &&
        d::compare_gs_storage(*empty,*a).overlapping_bits==0u ? 0 : 10;
}
