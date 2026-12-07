#pragma once

#include <ee_reference/ee_flow.hpp>

namespace ee_reference::analysis
{
// Static shape associated with the pinned GAS short-loop workaround.
// Not a hardware erratum detector, assembler scheduling model or legality test.
enum class e_short_loop_shape
{
    outside_shape, canonical_nop_delay, candidate, unresolved
};

struct s_short_loop_observation
{
    e_short_loop_shape shape{e_short_loop_shape::unresolved};
    std::optional<std::uint32_t> target;
    unsigned instruction_count{}; // includes branch and delay, if known
    std::optional<std::uint32_t> delay_word;
};

// Caller supplies a uniquely mapped, executable word reader.
// At most six words are inspected; no wrapped intervals or guessed words.
template<typename t_reader>
constexpr s_short_loop_observation observe_short_loop(std::uint32_t pc,t_reader read)
{
    using e=e_short_loop_shape;
    using k=e_ee_transfer;
    s_short_loop_observation result{};
    if ((pc & 3u)!=0u || pc>0xfffffffbu)
    {
        return result;
    }
    const auto branch=read(pc);
    if (!branch)
    {
        return result;
    }
    const auto transfer=ee_transfer(pc,*branch);
    if (transfer.kind==k::stop)
    {
        return result;
    }
    if (transfer.kind!=k::conditional || !transfer.target ||
        (*branch & 0xffff0000u)==0x10000000u ||
        (*branch & 0xffff0000u)==0x04010000u ||
        (*branch & 0xffff0000u)==0x04110000u)
    {
        result.shape=e::outside_shape;
        return result;
    }
    result.target=transfer.target;
    const auto displacement=sign_extend(*branch & 0xffffu,16u)*4;
    const auto wide_target=static_cast<std::int64_t>(pc)+4+displacement;
    if (wide_target<0 || wide_target>0xffffffffLL)
    {
        return result;
    }
    if (*result.target>pc || pc-*result.target>16u)
    {
        result.shape=e::outside_shape;
        return result;
    }
    result.instruction_count=(pc-*result.target)/4u+2u;
    result.delay_word=read(pc+4u);
    if (!result.delay_word)
    {
        return result;
    }
    const auto delay=ee_transfer(pc+4u,*result.delay_word).kind;
    if (delay==k::stop)
    {
        return result;
    }
    if (delay!=k::linear)
    {
        result.shape=e::outside_shape;
        return result;
    }
    for (auto address=*result.target;address<pc;address+=4u)
    {
        const auto word=read(address);
        if (!word)
        {
            return result;
        }
        const auto kind=ee_transfer(address,*word).kind;
        if (kind==k::stop)
        {
            return result;
        }
        if (kind!=k::linear)
        {
            result.shape=e::outside_shape;
            return result;
        }
    }
    result.shape=*result.delay_word==0u?e::canonical_nop_delay:e::candidate;
    return result;
}
}
