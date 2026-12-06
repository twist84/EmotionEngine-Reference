#include <ee_reference/vu_flow.hpp>

namespace ee = ee_reference;
namespace a = ee_reference::analysis;
namespace d = ee_reference::devices;

int main()
{
    d::s_mpg_image image{ee::e_vu_unit::vu0,
        std::vector<std::optional<d::s_mpg_word>>(512)};
    const auto set = [&](unsigned pc, std::uint32_t lower, std::uint32_t upper)
    {
        image.slots[pc / 8u] = d::s_mpg_word{lower, upper, 0, 0, 1};
    };
    constexpr auto nop = 0x8000033cu;
    constexpr auto upper = 0x000002ffu;
    // Conditional branch, delay at 8, target 24, fallthrough 16.
    set(0, 0x50000002u, upper);
    set(8, nop, upper);
    set(16, nop, upper | 0x40000000u);
    set(24, nop, upper);
    // 24 is both a delay pair and an ordinary direct target.
    set(32, 0x48000000u, upper);
    set(40, nop, upper);
    const auto graph = a::inspect_vu_flow(image, 0);
    if (!graph || graph->nodes.size() != 4 ||
        graph->nodes[0].successors != std::vector<std::uint32_t>{24, 16} ||
        graph->nodes[0].delay_pc != 8u || graph->nodes[1].pc != 24 ||
        graph->nodes[2].boundary != a::e_vu_boundary::end ||
        graph->nodes[2].delay_pc != 24u ||
        graph->nodes[3].boundary != a::e_vu_boundary::indirect)
    {
        return 1;
    }
    if (a::inspect_vu_flow(image, 1) || a::inspect_vu_flow(image, 0, 1))
    {
        return 2;
    }
    // I bit prevents a branch-looking literal from being decoded.
    set(0, 0x40000000u, upper | 0x80000000u);
    const auto literal = a::inspect_vu_flow(image, 0);
    if (!literal || literal->nodes[0].transfer != a::e_vu_transfer::none ||
        literal->nodes[0].successors != std::vector<std::uint32_t>{8})
    {
        return 3;
    }
    // Wrapped branch and delay; branch to self cannot grow the worklist.
    set(0xff8, 0x400007ffu, upper);
    set(0, nop, upper);
    const auto wrap = a::inspect_vu_flow(image, 0xff8);
    if (!wrap || wrap->nodes.size() != 1 || wrap->nodes[0].delay_pc != 0u ||
        wrap->nodes[0].direct_target != 0xff8u)
    {
        return 4;
    }
    image.slots[0].reset();
    const auto missing = a::inspect_vu_flow(image, 0xff8);
    if (!missing || missing->nodes[0].boundary != a::e_vu_boundary::missing_delay ||
        !missing->nodes[0].successors.empty())
    {
        return 5;
    }
    set(0, 0x40000000u, upper);
    const auto nested = a::inspect_vu_flow(image, 0xff8);
    if (!nested || nested->nodes[0].boundary != a::e_vu_boundary::complex_delay)
    {
        return 6;
    }
    const std::array<std::uint8_t, 8> raw{0x3c, 3, 0, 0x80, 0xff, 2, 0, 0};
    const auto bytes = a::inspect_vu_bytes(raw, ee::e_vu_unit::vu1, 0x100, 0x100);
    if (!bytes || bytes->nodes.size() != 2 ||
        bytes->nodes[1].boundary != a::e_vu_boundary::missing_pair ||
        a::inspect_vu_bytes(raw, ee::e_vu_unit::vu0, 0x1000, 0))
    {
        return 7;
    }
    // A memory operation in an E-delay pair is outside specified
    // placement rules, but a branch-looking immediate literal is not.
    set(0, nop, upper | 0x40000000u);
    set(8, 0x00000000u, upper); // LQ
    const auto restricted = a::inspect_vu_flow(image, 0);
    if (!restricted || restricted->nodes[0].boundary != a::e_vu_boundary::complex_delay)
    {
        return 8;
    }
    set(8, 0x00000000u, upper | 0x80000000u);
    const auto end_literal = a::inspect_vu_flow(image, 0);
    if (!end_literal || end_literal->nodes[0].boundary != a::e_vu_boundary::end)
    {
        return 9;
    }
    return 0;
}
