#include <ee_reference/sony_group_conflicts.hpp>

#include <array>

namespace elf=ee_reference::elf;
using e=elf::e_sony_group_error;

constexpr elf::s_relocation record(std::uint32_t address,std::uint8_t type,
    std::uint32_t symbol=0u)
{
    return {address,(symbol<<8u)|type,symbol,type,{},elf::e_relocation_domain::sony_module};
}

void put(std::span<std::uint8_t> bytes,std::size_t offset,std::uint32_t word)
{
    for (unsigned i=0u;i<4u;++i)
    {
        bytes[offset+i]=static_cast<std::uint8_t>(word>>(8u*i));
    }
}

int main()
{
    std::array<std::uint8_t,32> bytes{};
    put(bytes,0u,0x3c010001u);
    put(bytes,4u,0x3c020000u);
    put(bytes,8u,0x24218000u);
    put(bytes,16u,0x3c03ffffu);
    put(bytes,12u,0x3c040000u);
    put(bytes,20u,0x24638000u);
    const auto original=bytes;
    const std::array entries{record(0x1000u,250u),record(0x8000u,251u),
        record(0x1008u,6u),record(0x1010u,250u,2u),record(0xffff8000u,251u,2u),
        record(0x1014u,6u,2u)};
    const auto inspect=[&](std::span<const elf::s_relocation> stream)
    {
        return elf::observe_sony_group_conflicts(stream,0x1000u,bytes,0x10000u);
    };
    const auto good=inspect(entries);
    if (!good || good->size()!=2u || (*good)[0].high.words.size()!=2u ||
        (*good)[0].high.words[1].after!=0x3c020002u ||
        (*good)[1].high.words[1].address!=0x100cu ||
        (*good)[1].high.words[1].after!=0x3c040001u ||
        (*good)[1].following_low_sites!=std::vector<std::uint32_t>{0x1014u} ||
        bytes!=original)
    {
        return 1;
    }
    const auto check=[&](auto stream,e error,std::size_t index,
        std::optional<std::uint32_t> site={},std::optional<std::size_t> previous={})
    {
        const auto result=inspect(stream);
        return !result && result.error().kind==error && result.error().record==index &&
            result.error().site==site && result.error().previous_record==previous &&
            bytes==original;
    };
    auto changed=entries;
    changed[3].offset=0x1004u;
    if (!check(changed,e::duplicate_site,3u,0x1004u,0u))
    {
        return 2;
    }
    changed=entries;
    changed[5].offset=0x1008u;
    if (!check(changed,e::duplicate_site,5u,0x1008u,2u))
    {
        return 3;
    }
    changed[5].offset=0x100cu;
    if (!check(changed,e::duplicate_site,5u,0x100cu,3u))
    {
        return 4;
    }
    changed=entries;
    changed[2].offset=0x1020u;
    if (!check(changed,e::invalid_low_site,2u,0x1020u))
    {
        return 5;
    }
    changed=entries;
    changed[4].symbol_field=3u;
    if (!check(changed,e::malformed_group,3u) ||
        !check(std::span(entries).first(1u),e::malformed_group,0u) ||
        !check(std::span(entries).subspan(1u),e::unsupported_record,0u))
    {
        return 6;
    }
    changed=entries;
    changed[0].domain=elf::e_relocation_domain::ordinary_elf;
    if (!check(changed,e::unsupported_record,0u))
    {
        return 7;
    }
    const auto limited=elf::observe_sony_group_conflicts(entries,0x1000u,bytes,0u,6u,5u);
    const auto records=elf::observe_sony_group_conflicts(entries,0x1000u,bytes,0u,5u);
    if (limited || limited.error().kind!=e::work_limit ||
        records || records.error().kind!=e::work_limit)
    {
        return 8;
    }
    // All two-group single-link and low-site selections across eight
    // independent words. The independent oracle uses distinct site IDs.
    bytes.fill(0u);
    for (unsigned a=0u;a<8u;++a)
    {
        for (unsigned b=0u;b<8u;++b)
        {
            for (unsigned c=0u;c<8u;++c)
            {
                for (unsigned d=0u;d<8u;++d)
                {
                    const std::array stream{record(0x1000u+4u*a,250u),record(0u,251u),
                        record(0x1000u+4u*b,6u),record(0x1000u+4u*c,250u),
                        record(0u,251u),record(0x1000u+4u*d,6u)};
                    const auto result=inspect(stream);
                    const bool distinct=a!=b && a!=c && a!=d && b!=c && b!=d && c!=d;
                    if (result.has_value()!=distinct ||
                        (!result && result.error().kind!=e::duplicate_site))
                    {
                        return 9;
                    }
                }
            }
        }
    }
    return 0;
}
