// Isolated comparison driver. Native and peer builds are separate
// executables; no external implementation is imported into the library.
#include <array>
#include <cstdint>
#include <iostream>

#if defined(EE_GS_SWIZZLE_PEER)
#include <muglm/muglm.hpp>
using VkDeviceAddress = std::uint64_t; // unrelated shared-header field; no Vulkan calls
#include <swizzle_utils.h>
#else
#include <ee_reference/gs_address.hpp>
#endif

namespace
{
struct s_format
{
    unsigned psm, page_width, page_height;
};

constexpr std::array formats{
    s_format{0x00,64,32},s_format{0x01,64,32},s_format{0x02,64,64},
    s_format{0x0a,64,64},s_format{0x13,128,64},s_format{0x14,128,128},
    s_format{0x1b,64,32},s_format{0x24,64,32},s_format{0x2c,64,32},
    s_format{0x30,64,32},s_format{0x31,64,32},s_format{0x32,64,64},
    s_format{0x3a,64,64}};

struct s_configuration
{
    unsigned base, stride, page_x, page_y;
};

constexpr std::array configurations{
    s_configuration{0,2,0,0},s_configuration{1,3,1,1},
    s_configuration{31,0,1,1},s_configuration{16383,63,1,1},
    s_configuration{16370,1,2,3},s_configuration{32,4,0,1}};

void emit_u32(std::uint32_t value)
{
    for (unsigned i=0u;i<4u;++i)
    {
        std::cout.put(static_cast<char>((value>>(i*8u))&255u));
    }
}

bool emit(s_format format,unsigned base,unsigned stride,unsigned x,unsigned y)
{
    unsigned bits=0u, payload=0u;
#if defined(EE_GS_SWIZZLE_PEER)
    const auto index=ParallelGS::swizzle_PS2(x,y,base,stride,format.psm,0x3fffffu);
    const unsigned shift=format.psm==0x1bu || format.psm==0x24u?24u:
        format.psm==0x2cu?28u:0u;
    bits=index*ParallelGS::get_stride_per_pixel(format.psm)+shift;
    payload=ParallelGS::get_bits_per_pixel(format.psm);
#else
    const auto location=ee_reference::devices::observe_gs_surface_pixel({base,stride,format.psm},x,y);
    if (!location)
    {
        return false;
    }
    bits=location->wrapped.byte_offset*8u+location->wrapped.bit_offset;
    payload=location->wrapped.payload_bits;
#endif
    emit_u32(format.psm);
    emit_u32(base);
    emit_u32(stride);
    emit_u32(x);
    emit_u32(y);
    emit_u32(bits);
    emit_u32(payload);
    return static_cast<bool>(std::cout);
}
}

int main()
{
    std::ios::sync_with_stdio(false);
    for (const auto format : formats)
    {
#if defined(EE_GS_SWIZZLE_PEER)
        const auto geometry=ParallelGS::get_data_structure(format.psm);
        if (geometry.page_width!=format.page_width || geometry.page_height!=format.page_height)
        {
            return 1;
        }
#else
        const auto geometry=ee_reference::devices::gs_pixel_geometry(format.psm);
        if (!geometry || geometry->page_width!=format.page_width || geometry->page_height!=format.page_height)
        {
            return 1;
        }
#endif
        for (const auto config : configurations)
        {
            for (unsigned y=0u;y<format.page_height;++y)
            {
                for (unsigned x=0u;x<format.page_width;++x)
                {
                    if (!emit(format,config.base,config.stride,
                        config.page_x*format.page_width+x,config.page_y*format.page_height+y))
                    {
                        return 2;
                    }
                }
            }
        }
        // All 14-bit base fields, including non-page-aligned depth
        // bases, with page boundaries and maximum 11-bit coordinates.
        for (unsigned base=0u;base<16384u;++base)
        {
            if (!emit(format,base,2u,0u,0u) ||
                !emit(format,base,2u,format.page_width-1u,format.page_height-1u) ||
                !emit(format,base,2u,format.page_width,format.page_height) ||
                !emit(format,base,63u,2047u,2047u))
            {
                return 3;
            }
        }
        for (unsigned stride=0u;stride<64u;++stride)
        {
            for (const unsigned base : {0u,17u,16383u})
            {
                for (const unsigned x : {0u,format.page_width-1u,format.page_width,2047u})
                {
                    for (const unsigned y : {0u,format.page_height-1u,format.page_height,2047u})
                    {
                        if (!emit(format,base,stride,x,y))
                        {
                            return 4;
                        }
                    }
                }
            }
        }
    }
    std::cout.flush();
    return std::cout?0:5;
}
