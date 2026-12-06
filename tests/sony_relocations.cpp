#include <ee_reference/sony_relocations.hpp>

#include <array>

namespace elf = ee_reference::elf;

template<std::size_t t_size>
void put(std::array<std::uint8_t, t_size>& bytes, std::size_t offset, std::uint32_t word)
{
    for (unsigned i = 0; i < 4; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(word >> (8u * i));
    }
}

template<typename t_value>
bool failed_with(const std::expected<t_value, elf::e_chain_error>& result, elf::e_chain_error error)
{
    return !result && result.error() == error;
}

static_assert(elf::project_dvp_27_s4(0x8000001fu, 0x20u) == 0x8000003fu);
static_assert(elf::project_dvp_27_s4(0xfffffff5u, 0x10u) == 0x80000005u);

int main()
{
    constexpr auto sony = elf::e_relocation_domain::sony_module;
    constexpr elf::s_relocation first{0x1008u, 250u, 0u, 250u, std::nullopt, sony};
    constexpr elf::s_relocation second{0xdeadbeefu, 251u, 0u, 251u, std::nullopt, sony};
    constexpr auto pair = elf::mhi16_pair(first, second);
    static_assert(pair && pair->addend_raw == 0xdeadbeefu);
    static_assert(!elf::mhi16_pair(second, first));
    auto invalid = second;
    invalid.domain = elf::e_relocation_domain::ordinary_elf;
    if (elf::mhi16_pair(first, invalid))
    {
        return 1;
    }
    std::array<std::uint8_t, 16> bytes{};
    put(bytes, 8, 0x3c01fffeu); // -2 words: 0x1008 -> 0x1000
    put(bytes, 0, 0x3c020001u); // +1 word:  0x1000 -> 0x1004
    put(bytes, 4, 0x3c030000u); // terminator
    const auto chain = elf::inspect_mhi16_chain(*pair, 0x1000u, bytes);
    if (!chain || chain->links.size() != 3 || chain->links[0].step_words != -2 ||
        chain->links[1].address != 0x1000u || chain->links[2].address != 0x1004u)
    {
        return 2;
    }
    if (!failed_with(elf::inspect_mhi16_chain(*pair, 0x1000u, bytes, 2), elf::e_chain_error::entry_limit))
    {
        return 3;
    }
    put(bytes, 4, 0x3c030001u);
    if (!failed_with(elf::inspect_mhi16_chain(*pair, 0x1000u, bytes), elf::e_chain_error::cycle))
    {
        return 4;
    }
    put(bytes, 4, 0x3c037fffu);
    if (!failed_with(elf::inspect_mhi16_chain(*pair, 0x1000u, bytes), elf::e_chain_error::address_outside_range))
    {
        return 5;
    }
    if (!failed_with(elf::inspect_mhi16_chain({0x1001u, 0}, 0x1000u, bytes), elf::e_chain_error::unaligned_address) ||
        !failed_with(elf::inspect_mhi16_chain({0u, 0}, 0u, std::span<const std::uint8_t>(bytes).first(3)),
                     elf::e_chain_error::address_outside_range))
    {
        return 6;
    }
    put(bytes, 0, 0x3c010001u);
    if (!failed_with(elf::inspect_mhi16_chain({0xfffffffcu, 0}, 0xfffffffcu,
            std::span<const std::uint8_t>(bytes).first(4)), elf::e_chain_error::address_outside_range))
    {
        return 7;
    }
    return 0;
}
