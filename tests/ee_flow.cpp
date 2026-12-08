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
    // Startup observations remain nontraversed and are graph-local.
    for (const auto number : {60u, 61u, 100u, 4u})
    {
        const auto startup_read = [&](std::uint32_t pc) -> std::optional<std::uint32_t>
        {
            return pc == 0x1000u ? std::optional{0x24030000u | number} :
                pc == 0x1004u ? std::optional{0x0000000cu} : std::nullopt;
        };
        const auto startup = a::inspect_ee_flow(0x1000u, startup_read);
        if (!startup || startup->nodes.size() != 2u || !startup->nodes.back().successors.empty())
        {
            return 16;
        }
        const auto observations = a::observe_ee_startup_syscalls(*startup);
        if (number == 4u ? !observations.empty() : observations.size() != 1u ||
            observations[0].setup_pc != 0x1000u || observations[0].syscall_pc != 0x1004u ||
            observations[0].number != number || observations[0].continuation_pc != 0x1008u ||
            observations[0].continuation_executable_mapping.has_value())
        {
            return 17;
        }
        const auto direct = a::inspect_ee_flow(0x1004u, startup_read);
        if (!direct || !a::observe_ee_startup_syscalls(*direct).empty())
        {
            return 18;
        }
    }
    // A competing edge to the syscall disqualifies a sequential observation,
    // even when the edge is a nontraversed call target.
    for (const auto branch : {0x10220002u, 0x0c000403u})
    {
        const std::array startup_words{branch, 0u, 0x2403003cu, 0x0000000cu};
        const auto joined = a::inspect_ee_flow(0x1000u, [&](std::uint32_t pc) -> std::optional<std::uint32_t>
        {
            return pc >= 0x1000u && pc <= 0x100cu ?
                std::optional{startup_words[(pc - 0x1000u) / 4u]} : std::nullopt;
        }, {}, 4u, policy::intraprocedural_candidates);
        if (!joined || !a::observe_ee_startup_syscalls(*joined).empty())
        {
            return 19;
        }
    }
    for (const auto setup_word : {0x2402003cu, 0x3403003cu, 0x24030004u})
    {
        if (a::ee_startup_syscall_number(setup_word, 0x0000000cu))
        {
            return 20;
        }
    }
    if (a::ee_startup_syscall_number(0x2403003cu, 0x0000004cu))
    {
        return 21;
    }
    const auto slot_entry = a::inspect_ee_flow(0x1000u, [](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        constexpr std::array slot_words{0x08000401u, 0x2403003cu, 0x0000000cu};
        return pc >= 0x1000u && pc <= 0x1008u ?
            std::optional{slot_words[(pc - 0x1000u) / 4u]} : std::nullopt;
    });
    const auto wrapping = a::inspect_ee_flow(0xfffffff8u, [](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        return pc == 0xfffffff8u ? std::optional{0x2403003cu} :
            pc == 0xfffffffcu ? std::optional{0x0000000cu} : std::nullopt;
    });
    if (!slot_entry || !wrapping || !a::observe_ee_startup_syscalls(*slot_entry).empty() ||
        !a::observe_ee_startup_syscalls(*wrapping).empty())
    {
        return 22;
    }
    // Original minimal ELF with a file-backed continuation, then a BSS-only
    // continuation. Validate exact pair bytes, mapping budget and stale graph.
    std::array<std::uint8_t, 160> image{};
    const auto put = [&](std::size_t offset, std::uint32_t value, unsigned size = 4u)
    {
        for (unsigned i = 0; i < size; ++i)
        {
            image[offset + i] = static_cast<std::uint8_t>(value >> (i * 8u));
        }
    };
    image[0] = 0x7fu; image[1] = 'E'; image[2] = 'L'; image[3] = 'F';
    image[4] = 1u; image[5] = 1u; image[6] = 1u;
    put(16, 2, 2); put(18, 8, 2); put(20, 1); put(24, 0x1000);
    put(28, 52); put(40, 52, 2); put(42, 32, 2); put(44, 1, 2);
    put(52, 1); put(56, 128); put(60, 0x1000); put(68, 12);
    put(72, 12); put(76, 5); put(80, 4);
    put(128, 0x2403003cu); put(132, 0x0000000cu);
    const auto file = ee_reference::elf::c_file::open(image);
    if (!file)
    {
        return 23;
    }
    const auto mapped = a::inspect_ee_elf_flow(*file, 0x1000u);
    if (!mapped)
    {
        return 24;
    }
    const auto mapped_observations = a::observe_ee_elf_startup_syscalls(*file, *mapped, 3u);
    const auto limited_mapping = a::observe_ee_elf_startup_syscalls(*file, *mapped, 2u);
    if (!mapped_observations || mapped_observations->size() != 1u ||
        mapped_observations->front().continuation_executable_mapping != true || limited_mapping ||
        limited_mapping.error() != a::e_ee_flow_error::mapping_limit)
    {
        return 25;
    }
    put(68, 8);
    const auto bss = ee_reference::elf::c_file::open(image);
    if (!bss)
    {
        return 26;
    }
    const auto bss_observations = a::observe_ee_elf_startup_syscalls(*bss, *mapped);
    if (!bss_observations || bss_observations->size() != 1u ||
        bss_observations->front().continuation_executable_mapping != false)
    {
        return 27;
    }
    put(128, 0x2403003du);
    const auto stale = ee_reference::elf::c_file::open(image);
    if (!stale)
    {
        return 28;
    }
    const auto stale_observations = a::observe_ee_elf_startup_syscalls(*stale, *mapped);
    if (!stale_observations || !stale_observations->empty())
    {
        return 29;
    }
    return 0;
}
