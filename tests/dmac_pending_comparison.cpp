#include <ee_reference/dmac_pending_comparison.hpp>

namespace d=ee_reference::devices;

int main()
{
    // Exhaust every status/mask combination of the six upper causes
    // and reserved slots, with each ordinary channel independently.
    for (unsigned channel=0u;channel<10u;++channel)
    {
        for (unsigned state=0u;state<128u;++state)
        {
            for (unsigned mask=0u;mask<128u;++mask)
            {
                const auto flags=((state & 63u)<<10u) |
                    ((state & 64u)!=0u?1u<<channel:0u);
                const auto masks=((mask & 63u)<<10u) |
                    ((mask & 64u)!=0u?1u<<channel:0u);
                const auto result=d::compare_dmac_pending(flags | (masks<<16u));
                d::s_dmac_pending_comparison expected{};
                for (unsigned bit=0u;bit<16u;++bit)
                {
                    const auto cause=1u<<bit;
                    if ((flags & cause)==0u)
                    {
                        continue;
                    }
                    if (bit==15u)
                    {
                        expected.primary|=cause;
                    }
                    if ((masks & cause)==0u)
                    {
                        continue;
                    }
                    if (bit<10u)
                    {
                        expected.primary|=cause;
                        expected.legacy_channels|=cause;
                        expected.play|=cause;
                        expected.dobie|=cause;
                        expected.iris|=cause;
                    }
                    else if (bit<15u)
                    {
                        expected.dobie|=cause;
                        if (bit==13u || bit==14u)
                        {
                            expected.primary|=cause;
                            expected.play|=cause;
                        }
                        if (bit==14u)
                        {
                            expected.iris|=cause;
                        }
                    }
                }
                if (result.primary!=expected.primary ||
                    result.legacy_channels!=expected.legacy_channels ||
                    result.play!=expected.play || result.dobie!=expected.dobie ||
                    result.iris!=expected.iris)
                {
                    return 1;
                }
            }
        }
    }
    const auto all=d::compare_dmac_pending(0xffffffffu);
    return all.primary==0xe3ffu && all.legacy_channels==0x3ffu &&
        all.play==0x63ffu && all.dobie==0x7fffu && all.iris==0x43ffu?0:2;
}
