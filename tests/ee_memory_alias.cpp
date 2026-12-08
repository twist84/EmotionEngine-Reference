#include <ee_reference/ee_memory_alias.hpp>
#include <ee_reference/ee_memory_effect.hpp>
#include <ee_reference/cop_memory_effect.hpp>

namespace a = ee_reference::analysis;
namespace ee = ee_reference;
using k = a::e_ee_alias_kind;
using s = a::e_ee_alias_storage;

// Independent byte-coordinate oracle, not a memory or exception simulator.
static bool test_memory_effects()
{
    struct s_case
    {
        unsigned opcode, width;
        bool store, sign;
        int merge; // -1 left, +1 right, 0 ordinary
    };
    constexpr s_case cases[]{
        {32,1,false,true,0},{36,1,false,false,0},{33,2,false,true,0},{37,2,false,false,0},
        {35,4,false,true,0},{39,4,false,false,0},{55,8,false,false,0},{30,16,false,false,0},
        {34,4,false,true,-1},{38,4,false,true,1},{26,8,false,false,-1},{27,8,false,false,1},
        {40,1,true,false,0},{41,2,true,false,0},{43,4,true,false,0},{63,8,true,false,0},
        {31,16,true,false,0},{42,4,true,false,-1},{46,4,true,false,1},
        {44,8,true,false,-1},{45,8,true,false,1}};
    for (const auto& c : cases)
    {
        for (unsigned offset = 0u; offset < 16u; ++offset)
        {
            for (unsigned reg : {0u, 2u})
            {
                for (unsigned sample = 0u; sample < 4u; ++sample)
                {
                    const auto word = (c.opcode << 26u) | (1u << 21u) | (reg << 16u) | 0xfff0u;
                    const auto base = 0x20u + offset;
                    std::array<std::uint8_t,16> mem{}, old{}, expected{}, store{};
                    ee::s_integer_gpr input{};
                    for (unsigned i = 0u; i < 16u; ++i)
                    {
                        mem[i] = static_cast<std::uint8_t>(i * 7u + sample * 64u);
                        old[i] = static_cast<std::uint8_t>(255u - i * 11u - sample);
                        input[i / 8u] |= std::uint64_t{old[i]} << ((i % 8u) * 8u);
                    }
                    const auto result = ee::specified_integer_memory_effect(word, base, input, mem);
                    if (c.merge == 0 && c.width != 16u && offset % c.width != 0u)
                    {
                        if (result || result.error() != ee::e_integer_memory_error::alignment)
                        {
                            return false;
                        }
                        continue;
                    }
                    const unsigned at = c.width == 16u ? 0u : offset;
                    if (!result || result->address.effective != 0x10u + offset ||
                        result->address.translation_address != 0x10u + at || result->window_base != 0x10u ||
                        result->store != c.store || result->destination.has_value() != (!c.store && reg != 0u))
                    {
                        return false;
                    }
                    expected = old;
                    unsigned memory_mask = 0u, register_mask = 0u;
                    for (unsigned i = 0u; i < c.width; ++i)
                    {
                        const int m = static_cast<int>(at + i) -
                            (c.merge == -1 ? static_cast<int>(c.width - 1u) : 0);
                        if (m < 0 || m >= 16 || static_cast<unsigned>(m) / c.width != at / c.width)
                        {
                            continue;
                        }
                        const auto index = static_cast<unsigned>(m);
                        memory_mask |= 1u << index;
                        register_mask |= 1u << i;
                        if (c.store)
                        {
                            store[index] = reg == 0u ? 0u : old[i];
                        }
                        else
                        {
                            expected[i] = mem[index];
                        }
                    }
                    if (!c.store && c.width < 8u &&
                        (c.merge == 0 || (register_mask & (1u << (c.width - 1u))) != 0u))
                    {
                        const auto fill = c.sign && expected[c.width - 1u] >= 128u ? 255u : 0u;
                        for (unsigned i = c.width; i < 8u; ++i)
                        {
                            expected[i] = static_cast<std::uint8_t>(fill);
                            register_mask |= 1u << i;
                        }
                    }
                    ee::s_integer_gpr value{};
                    for (unsigned i = 0u; i < 16u; ++i)
                    {
                        value[i / 8u] |= std::uint64_t{expected[i]} << ((i % 8u) * 8u);
                    }
                    if (result->memory_mask != memory_mask || result->store_bytes != store ||
                        result->gpr_write_mask != (!c.store && reg != 0u ? register_mask : 0u) ||
                        result->gpr_store_source_mask != (c.store && reg != 0u ? register_mask : 0u) ||
                        (result->destination && *result->destination != value))
                    {
                        return false;
                    }
                }
            }
        }
    }
    // Poison the base snapshot for GPR0, and preserve wrapping address semantics.
    const std::array<std::uint8_t,16> bytes{};
    const auto wrap = ee::specified_integer_memory_effect(0x9002ffffu, 123u, {}, bytes);
    const auto quad = ee::specified_integer_memory_effect(0x7802ffffu, 123u, {}, bytes);
    return wrap && wrap->address.effective == 0xffffffffu && wrap->window_base == 0xfffffff0u &&
        wrap->memory_mask == 0x8000u && quad && quad->address.translation_address == 0xfffffff0u &&
        quad->memory_mask == 0xffffu &&
        !ee::specified_integer_memory_effect(0xcc000000u, 0u, {}, bytes) &&
        !ee::specified_integer_memory_effect(0xc4000000u, 0u, {}, bytes);
}

int main()
{
    a::s_ee_alias_context context{0u,3u,7u,{},true,0x02000000u};
    const auto direct=a::observe_ee_memory_alias(context,{0x80000100u,16u,true},
        {0xa000010cu,8u,false});
    if (direct.kind!=k::read_after_write || direct.earlier_mask!=0xf000u ||
        direct.later_mask!=0x000fu || direct.earlier[0].offset!=0x100u ||
        direct.earlier[0].translation->cache_mode!=3u ||
        direct.later[0].translation->cache_mode!=2u)
    {
        return 1;
    }

    // Distinct virtual page pairs alias one physical page. The first
    // pair's odd half is deliberately noncontiguous in physical RAM.
    constexpr std::array entries{
        ee::s_spec_tlb_entry{0x00004007u,0x0000005eu,0x0000011eu,0u},
        ee::s_spec_tlb_entry{0x00008007u,0x0000005eu,0x0000015eu,0u},
        ee::s_spec_tlb_entry{0x70000007u,0x80000006u,0x00000006u,0u}};
    context.entries=entries;
    const auto mapped=a::observe_ee_memory_alias(context,{0x4ffcu,8u,true},
        {0x80001000u,4u,false});
    const auto odd=a::observe_ee_memory_alias(context,{0x4ffcu,8u,true},
        {0xa0004000u,4u,false});
    const auto synonym=a::observe_ee_memory_alias(context,{0x4004u,4u,false},
        {0x8004u,4u,true});
    if (mapped.kind!=k::disjoint || odd.kind!=k::read_after_write ||
        odd.earlier_mask!=0xf0u || odd.later_mask!=0xfu ||
        odd.earlier[3].offset!=0x1fffu || odd.earlier[4].offset!=0x4000u ||
        synonym.kind!=k::write_after_read || synonym.earlier_mask!=0xfu)
    {
        return 2;
    }
    const auto scratch=a::observe_ee_memory_alias(context,{0x70000000u,4u,true},
        {0xa0000000u,4u,true});
    const auto same_scratch=a::observe_ee_memory_alias(context,{0x70000000u,8u,true},
        {0x70000004u,4u,true});
    if (scratch.kind!=k::disjoint || scratch.earlier[0].storage!=s::scratchpad ||
        scratch.later[0].storage!=s::ram || scratch.earlier[0].offset!=0u ||
        same_scratch.kind!=k::write_after_write || same_scratch.earlier_mask!=0xf0u)
    {
        return 3;
    }
    auto changed=entries;
    changed[0].entry_lo1&=~4u;
    context.entries=changed;
    const auto fault=a::observe_ee_memory_alias(context,{0x4ffcu,8u,true},
        {0xa0004000u,4u,false});
    if (fault.kind!=k::unresolved || fault.earlier_mask ||
        fault.earlier[3].offset!=0x1fffu ||
        fault.earlier[4].translation->kind!=ee::e_spec_translation::modified)
    {
        return 4;
    }
    context.entries=entries;
    context.complete_tlb=false;
    const auto incomplete=a::observe_ee_memory_alias(context,{0x4000u,4u,false},
        {0xa0001000u,4u,true});
    const auto mmio=a::observe_ee_memory_alias(context,{0xb0000000u,4u,false},
        {0xb0000000u,4u,true});
    const auto unknown=a::observe_ee_memory_alias(context,{{},4u,false},
        {0xa0001000u,4u,true});
    if (incomplete.kind!=k::unresolved || incomplete.earlier[0].translation ||
        mmio.kind!=k::unresolved || mmio.earlier_mask ||
        mmio.earlier[0].translation->physical!=0x10000000u ||
        unknown.kind!=k::unresolved || unknown.later[0].offset!=0x1000u)
    {
        return 5;
    }
    if (a::observe_ee_memory_alias(context,{0xffffffffu,2u,false},{0u,1u,false}).kind!=k::invalid ||
        a::observe_ee_memory_alias(context,{0u,0u,false},{0u,1u,false}).kind!=k::invalid ||
        a::observe_ee_memory_alias(context,{0u,17u,false},{0u,1u,false}).kind!=k::invalid)
    {
        return 6;
    }

    // Independent set-membership oracle over all offsets/widths in a
    // small direct-mapped region, with both read/write orientations.
    for (unsigned x=0u;x<8u;++x)
    {
        for (unsigned y=0u;y<8u;++y)
        {
            for (unsigned n=1u;n<=16u;++n)
            {
                for (unsigned m=1u;m<=16u;++m)
                {
                    unsigned am=0u,bm=0u;
                    for (unsigned p=x;p<x+n;++p)
                    {
                        if (p>=y && p<y+m)
                        {
                            am|=1u<<(p-x);
                            bm|=1u<<(p-y);
                        }
                    }
                    for (unsigned mode=0u;mode<4u;++mode)
                    {
                        const auto result=a::observe_ee_memory_alias(context,
                            {0x80000000u+x,n,(mode&1u)!=0u},
                            {0xa0000000u+y,m,(mode&2u)!=0u});
                        constexpr std::array overlap{k::read_only_overlap,k::read_after_write,
                            k::write_after_read,k::write_after_write};
                        if (result.kind!=(am==0u?k::disjoint:overlap[mode]) ||
                            result.earlier_mask!=am || result.later_mask!=bm)
                        {
                            return 7;
                        }
                    }
                }
            }
        }
    }
    // Independent byte-coordinate oracle: both banks, every register,
    // all window offsets and four raw payloads, including non-float bits.
    for (const auto opcode : {49u,57u,54u,62u})
    {
        const bool vector = opcode == 54u || opcode == 62u;
        const bool store = opcode == 57u || opcode == 62u;
        const auto width = vector ? 16u : 4u;
        for (unsigned reg = 0u; reg < 32u; ++reg)
        {
            for (unsigned offset = 0u; offset < 16u; ++offset)
            {
                for (unsigned sample = 0u; sample < 4u; ++sample)
                {
                    std::array<std::uint8_t,16> bytes{}, expected_store{};
                    const ee::s_vu_vector source{0x80000000u + sample,0x7fc00001u,
                        0x01234567u,0xfedcba98u};
                    for (unsigned i = 0u; i < bytes.size(); ++i)
                    {
                        bytes[i] = static_cast<std::uint8_t>(i * 17u + sample * 47u);
                    }
                    const auto word = (opcode << 26u) | (1u << 21u) | (reg << 16u) | 0xfff0u;
                    const auto effect = ee::specified_coprocessor_memory_effect(word,0x20u + offset,source,bytes);
                    if (offset % width != 0u)
                    {
                        if (effect || effect.error() != ee::e_cop_memory_error::alignment)
                        {
                            return 9;
                        }
                        continue;
                    }
                    const ee::s_vu_vector expected_source = vector && reg == 0u ?
                        ee::s_vu_vector{0u,0u,0u,0x3f800000u} : source;
                    ee::s_vu_vector expected_value{};
                    for (unsigned lane = 0u; lane < width / 4u; ++lane)
                    {
                        const auto m = offset + lane * 4u;
                        expected_value[lane] = std::uint32_t{bytes[m]} + 256u * bytes[m+1u] +
                            65536u * bytes[m+2u] + 16777216u * bytes[m+3u];
                        if (store)
                        {
                            for (unsigned i = 0u; i < 4u; ++i)
                            {
                                expected_store[m+i] = static_cast<std::uint8_t>(expected_source[lane] >> (i*8u));
                            }
                        }
                    }
                    const auto mask = ((1u << width) - 1u) << offset;
                    if (!effect || effect->address.effective != 0x10u + offset ||
                        effect->address.translation_address != effect->address.effective ||
                        effect->window_base != 0x10u || effect->bank != (vector ?
                            ee::e_cop_memory_bank::vu0_vf : ee::e_cop_memory_bank::fpr) ||
                        effect->reg != reg || effect->width_bytes != width || effect->store != store ||
                        effect->memory_mask != mask || effect->store_bytes != expected_store ||
                        effect->destination.has_value() != (!store && (!vector || reg != 0u)) ||
                        (effect->destination && *effect->destination != expected_value))
                    {
                        return 10;
                    }
                }
            }
        }
    }
    constexpr std::array<std::uint8_t,16> memory{};
    const auto wrap = ee::specified_coprocessor_memory_effect(0xc400fffcu,0x12345678u,{},memory);
    const auto bad_quad = ee::specified_coprocessor_memory_effect(0xd800ffffu,0x12345678u,{},memory);
    if (!wrap || wrap->address.effective != 0xfffffffcu || wrap->memory_mask != 0xf000u ||
        !wrap->destination || bad_quad || bad_quad.error() != ee::e_cop_memory_error::alignment ||
        ee::specified_coprocessor_memory_effect(0x78000000u,0u,{},memory))
    {
        return 11;
    }
    return test_memory_effects() ? 0 : 8;
}
