#include <ee_reference/gs_address.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <set>
#include <utility>
#include <vector>
#include <emmintrin.h>

using u32 = std::uint32_t;
using gs_rectf = struct s_rectf { float x, y, z, w; };
struct s_int2 { int x, y; };
using gs_int2 = s_int2;
struct s_psm { s_int2 pgs; unsigned fmt; };
s_psm gs_psm[64]{};
enum { ATST_NEVER, ATST_ALWAYS, ATST_LESS, ATST_LEQUAL,
    ATST_EQUAL, ATST_GEQUAL, ATST_GREATER, ATST_NOTEQUAL };
enum { GS_POINT_CLASS, GS_LINE_CLASS, GS_TRIANGLE_CLASS, GS_SPRITE_CLASS };
enum { ZTST_ALWAYS = 1 };
struct gs_tc_target {};
struct s_device { struct { bool clip_control; } m_features; } device;
s_device* g_gs_device_c = &device;
struct s_prim { bool AA1; };
struct gs_hw_draw_config
{
    struct { unsigned ztst, zwe; } depth;
    struct { std::array<u32, 4> max_depth; } cb_vs;
    struct { std::array<float, 4> TA_MaxDepth_Af; } cb_ps;
    struct { unsigned zclamp; } ps;
};
struct gs_renderer_hw
{
    struct
    {
        gs_hw_draw_config m_conf;
        struct
        {
            struct { unsigned PSM; bool ZMSK; } ZBUF;
            struct { bool ZTE; unsigned ZTST; bool ATE; unsigned ATST, AREF; } TEST;
        } m_cached_ctx;
    } hw;
    struct
    {
        struct { struct { gs_rectf p; } m_max; unsigned m_primclass; } m_vt;
        s_prim* PRIM;
    } gs;
};
__m128 gs_v4i_loadu(const float* f) { return _mm_loadu_ps(f); }
__m128i gs_v4i_cvtt_i32(__m128 f) { return _mm_cvttps_epi32(f); }
void gs_v4i_storeu(int* p, __m128i v) { _mm_storeu_si128(reinterpret_cast<__m128i*>(p), v); }

// Exact extracted peer bodies; only the fixture layout above is supplied.
#include "pure.inc"
#include "emulate.inc"

namespace
{
void check(bool condition, const char* label)
{
    if (!condition)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}

constexpr std::array<unsigned,16> source_bits{
    3,4,5,6,7,11,12,13,14,15,19,20,21,22,23,31};

void mask_controls()
{
    for (unsigned bit = 0; bit < 32; ++bit)
    {
        u32 expected = 0;
        for (unsigned i = 0; i < source_bits.size(); ++i)
        {
            if (source_bits[i] == bit)
            {
                expected = u32{1} << i;
            }
        }
        check(gs_hw_mask_32_to_16(u32{1} << bit) == expected, "mask basis");
    }
    for (u32 n = 0; n < 65536u; ++n)
    {
        u32 expanded = 0;
        for (unsigned bit = 0; bit < source_bits.size(); ++bit)
        {
            if ((n >> bit) & 1u)
            {
                expanded |= u32{1} << source_bits[bit];
            }
        }
        check(gs_hw_mask_32_to_16(expanded) == n, "mask exhaustive");
        check(gs_hw_mask_32_to_16(expanded | 0x7f070707u) == n, "ignored mask bits");
    }
    std::cout << "mask 32 131072\n";
}

void page_controls()
{
    unsigned cases = 0, incomplete = 0, zero = 0;
    for (unsigned psm : {0u,1u,2u,10u,19u,20u,27u,36u,44u,48u,49u,50u,58u})
    {
        const auto g = ee_reference::devices::gs_pixel_geometry(psm);
        check(g.has_value(), "native format");
        // Explicitly supplied native page dimensions, not an independent peer table comparison.
        gs_psm[psm].pgs = {static_cast<int>(g->page_width), static_cast<int>(g->page_height)};
        for (unsigned width : {0u,1u,2u,3u,7u,32u,63u})
        {
            for (unsigned pages : {0u,1u,2u,3u,7u,31u,32u,63u,64u,4095u})
            {
                int rect[4]{};
                gs_hw_draw_rect_for_pages(width, psm, pages, rect);
                const auto divisor = std::max(width, 1u);
                const auto rows = pages / divisor;
                check(rect[0] == 0 && rect[1] == 0 &&
                    rect[2] == static_cast<int>(width * g->page_width) &&
                    rect[3] == static_cast<int>(rows * g->page_height), "page projection");
                ++cases;
                incomplete += pages % divisor != 0u;
                zero += rect[2] == 0 || rect[3] == 0;
            }
        }
    }
    std::cout << "page " << cases << ' ' << incomplete << ' ' << zero << '\n';
}

using rect = std::array<int,4>;
using pixels = std::set<std::pair<int,int>>;
pixels covered(const rect& r)
{
    pixels result;
    for (int y = r[1]; y < r[3]; ++y)
    {
        for (int x = r[0]; x < r[2]; ++x)
        {
            result.emplace(x,y);
        }
    }
    return result;
}
void rect_controls()
{
    std::vector<rect> rectangles;
    for (int x = -1; x < 3; ++x)
    {
        for (int y = -1; y < 3; ++y)
        {
            for (int w = 1; w <= 3; ++w)
            {
                for (int z = 1; z <= 3; ++z)
                {
                    rectangles.push_back({x,y,x+w,y+z});
                }
            }
        }
    }
    unsigned cases = 0, unions = 0, later = 0;
    for (const auto& a : rectangles)
    {
        for (const auto& b : rectangles)
        {
            auto all = covered(a);
            const auto b_pixels = covered(b);
            all.insert(b_pixels.begin(), b_pixels.end());
            const rect bounds{std::min(a[0],b[0]),std::min(a[1],b[1]),
                std::max(a[2],b[2]),std::max(a[3],b[3])};
            const bool rectangular = covered(bounds) == all;
            rect actual{};
            gs_hw_joined_rect(a.data(),b.data(),actual.data());
            check(actual == (rectangular ? bounds : b), "rectangle pixel-set oracle");
            auto alias = a;
            gs_hw_joined_rect(alias.data(),b.data(),alias.data());
            check(alias == actual, "rectangle aliased output");
            ++cases;
            unions += rectangular;
            later += !rectangular;
        }
    }
    const rect empty{0,0,0,0};
    for (const auto& b : rectangles)
    {
        rect actual{};
        gs_hw_joined_rect(empty.data(),b.data(),actual.data());
        check(actual == b, "empty prior rectangle");
    }
    std::cout << "rect " << cases << ' ' << unions << ' ' << later << ' '
        << rectangles.size() << '\n';
}

bool integer_alpha(unsigned mode, unsigned a, unsigned ref)
{
    switch (mode)
    {
        case ATST_NEVER: return false;
        case ATST_ALWAYS: return true;
        case ATST_LESS: return a < ref;
        case ATST_LEQUAL: return a <= ref;
        case ATST_EQUAL: return a == ref;
        case ATST_GEQUAL: return a >= ref;
        case ATST_GREATER: return a > ref;
        case ATST_NOTEQUAL: return a != ref;
        default: std::abort();
    }
}

bool shader_alpha(unsigned mode, float a, float ref)
{
    switch (mode)
    {
        case 1: return a <= ref;
        case 2: return a >= ref;
        case 3: return std::abs(a-ref) <= 0.5f;
        case 4: return std::abs(a-ref) >= 0.5f;
        default: std::abort();
    }
}
void alpha_controls()
{
    unsigned disabled = 0, unconditional = 0, mapped = 0, comparisons = 0;
    for (unsigned mode = 0; mode < 8; ++mode)
    {
        for (unsigned ref = 0; ref < 256; ++ref)
        {
            for (bool second : {false,true})
            {
                gs_renderer_hw r{};
                auto& t = r.hw.m_cached_ctx.TEST;
                t.ATST = mode;
                t.AREF = ref;
                float threshold = -77.0f;
                u32 selector = 99;
                gs_hw_emulate_atst(&r,&threshold,&selector,second);
                check(threshold == -77.0f && selector == 99u, "disabled alpha preserves");
                ++disabled;
                t.ATE = true;
                gs_hw_emulate_atst(&r,&threshold,&selector,second);
                if (mode == ATST_NEVER || mode == ATST_ALWAYS)
                {
                    check(selector == 0u && threshold == -77.0f, "unconditional mapping");
                    ++unconditional;
                    continue;
                }
                ++mapped;
                for (unsigned a = 0; a < 256; ++a)
                {
                    check(shader_alpha(selector,static_cast<float>(a),threshold) ==
                        (integer_alpha(mode,a,ref) != second), "alpha integer predicate");
                    ++comparisons;
                }
            }
        }
    }
    std::cout << "alpha " << disabled << ' ' << unconditional << ' ' << mapped << ' ' << comparisons << '\n';
}

void depth_controls()
{
    unsigned cases = 0, vertex = 0, shader = 0, untouched = 0;
    gs_tc_target target;
    for (unsigned psm : {48u,49u,50u,58u})
    {
        const auto g = ee_reference::devices::gs_pixel_geometry(psm);
        check(g && g->depth, "native depth geometry");
        const auto max = static_cast<u32>((std::uint64_t{1} << g->payload_bits) - 1u);
        gs_psm[psm].fmt = (32u-g->payload_bits)/8u;
        for (unsigned primitive = 0; primitive < 4; ++primitive)
        for (bool ds : {false,true})
        for (bool zte : {false,true})
        for (bool mask : {false,true})
        for (bool aa : {false,true})
        for (bool clip : {false,true})
        for (float z : {0.0f,65535.0f,65536.0f,16777215.0f,16777216.0f,2147483520.0f,2147483648.0f,-1.0f})
        {
            gs_renderer_hw r{};
            s_prim prim{aa};
            r.gs.PRIM = &prim;
            r.gs.m_vt.m_primclass = primitive;
            r.gs.m_vt.m_max.p.z = z;
            r.hw.m_cached_ctx.ZBUF = {psm,mask};
            r.hw.m_cached_ctx.TEST.ZTE = zte;
            r.hw.m_cached_ctx.TEST.ZTST = 3;
            auto& c = r.hw.m_conf;
            c.depth = {7,9};
            c.cb_vs.max_depth.fill(0x12345678u);
            c.cb_ps.TA_MaxDepth_Af.fill(-77.0f);
            c.ps.zclamp = 7;
            device.m_features.clip_control = clip;
            gs_hw_emulate_zbuffer(&r,ds ? &target : nullptr);
            check(c.depth.ztst == (ds && zte ? 3u : 1u), "depth comparison selection");
            check(c.depth.zwe == (ds && zte ? unsigned(!mask && !(aa && primitive == GS_LINE_CLASS)) : 9u), "depth write selection");
            untouched += !(ds && zte);
            // x86 CVTTPS2DQ returns INT_MIN for positive out-of-range input.
            const auto converted = z >= 2147483648.0f ? 0x80000000u :
                static_cast<u32>(static_cast<std::int32_t>(z));
            const bool needs = converted > max;
            const bool v = needs && (primitive == GS_POINT_CLASS || primitive == GS_SPRITE_CLASS);
            const bool s = needs && !v && !mask;
            check(c.cb_vs.max_depth == std::array<u32,4>{v?max:0xffffffffu,v?max:0xffffffffu,0x12345678u,0x12345678u}, "depth vertex clamp");
            const float threshold = s ? std::ldexp(static_cast<float>(max),clip?-32:-24) : 1.0f;
            check(c.cb_ps.TA_MaxDepth_Af == std::array<float,4>{-77.0f,-77.0f,threshold,-77.0f} &&
                c.ps.zclamp == unsigned(s), "depth shader clamp");
            ++cases;
            vertex += v;
            shader += s;
        }
    }
    std::cout << "depth " << cases << ' ' << vertex << ' ' << shader << ' ' << untouched << '\n';
}
}

int main()
{
    mask_controls();
    page_controls();
    rect_controls();
    alpha_controls();
    depth_controls();
}
