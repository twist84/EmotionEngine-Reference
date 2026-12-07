#include <ee_reference/short_loop_observations.hpp>

#include <array>

namespace a=ee_reference::analysis;
using e=a::e_short_loop_shape;

int main()
{
    constexpr std::uint32_t start=0x1000u;
    constexpr std::uint32_t add=0x25080001u; // addiu r8,r8,1
    std::array<std::optional<std::uint32_t>,7> words{};
    const auto read=[&](std::uint32_t pc)->std::optional<std::uint32_t>
    {
        if (pc<start || (pc-start)%4u!=0u || (pc-start)/4u>=words.size())
        {
            return {};
        }
        return words[(pc-start)/4u];
    };
    for (unsigned count=2u;count<=7u;++count)
    {
        words.fill(add);
        const auto branch_index=count-2u;
        const auto pc=start+4u*branch_index;
        words[branch_index]=0x15000000u | ((0u-(branch_index+1u)) & 0xffffu);
        const auto result=a::observe_short_loop(pc,read);
        if (result.shape!=(count<=6u?e::candidate:e::outside_shape) ||
            result.target!=start || (count<=6u && result.instruction_count!=count))
        {
            return 1;
        }
        words[branch_index+1u]=0u;
        if (a::observe_short_loop(pc,read).shape!=(count<=6u?e::canonical_nop_delay:e::outside_shape))
        {
            return 2;
        }
    }
    words.fill(add);
    words[4]=0x1500fffbu;
    words[2]=0x08000400u; // inner direct jump
    if (a::observe_short_loop(start+16u,read).shape!=e::outside_shape)
    {
        return 3;
    }
    words[2].reset();
    if (a::observe_short_loop(start+16u,read).shape!=e::unresolved)
    {
        return 4;
    }
    words[2]=0x0000000cu; // SYSCALL: known non-linear exception boundary
    if (a::observe_short_loop(start+16u,read).shape!=e::unresolved)
    {
        return 5;
    }
    words[2]=add;
    words[5].reset();
    if (a::observe_short_loop(start+16u,read).shape!=e::unresolved)
    {
        return 6;
    }
    words[5]=0x03e00008u; // JR RA in delay slot
    if (a::observe_short_loop(start+16u,read).shape!=e::outside_shape)
    {
        return 7;
    }
    words[5]=add;
    for (const auto branch : std::array{0x1000fffbu,0x0401fffbu,0x0411fffbu,0x15000001u})
    {
        words[4]=branch;
        if (a::observe_short_loop(start+16u,read).shape!=e::outside_shape)
        {
            return 8;
        }
    }
    const auto wrap=[](std::uint32_t pc)->std::optional<std::uint32_t>
    {
        return pc==0u?0x1500fffeu:add;
    };
    if (a::observe_short_loop(0u,wrap).shape!=e::unresolved ||
        a::observe_short_loop(0xfffffffcu,wrap).shape!=e::unresolved ||
        a::observe_short_loop(start+1u,read).shape!=e::unresolved)
    {
        return 9;
    }
    return 0;
}
