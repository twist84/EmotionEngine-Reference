#pragma once

#include <ee_reference/gs_transfer.hpp>

#include <algorithm>
#include <bit>

namespace ee_reference::devices
{
struct s_gs_word_mask
{
    unsigned word;
    std::uint32_t mask;
};

struct s_gs_block_mask
{
    unsigned block;
    std::uint32_t union_word_mask;
};

// The exact set of normalized physical bits. The optional caller mask
// is in physical 32-bit word coordinates, not an inferred FBMSK policy.
// A footprint is independent of execution order and duplicate accesses.
class c_gs_storage_footprint
{
public:
    static inline std::optional<c_gs_storage_footprint> build(
        std::span<const s_gs_pixel_location> locations,
        std::uint32_t enabled_word_bits = 0xffffffffu)
    {
        if (locations.size() > 65536u)
        {
            return {};
        }
        c_gs_storage_footprint result;
        result.m_words.reserve(locations.size()*2u);
        for (const auto location : locations)
        {
            if (!valid_gs_payload_location(location))
            {
                return {};
            }
            auto first = gs_transfer_detail::first_bit(location);
            unsigned left = location.payload_bits;
            for (;left != 0u;)
            {
                const auto shift=static_cast<unsigned>(first % 32u);
                const auto count=std::min(left,32u-shift);
                const auto mask=static_cast<std::uint32_t>(
                    ((std::uint64_t{1} << count)-1u) << shift) & enabled_word_bits;
                if (mask != 0u)
                {
                    result.m_words.push_back({static_cast<unsigned>(first/32u),mask});
                }
                first+=count;
                left-=count;
            }
        }
        std::sort(result.m_words.begin(),result.m_words.end(),
            [](const auto& a,const auto& b) { return a.word < b.word; });
        std::size_t count=0u;
        for (const auto item : result.m_words)
        {
            if (count != 0u && result.m_words[count-1u].word == item.word)
            {
                result.m_words[count-1u].mask |= item.mask;
            }
            else
            {
                result.m_words[count++]=item;
            }
        }
        result.m_words.resize(count);
        for (const auto item : result.m_words)
        {
            const auto block=item.word/64u;
            if (!result.m_blocks.empty() && result.m_blocks.back().block==block)
            {
                result.m_blocks.back().union_word_mask |= item.mask;
            }
            else
            {
                result.m_blocks.push_back({block,item.mask});
            }
            result.m_pages[block/32u] |= std::uint32_t{1} << (block%32u);
        }
        return result;
    }

    std::span<const s_gs_word_mask> words() const { return m_words; }
    std::span<const s_gs_block_mask> blocks() const { return m_blocks; }
    const std::array<std::uint32_t,512>& pages() const { return m_pages; }

private:
    c_gs_storage_footprint()=default;
    std::vector<s_gs_word_mask> m_words;
    std::vector<s_gs_block_mask> m_blocks;
    std::array<std::uint32_t,512> m_pages{};
};

// Explicit 11-bit coordinate wrapping and existing source-observed
// addressing (including raw odd/zero stride). Not transfer legality.
inline std::optional<c_gs_storage_footprint> observe_gs_rectangle_storage(
    const s_gs_transfer_buffer& buffer,unsigned x,unsigned y,unsigned width,unsigned height,
    std::uint32_t enabled_word_bits=0xffffffffu)
{
    const auto count=std::uint64_t{width}*height;
    if (x>=2048u || y>=2048u || count==0u || count>65536u ||
        !observe_gs_surface_pixel(buffer,x,y))
    {
        return {};
    }
    std::vector<s_gs_pixel_location> locations;
    locations.reserve(static_cast<std::size_t>(count));
    for (unsigned row=0u;row<height;++row)
    {
        for (unsigned col=0u;col<width;++col)
        {
            locations.push_back(observe_gs_surface_pixel(buffer,
                (x+col)%2048u,(y+row)%2048u)->wrapped);
        }
    }
    return c_gs_storage_footprint::build(locations,enabled_word_bits);
}

struct s_gs_storage_overlap
{
    unsigned common_pages{}, common_blocks{}, common_block_mask_candidates{};
    unsigned common_words{}, overlapping_words{}, overlapping_bits{};
};

// Common block plus union-mask intersection is conservative: matching
// bit lanes in different words may still be disjoint. Only exact word
// masks establish actual bit intersections in this observation model.
// No cache invalidation, timing, ordering or safe reordering inferred.
inline s_gs_storage_overlap compare_gs_storage(const c_gs_storage_footprint& a,
    const c_gs_storage_footprint& b)
{
    s_gs_storage_overlap result{};
    for (std::size_t i=0u;i<a.pages().size();++i)
    {
        if (a.pages()[i]!=0u && b.pages()[i]!=0u)
        {
            ++result.common_pages;
        }
        result.common_blocks+=static_cast<unsigned>(std::popcount(a.pages()[i]&b.pages()[i]));
    }
    const auto blocks_a=a.blocks(), blocks_b=b.blocks();
    for (std::size_t i=0u,j=0u;i<blocks_a.size() && j<blocks_b.size();)
    {
        if (blocks_a[i].block<blocks_b[j].block) { ++i; }
        else if (blocks_b[j].block<blocks_a[i].block) { ++j; }
        else
        {
            if ((blocks_a[i].union_word_mask & blocks_b[j].union_word_mask)!=0u)
            {
                ++result.common_block_mask_candidates;
            }
            ++i; ++j;
        }
    }
    const auto words_a=a.words(), words_b=b.words();
    for (std::size_t i=0u,j=0u;i<words_a.size() && j<words_b.size();)
    {
        if (words_a[i].word<words_b[j].word) { ++i; }
        else if (words_b[j].word<words_a[i].word) { ++j; }
        else
        {
            ++result.common_words;
            const auto mask=words_a[i].mask & words_b[j].mask;
            if (mask!=0u)
            {
                ++result.overlapping_words;
                result.overlapping_bits+=static_cast<unsigned>(std::popcount(mask));
            }
            ++i; ++j;
        }
    }
    return result;
}
}
