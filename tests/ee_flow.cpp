#include <ee_reference/ee_flow.hpp>

namespace a = ee_reference::analysis;

int main()
{
    // BEQL target and fallthrough differ; delay is taken-only.
    constexpr std::array<std::uint32_t, 7> words{
        0x50220003u, 0, 0x08000406u, 0, 0x3c030000u, 0x34631018u, 0x00600008u};
    const auto read = [&](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        if (pc < 0x1000u || pc >= 0x1000u + words.size() * 4u)
        {
            return std::nullopt;
        }
        return words[(pc - 0x1000u) / 4u];
    };
    const auto graph = a::inspect_ee_flow(0x1000, read);
    if (!graph || graph->nodes.size() != 5 || graph->nodes[0].successors.size() != 2 ||
        !graph->nodes[0].successors[0].executes_delay ||
        graph->nodes[0].successors[1].executes_delay ||
        graph->nodes[0].delay_pc != 0x1004u)
    {
        return 1;
    }
    // A jump also reaches the JR directly, so the observed join blocks
    // propagation of the value established by LUI/ORI on the other path.
    for (const auto& node : graph->nodes)
    {
        if (node.pc == 0x1018u && node.indirect_candidate)
        {
            return 2;
        }
    }
    const auto local = a::inspect_ee_flow(0x1010, read);
    if (!local || local->nodes.size() != 3 ||
        local->nodes.back().indirect_candidate != 0x1018u ||
        local->nodes.back().defining_pc != 0x1014u ||
        local->nodes.back().boundary != a::e_ee_boundary::missing_delay)
    {
        return 3;
    }
    const auto seed = a::inspect_ee_flow(0x2000, [](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        return pc == 0x2000 ? 0x03800008u : 0u; // JR GP
    }, 0x4000);
    if (!seed || seed->nodes[0].indirect_candidate != 0x4000u ||
        seed->nodes[0].defining_pc || !seed->nodes[0].successors.empty())
    {
        return 4;
    }
    static_assert(a::ee_transfer(0, 0x04100001u).kind == a::e_ee_transfer::conditional);
    static_assert(!a::ee_transfer(0, 0x04100001u).likely);
    static_assert(a::ee_transfer(0, 0x04120001u).likely);
    if (a::inspect_ee_flow(0x1000, read, {}, 1) || a::inspect_ee_flow(1, read))
    {
        return 5;
    }
    return 0;
}
