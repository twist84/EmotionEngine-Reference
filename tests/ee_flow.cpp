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
    using policy = a::e_ee_flow_policy;
    using edge = a::e_ee_edge;
    // Ordinary call, indirect call, conditional likely link, return.
    // The callee is not traversed and a possible return is not a
    // demonstrated edge. Neither call's delay is an ordinary node.
    constexpr std::array<std::uint32_t, 12> calls{
        0x0c00080au,0u,0x0320f809u,0u,0x04920005u,0u,
        0x03e00008u,0u,0u,0u,0x03e00008u,0u};
    const auto call_read = [&](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        if (pc < 0x2000u || pc >= 0x2000u + calls.size() * 4u)
        {
            return {};
        }
        return calls[(pc-0x2000u)/4u];
    };
    const auto legacy = a::inspect_ee_flow(0x2000u,call_read);
    const auto intra = a::inspect_ee_flow(0x2000u,call_read,{},4u,policy::intraprocedural_candidates);
    if (!legacy || legacy->nodes.size() != 2u || legacy->nodes[1].pc != 0x2028u ||
        !intra || intra->nodes.size() != 4u ||
        intra->nodes[0].successors.size() != 2u ||
        intra->nodes[0].successors[0].kind != edge::call_target ||
        a::traversed_ee_edge(edge::call_target,policy::intraprocedural_candidates) ||
        intra->nodes[0].successors[1].kind != edge::call_return_candidate ||
        intra->nodes[1].pc != 0x2008u || intra->nodes[1].successors.size() != 1u ||
        intra->nodes[1].successors[0].kind != edge::call_return_candidate ||
        intra->nodes[2].pc != 0x2010u || intra->nodes[2].successors.size() != 3u ||
        intra->nodes[2].successors[1].kind != edge::not_taken ||
        intra->nodes[2].successors[1].executes_delay ||
        intra->nodes[2].successors[2].kind != edge::call_return_candidate ||
        !intra->nodes[2].successors[2].executes_delay ||
        intra->nodes[3].pc != 0x2018u || !intra->nodes[3].successors.empty())
    {
        return 6;
    }
    for (const auto word : {0x03e0f809u,0x07f10001u,0x03200009u,0x03e00008u})
    {
        const auto one = a::inspect_ee_flow(0x3000u,[&](std::uint32_t pc) -> std::optional<std::uint32_t>
        {
            return pc == 0x3000u ? word : pc == 0x3004u ? std::optional<std::uint32_t>{0u} : std::nullopt;
        },{},4u,policy::intraprocedural_candidates);
        if (!one)
        {
            return 7;
        }
        for (const auto& successor : one->nodes[0].successors)
        {
            if (successor.kind == edge::call_return_candidate)
            {
                return 8;
            }
        }
    }
    // A recursive target is recorded without recursively expanding;
    // a missing or nested delay does not create a continuation.
    for (const auto delay : {std::optional<std::uint32_t>{0u},
        std::optional<std::uint32_t>{0x08000c00u},std::optional<std::uint32_t>{}})
    {
        const auto recursive = a::inspect_ee_flow(0x3000u,[&](std::uint32_t pc) -> std::optional<std::uint32_t>
        {
            return pc == 0x3000u ? std::optional<std::uint32_t>{0x0c000c00u} :
                pc == 0x3004u ? delay : std::nullopt;
        },{},2u,policy::intraprocedural_candidates);
        if (!recursive || recursive->nodes.size() != (delay == 0u ? 2u : 1u) ||
            recursive->nodes[0].successors.size() != (delay == 0u ? 2u : 0u))
        {
            return 9;
        }
    }
    // The new policy is additive: seven directly reviewed scalar forms,
    // four distinct unresolved slot cases, no fabricated call return.
    constexpr std::array reviewed{0x50220003u, 0x54220003u, 0x58200003u,
        0x5c200003u, 0x04220003u, 0x04230003u, 0x04330003u};
    constexpr std::array unresolved{std::optional<std::uint32_t>{},
        std::optional<std::uint32_t>{1u}, std::optional<std::uint32_t>{0x08000404u},
        std::optional<std::uint32_t>{0x0000000cu}};
    for (const auto word : reviewed)
    {
        for (const auto delay : unresolved)
        {
            const auto sparse_read = [&](std::uint32_t pc) -> std::optional<std::uint32_t>
            {
                return pc == 0x1000u ? std::optional{word} : pc == 0x1004u ? delay :
                    pc == 0x1008u ? std::optional{0x0000000cu} : std::nullopt;
            };
            for (const auto old_policy : {policy::direct_edges, policy::intraprocedural_candidates})
            {
                const auto old = a::inspect_ee_flow(0x1000u, sparse_read, {}, 2u, old_policy);
                if (!old || old->nodes.size() != 1u || !old->nodes[0].successors.empty())
                {
                    return 10;
                }
            }
            const auto refined = a::inspect_ee_flow(0x1000u, sparse_read, {}, 2u,
                policy::intraprocedural_annulled_candidates);
            if (!refined || refined->nodes.size() != 2u || refined->nodes[1].pc != 0x1008u ||
                refined->nodes[0].boundary != (delay ? a::e_ee_boundary::complex_delay : a::e_ee_boundary::missing_delay) ||
                refined->nodes[0].delay_word != delay || refined->nodes[0].successors.size() != 1u ||
                refined->nodes[0].successors[0].target != 0x1008u ||
                refined->nodes[0].successors[0].kind != edge::not_taken || refined->nodes[0].successors[0].executes_delay)
            {
                return 11;
            }
            const auto limited = a::inspect_ee_flow(0x1000u, sparse_read, {}, 1u,
                policy::intraprocedural_annulled_candidates);
            if (limited || limited.error() != a::e_ee_flow_error::node_limit)
            {
                return 12;
            }
        }
    }
    // Ordinary branch, BLTZALL, COP1 likely, reserved BLEZL rt, RA source,
    // and statically always-taken scalar likely branches are excluded.
    for (const auto word : {0x10220003u, 0x04320003u, 0x45030003u, 0x58210003u,
        0x07f30003u, 0x50210003u, 0x58000003u, 0x04030003u, 0x04130003u})
    {
        const auto excluded = a::inspect_ee_flow(0x1000u, [&](std::uint32_t pc) -> std::optional<std::uint32_t>
        {
            return pc == 0x1000u ? std::optional{word} : std::nullopt;
        }, {}, 2u, policy::intraprocedural_annulled_candidates);
        if (!excluded || excluded->nodes.size() != 1u || !excluded->nodes[0].successors.empty())
        {
            return 13;
        }
    }
    if (a::ee_reviewed_annulled_path(0xfffffffcu, 0x50220003u) ||
        a::traversed_ee_edge(edge::call_target, policy::intraprocedural_annulled_candidates))
    {
        return 14;
    }
    const auto missing_target = a::inspect_ee_flow(0x1000u, [](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        return pc == 0x1000u ? std::optional{0x50220003u} : std::nullopt;
    }, {}, 2u, policy::intraprocedural_annulled_candidates);
    if (!missing_target || missing_target->nodes.size() != 2u ||
        missing_target->nodes[1].boundary != a::e_ee_boundary::missing || missing_target->nodes[1].word)
    {
        return 15;
    }
    return 0;
}
