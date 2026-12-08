#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace ee_reference::analysis
{
enum class e_guard_delay_effect { annulled, preserves_index, writes_index, unknown };

struct s_ee_guard_branch
{
    std::uint32_t target;
    bool taken, executes_delay;
    e_guard_delay_effect delay_effect;
};

struct s_ee_index_guard
{
    std::uint32_t compare_pc, branch_pc, delay_pc, bound;
    unsigned index_register, flag_register;
    std::array<std::uint32_t,3> words;
    s_ee_guard_branch success, failure;
};

// Lexical projection of adjacent SLTIU and BEQ/BNE (ordinary or likely).
// Accept positive signed immediates only. Comparison is unsigned low-64,
// so a true predicate implies the low 32 bits are below the same bound.
// No reaching-definition, dominance, mapping, execution or legality proof.
// Only NOP and nontrapping ADDIU/ORI are classified as delay effects.
constexpr std::optional<s_ee_index_guard> observe_ee_index_guard(
    std::uint32_t pc,std::array<std::uint32_t,3> words)
{
    if (pc%4u!=0u || pc>0xfffffff0u || words[0]>>26u!=11u)
    {
        return {};
    }
    const auto index=(words[0]>>21u)&31u;
    const auto flag=(words[0]>>16u)&31u;
    const auto bound=words[0]&0xffffu;
    if (index==0u || flag==0u || index==flag || bound==0u || bound>32767u)
    {
        return {};
    }
    const auto op=words[1]>>26u;
    const auto rs=(words[1]>>21u)&31u;
    const auto rt=(words[1]>>16u)&31u;
    if ((op!=4u && op!=5u && op!=20u && op!=21u) ||
        !((rs==flag && rt==0u) || (rs==0u && rt==flag)))
    {
        return {};
    }
    const auto imm=std::int64_t{words[1]&0xffffu};
    const auto displacement=(imm-(imm>=32768?65536:0))*4;
    const auto taken_address=std::int64_t{pc}+8+displacement;
    if (taken_address<0 || taken_address>0xffffffffLL)
    {
        return {};
    }
    const bool likely=op>=20u, success_taken=op==5u || op==21u;
    const auto delay_op=words[2]>>26u;
    auto effect=e_guard_delay_effect::unknown;
    if (words[2]==0u)
    {
        effect=e_guard_delay_effect::preserves_index;
    }
    else if (delay_op==9u || delay_op==13u)
    {
        effect=((words[2]>>16u)&31u)==index?e_guard_delay_effect::writes_index:
            e_guard_delay_effect::preserves_index;
    }
    const auto edge=[&](bool taken)
    {
        const bool executes=taken || !likely;
        return s_ee_guard_branch{taken?static_cast<std::uint32_t>(taken_address):pc+12u,
            taken,executes,executes?effect:e_guard_delay_effect::annulled};
    };
    return s_ee_index_guard{pc,pc+4u,pc+8u,bound,index,flag,words,
        edge(success_taken),edge(!success_taken)};
}
}
