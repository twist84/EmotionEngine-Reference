#include <ee_reference/ee_data_flow.hpp>
#include <cstdlib>

namespace a = ee_reference::analysis;

template<std::size_t n>
auto inspect(std::uint32_t base, const std::array<std::uint32_t, n>& words,
    std::optional<std::uint32_t> gp = {}, std::size_t work = 65536)
{
    return a::inspect_ee_data_flow(base, [&](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        if (pc < base || (pc - base) / 4u >= words.size() || pc % 4u != 0)
        {
            return {};
        }
        return words[(pc - base) / 4u];
    }, gp, 4096, work);
}

const a::s_ee_data_flow_node& at(const a::s_ee_data_flow& flow, std::uint32_t pc)
{
    for (std::size_t i = 0; i < flow.graph.nodes.size(); ++i)
    {
        if (flow.graph.nodes[i].pc == pc)
        {
            return flow.nodes[i];
        }
    }
    std::abort();
}

int main()
{
    // Equal low words from different definitions survive, but not origin.
    std::array<std::uint32_t, 9> diamond{
        0x10850004u, 0u, 0x24081234u, 0x08000406u, 0u,
        0x24081234u, 0xad090004u, 0x03e00008u, 0u};
    const auto same = inspect(0x1000, diamond);
    if (!same)
    {
        return 1;
    }
    const auto& join = at(*same, 0x1018);
    if (!join.incoming || !(*join.incoming)[8] || (*join.incoming)[8]->low_word != 0x1234u ||
        (*join.incoming)[8]->origin || !join.address || join.address->address != 0x1238u)
    {
        return 2;
    }
    diamond[5] = 0x24081235u;
    const auto different = inspect(0x1000, diamond);
    if (!different || (*at(*different, 0x1018).incoming)[8] || at(*different, 0x1018).address)
    {
        return 3;
    }
    // Likely delay slot executed only on taken edge.
    std::array<std::uint32_t, 6> likely{
        0x50850003u, 0x24080007u, 0x03e00008u, 0u, 0x03e00008u, 0u};
    const auto split = inspect(0x2000, likely);
    if (!split || (*at(*split, 0x2008).incoming)[8] ||
        !(*at(*split, 0x2010).incoming)[8] || (*at(*split, 0x2010).incoming)[8]->low_word != 7u ||
        (*at(*split, 0x2010).incoming)[8]->origin != 0x2004u)
    {
        return 4;
    }
    likely[0] = 0x10850003u;
    const auto ordinary = inspect(0x2000, likely);
    if (!ordinary || !(*at(*ordinary, 0x2008).incoming)[8] ||
        (*at(*ordinary, 0x2008).incoming)[8]->low_word != 7u)
    {
        return 5;
    }
    // Provisional call return loses both pre-call and delay definitions.
    constexpr std::array<std::uint32_t, 6> call{
        0x24080009u, 0x0c001000u, 0x24090005u, 0x240a0001u, 0x03e00008u, 0u};
    const auto returned = inspect(0x3000, call);
    if (!returned || (*at(*returned, 0x300c).incoming)[8] ||
        (*at(*returned, 0x300c).incoming)[9] || !(*at(*returned, 0x3010).incoming)[10])
    {
        return 6;
    }
    // Loop backedge invalidates an initially known induction variable.
    constexpr std::array<std::uint32_t, 6> loop{
        0x24080000u, 0x25080001u, 0x1485fffeu, 0u, 0x03e00008u, 0u};
    const auto cyclic = inspect(0x4000, loop);
    if (!cyclic || (*at(*cyclic, 0x4004).incoming)[8] || (*at(*cyclic, 0x4010).incoming)[8])
    {
        return 7;
    }
    // Unsupported ordinary instruction clears stale facts. A later LUI
    // recovers a low word; a load kills its destination, including base alias.
    constexpr std::array<std::uint32_t, 8> unknown{
        0x24080009u, 0x00084840u, 0x3c0a1234u, 0x8d4a0004u,
        0xad480000u, 0x03e00008u, 0xaf880004u, 0u};
    const auto reset = inspect(0x5000, unknown, 0x7000u);
    if (!reset || (*at(*reset, 0x5008).incoming)[8] || (*at(*reset, 0x5008).incoming)[28] ||
        !at(*reset, 0x500c).address || at(*reset, 0x500c).address->address != 0x12340004u ||
        (*at(*reset, 0x5010).incoming)[10] || at(*reset, 0x5010).address || at(*reset, 0x5014).delay_address)
    {
        return 8;
    }
    constexpr std::array<std::uint32_t, 2> delay{0x03e00008u, 0xaf880004u};
    const auto seeded = inspect(0x6000, delay, 0xfffffffcu);
    if (!seeded || !at(*seeded, 0x6000).delay_address || at(*seeded, 0x6000).delay_address->address != 0u ||
        (*at(*seeded, 0x6000).incoming)[0]->low_word != 0u)
    {
        return 9;
    }
    const auto bounded = inspect(0x4000, loop, {}, 5);
    if (bounded || bounded.error() != a::e_ee_data_flow_error::work_limit ||
        inspect(0x4001, loop) || a::inspect_ee_data_flow(0x1000, [](std::uint32_t){return 0u;}, {}, 1))
    {
        return 10;
    }
    // A direct self-edge with a changing delay definition must converge
    // without preserving a fact from the first traversal.
    constexpr std::array<std::uint32_t, 5> self{
        0x24080000u, 0x1485ffffu, 0x25080001u, 0x03e00008u, 0u};
    const auto repeated = inspect(0x7000, self);
    if (!repeated || (*at(*repeated, 0x7004).incoming)[8] ||
        (*at(*repeated, 0x700c).incoming)[8])
    {
        return 11;
    }
    return 0;
}
