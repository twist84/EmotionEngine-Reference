#include <ee_reference/analysis.hpp>

namespace a = ee_reference::analysis;

constexpr std::uint32_t ins(unsigned op, unsigned base, unsigned reg, unsigned immediate)
{
    return (op << 26) | (base << 21) | (reg << 16) | (immediate & 0xffffu);
}

int main()
{
    constexpr std::array<std::uint32_t, 3> words{ins(0x22, 4, 5, 3), 0, ins(0x26, 4, 5, 0)};
    constexpr auto pair = a::unaligned_pair(words, 0);
    static_assert(pair && pair->second == 2 && pair->width == 4 && pair->offset == 0);
    constexpr std::array<std::uint32_t, 2> reverse{ins(0x2d, 4, 5, 0xfff8), ins(0x2c, 4, 5, 0xffff)};
    static_assert(a::unaligned_pair(reverse, 0)->offset == -8);
    constexpr std::array<std::uint32_t, 2> same_side{ins(0x22, 4, 5, 3), ins(0x22, 4, 5, 0)};
    static_assert(!a::unaligned_pair(same_side, 0));
    constexpr std::array<std::uint32_t, 2> wrong_direction{ins(0x22, 4, 5, 0), ins(0x26, 4, 5, 3)};
    static_assert(!a::unaligned_pair(wrong_direction, 0));
    constexpr std::array<std::uint32_t, 2> clobber{ins(0x22, 4, 4, 3), ins(0x26, 4, 4, 0)};
    static_assert(!a::unaligned_pair(clobber, 0));
    constexpr std::array<std::uint32_t, 3> intervening{words[0], ins(9, 4, 4, 1), words[2]};
    static_assert(!a::unaligned_pair(intervening, 0));
    constexpr std::array<std::uint32_t, 2> mixed{ins(0x22, 4, 5, 3), ins(0x2e, 4, 5, 0)};
    static_assert(!a::unaligned_pair(mixed, 0));

    a::c_address_block block(0x100000u);
    const auto gp = block.step(ins(0x23, 28, 2, 0xfffcu), 0);
    if (!gp || gp->address != 0x0ffffcu || gp->base != 28 || block.constant(2))
    {
        return 1;
    }
    block.step(ins(0x0f, 0, 3, 0x1234), 1);
    block.step(ins(0x09, 3, 3, 0x8000), 2);
    const auto absolute = block.step(ins(0x2b, 3, 2, 4), 3);
    if (!absolute || absolute->address != 0x12338004u ||
        absolute->access != a::e_address_access::store || block.constant(3)->origin != 2)
    {
        return 2;
    }
    const auto partial = block.step(ins(0x22, 3, 3, 3), 4);
    if (!partial || !partial->partial || block.constant(3))
    {
        return 3;
    }
    block.step(ins(4, 0, 0, 1), 5);
    if (!block.stopped() || block.step(ins(0x23, 28, 2, 0), 6))
    {
        return 4;
    }
    a::c_address_block unknown;
    if (unknown.step(ins(0x23, 28, 2, 0), 0) || unknown.stopped())
    {
        return 5;
    }
    unknown.step(ins(0x09, 0, 0, 1), 1);
    if (unknown.constant(0)->low_word != 0)
    {
        return 6;
    }
    return 0;
}
