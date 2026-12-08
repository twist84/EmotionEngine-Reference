#include <ee_reference/mwo3.hpp>

#include <array>

namespace elf = ee_reference::elf;

template<std::size_t t_size>
constexpr void put(std::array<std::uint8_t,t_size>& bytes,std::size_t offset,std::uint32_t value)
{
    for (unsigned i = 0u; i < 4u; ++i)
    {
        bytes[offset+i] = static_cast<std::uint8_t>(value >> (8u*i));
    }
}

constexpr std::array<std::uint8_t,76> fixture()
{
    std::array<std::uint8_t,76> bytes{};
    bytes[0]='M'; bytes[1]='W'; bytes[2]='o'; bytes[3]='3';
    put(bytes,4u,2u);
    put(bytes,8u,0x1000u);
    put(bytes,12u,8u);
    put(bytes,16u,4u);
    put(bytes,20u,0x40u);
    put(bytes,24u,0x1080u);
    put(bytes,28u,0x1080u);
    bytes[32]=0x80u; bytes[33]='a'; bytes[35]=0xffu;
    bytes[64]=0x12u; bytes[72]=0x34u;
    return bytes;
}

int main()
{
    auto bytes = fixture();
    const auto image = elf::read_mwo3(bytes);
    if (!image || image->header.number != 2u || image->header.load != 0x1000u ||
        image->raw_name.size() != 32u || image->name_bytes().size() != 2u ||
        image->name_bytes()[0] != 0x80u || image->raw_name[3] != 0xffu ||
        image->text.size() != 8u || image->data.size() != 4u ||
        image->text[0] != 0x12u || image->data[0] != 0x34u)
    {
        return 1;
    }
    const auto p = image->placement();
    if (!p.address_space_fits || !p.bss_starts_agree || !p.bss_aligned_128 ||
        !p.bss_after_image || !p.text_word_aligned ||
        p.header.begin != 0x1000u || p.text.begin != 0x1040u ||
        p.data.begin != 0x1048u || p.data.end != 0x104cu || p.bss.end != 0x10c0u)
    {
        return 2;
    }
    for (std::size_t n = 0u; n < bytes.size(); ++n)
    {
        const auto truncated = elf::read_mwo3(std::span(bytes).first(n));
        if (truncated || truncated.error() != (n < 64u ? elf::e_mwo3_error::short_header :
            elf::e_mwo3_error::payload_size))
        {
            return 3;
        }
    }
    bytes[0] = 'X';
    const auto wrong = elf::read_mwo3(bytes);
    if (wrong || wrong.error() != elf::e_mwo3_error::bad_magic)
    {
        return 4;
    }
    bytes = fixture();
    put(bytes,12u,0xffffffffu);
    put(bytes,16u,0xffffffffu);
    const auto overflow_payload = elf::read_mwo3(bytes);
    if (overflow_payload || overflow_payload.error() != elf::e_mwo3_error::payload_size)
    {
        return 5;
    }
    bytes = fixture();
    put(bytes,8u,0xffffffc0u);
    put(bytes,24u,0xfffffff0u);
    put(bytes,28u,0u);
    for (unsigned i = 32u; i < 64u; ++i)
    {
        bytes[i] = 0xffu;
    }
    const auto high = elf::read_mwo3(bytes);
    if (!high || high->name_bytes().size() != 32u || high->header.bss_start_repeat != 0u ||
        high->placement().address_space_fits || high->placement().bss_starts_agree ||
        high->placement().bss_aligned_128 || high->placement().bss_after_image ||
        high->placement().text.begin != 0x100000000ULL)
    {
        return 6;
    }
    bytes = fixture();
    put(bytes,8u,0x1001u);
    put(bytes,24u,0x1040u);
    put(bytes,28u,0x1040u);
    const auto overlap = elf::read_mwo3(bytes);
    if (!overlap || !overlap->placement().address_space_fits ||
        !overlap->placement().bss_starts_agree || overlap->placement().bss_after_image ||
        overlap->placement().text_word_aligned)
    {
        return 7;
    }
    std::array<std::uint8_t,64> empty{};
    empty[0]='M'; empty[1]='W'; empty[2]='o'; empty[3]='3';
    const auto header_only = elf::read_mwo3(empty);
    if (!header_only || !header_only->text.empty() || !header_only->data.empty())
    {
        return 8;
    }
    // The 0x18/0x1c words have competing source interpretations.
    // Preserve them and the declared text/data split, including when the
    // words could delimit a constructor table in a different profile.
    std::array<std::uint8_t,1024> window{};
    window[0]='M'; window[1]='W'; window[2]='o'; window[3]='3';
    put(window,8u,0x1000u);
    put(window,12u,64u);
    put(window,16u,896u);
    put(window,20u,128u);
    window[127]=0x12u;
    window[128]=0x34u;
    window[511]=0x56u;
    const std::array bounds{
        std::array{0x1200u,0x1220u}, std::array{0x1200u,0x1200u},
        std::array{0x1080u,0x10a0u}, std::array{0x1400u,0x1420u},
        std::array{0x1500u,0x1600u}, std::array{0x0ff0u,0x1000u}};
    for (const auto& words : bounds)
    {
        put(window,24u,words[0]);
        put(window,28u,words[1]);
        const auto candidate = elf::read_mwo3(window);
        if (!candidate || candidate->header.bss_start != words[0] ||
            candidate->header.bss_start_repeat != words[1] ||
            candidate->text.size() != 64u || candidate->data.size() != 896u ||
            candidate->text.back() != 0x12u || candidate->data.front() != 0x34u ||
            candidate->data[383] != 0x56u)
        {
            return 9;
        }
        const auto placement = candidate->placement();
        if (placement.text.begin != 0x1040u || placement.text.end != 0x1080u ||
            placement.data.begin != 0x1080u || placement.data.end != 0x1400u ||
            placement.bss_starts_agree != (words[0] == words[1]) ||
            placement.bss_after_image != (words[0] >= 0x1400u))
        {
            return 10;
        }
    }
    return 0;
}
