#include <ee_reference/cop0_tlb_fields.hpp>

#include <array>

namespace ee = ee_reference;
using e = ee::e_spec_tlb_probe;

int main()
{
    // Seven supported raw PageMasks, all G pairs, C modes and low VPN bits.
    constexpr std::array masks{0u, 3u, 15u, 63u, 255u, 1023u, 4095u};
    for (const auto mask : masks)
    {
        const auto raw = mask << 13u;
        for (unsigned g0 = 0; g0 < 2; ++g0)
        {
            for (unsigned g1 = 0; g1 < 2; ++g1)
            {
                for (const auto c0 : {2u, 3u, 7u})
                {
                    for (const auto c1 : {2u, 3u, 7u})
                    {
                        const ee::s_spec_tlb_registers regs{raw, 0x5fffe0abu,
                            0x012345c6u | (c0 << 3u) | g0, 0x02345680u | (c1 << 3u) | g1};
                        const auto entry = ee::specified_tlb_write_fields(regs);
                        if (!entry || entry->mask != mask || entry->entry_hi != (regs.entry_hi & ~raw) ||
                            entry->entry_lo0 != ((regs.entry_lo0 & ~1u) | (g0 & g1)) ||
                            entry->entry_lo1 != ((regs.entry_lo1 & ~1u) | (g0 & g1)))
                        {
                            return 1;
                        }
                        const auto back = ee::specified_tlb_read_fields(*entry);
                        if (!back || back->page_mask != raw || back->entry_hi != entry->entry_hi ||
                            back->entry_lo0 != entry->entry_lo0 || back->entry_lo1 != entry->entry_lo1)
                        {
                            return 2;
                        }
                    }
                }
            }
        }
    }
    for (unsigned mask = 0; mask < 4096u; ++mask)
    {
        bool expected = false;
        for (const auto valid : masks)
        {
            expected = expected || mask == valid;
        }
        if (ee::specified_tlb_write_fields({mask << 13u, 0, 0x17, 0x1f}).has_value() != expected)
        {
            return 3;
        }
    }
    if (ee::specified_tlb_write_fields({1, 0, 0x17, 0x17}) ||
        ee::specified_tlb_write_fields({0, 0x100, 0x17, 0x17}) ||
        ee::specified_tlb_write_fields({0, 0, 0x80000017, 0x17}) ||
        ee::specified_tlb_write_fields({0, 0, 0x17, 0x04000017}) ||
        ee::specified_tlb_write_fields({0, 0, 0x7, 0x17}) ||
        ee::specified_tlb_read_fields({0, 0x80000017, 0x17, 0}))
    {
        return 4;
    }
    std::array<ee::s_spec_tlb_entry, 48> table{};
    for (unsigned i = 0; i < table.size(); ++i)
    {
        table[i] = {0xe0000000u + i * 0x2000u, 0, 0, 0};
    }
    const auto miss = ee::specified_tlb_probe(table, 0x40000042u);
    if (miss.kind != e::miss || miss.index_value != 0x80000000u || miss.index_known_mask != 0xffffffc0u)
    {
        return 5;
    }
    for (unsigned i = 0; i < table.size(); ++i)
    {
        const auto hit = ee::specified_tlb_probe(table, 0xe0000000u + i * 0x2000u);
        if (hit.kind != e::hit || hit.index_value != i || hit.index_known_mask != 0xffffffffu)
        {
            return 6;
        }
    }
    table[47] = {0x40002042u, 0x1du, 0x1cu, 3u}; // invalid halves; only one G set
    if (ee::specified_tlb_probe(table, 0x40006042u).index_value != 47u ||
        ee::specified_tlb_probe(table, 0x40006043u).kind != e::miss ||
        ee::specified_tlb_probe(table, 0x40008042u).kind != e::miss)
    {
        return 7;
    }
    table[47].entry_lo1 |= 1u;
    if (ee::specified_tlb_probe(table, 0x40006043u).index_value != 47u)
    {
        return 8;
    }
    table[0] = {0x40006043u, 0, 0, 0};
    const auto ambiguous = ee::specified_tlb_probe(table, 0x40006043u);
    if (ambiguous.kind != e::multiple || ambiguous.index_known_mask != 0u)
    {
        return 9;
    }
    table[1].mask = 1u;
    if (ee::specified_tlb_probe(table, 0x40006043u).kind != e::unspecified)
    {
        return 10;
    }
    table[1].mask = 0;
    table[1].entry_lo0 = 0x80000007u;
    if (ee::specified_tlb_probe(table, 0x40006043u).kind != e::unspecified ||
        ee::specified_tlb_probe(std::span(table).first(47), 0).kind != e::unspecified)
    {
        return 11;
    }
    using c = ee::e_spec_constraint;
    using s = ee::e_spec_tlb_successor;
    using p = ee::e_spec_tlb_placement;
    constexpr std::array successors{s::unknown, s::sync_p, s::eret, s::memory_access, s::other};
    constexpr std::array placements{p::unknown, p::unmapped, p::global_mapped, p::non_global_mapped};
    constexpr std::array words{0x42000008u, 0x42000001u, 0x42000002u, 0x42000006u, 0x42000009u};
    constexpr std::array expected_successors{
        std::array{c::no_observation, c::matches, c::matches, c::outside, c::matches},
        std::array{c::no_observation, c::matches, c::matches, c::outside, c::outside},
        std::array{c::no_observation, c::matches, c::matches, c::no_observation, c::no_observation},
        std::array{c::no_observation, c::matches, c::matches, c::no_observation, c::no_observation},
        std::array{c::no_observation, c::no_observation, c::no_observation, c::no_observation, c::no_observation}};
    constexpr std::array expected_placements{c::no_observation, c::matches, c::matches, c::outside};
    for (std::size_t i = 0; i < words.size(); ++i)
    {
        for (std::size_t j = 0; j < successors.size(); ++j)
        {
            for (std::size_t k = 0; k < placements.size(); ++k)
            {
                const auto sequence = ee::specified_tlb_sequence(words[i], successors[j], placements[k]);
                const auto expected_placement = i == 0 || i == 4 ? c::no_observation : expected_placements[k];
                if (sequence.successor != expected_successors[i][j] || sequence.placement != expected_placement)
                {
                    return 12;
                }
            }
        }
    }
    return 0;
}
