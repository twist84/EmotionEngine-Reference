#include <ee_reference/sony_relocations.hpp>
#include <ee_reference/erx.hpp>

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
    std::array<std::uint8_t, 72> erx{};
    put(erx, 0, 0x4c785265u); // eRxL
    put(erx, 4, 0x01004269u); // iB plus two unknown bytes
    put(erx, 16, 0x12345678u);
    put(erx, 20, 0xabcd0102u);
    put(erx, 32, 0u);
    put(erx, 36, 0x2000u);
    put(erx, 40, 0xffffffffu);
    const auto library = elf::observe_erx_library_words(erx);
    using stop = elf::e_erx_library_stop;
    if (!library || library->header.name_address() != 0x12345678u ||
        library->header.version_raw() != 0xabcd0102u ||
        library->header.version_candidate() != 0x0102u ||
        library->header.raw[1] != 0x01004269u ||
        library->words != std::vector<std::uint32_t>{0u, 0x2000u} ||
        library->stop != stop::sentinel || library->next_offset != 44u)
    {
        return 8;
    }
    const auto limited = elf::observe_erx_library_words(erx, 1);
    const auto short_record = elf::observe_erx_library_words(std::span(erx).first(39));
    const auto range_end = elf::observe_erx_library_words(std::span(erx).first(40));
    if (!limited || limited->stop != stop::word_limit || limited->next_offset != 36u ||
        !short_record || short_record->stop != stop::truncated ||
        !range_end || range_end->stop != stop::range_end ||
        elf::observe_erx_record_header(std::span(erx).first(31)))
    {
        return 9;
    }
    put(erx, 36, 0x4c785265u);
    put(erx, 40, 0x00004269u);
    const auto next = elf::observe_erx_library_words(erx);
    if (!next || next->stop != stop::next_marker || next->next_offset != 36u ||
        next->words.size() != 1u)
    {
        return 10;
    }
    put(erx, 0, 0x73587245u); // ErXs
    put(erx, 4, 0x00427554u); // TuB NUL
    put(erx, 24, 0x1004u);
    put(erx, 28, 0x1014u);
    const auto header = elf::observe_erx_record_header(erx);
    const auto range = header ? elf::observe_erx_stub_range(*header) : std::nullopt;
    if (!range || range->begin != 0x1004u || range->end != 0x1014u ||
        range->slot_count != 2u || elf::observe_erx_library_words(erx))
    {
        return 11;
    }
    put(erx, 28, 0x1000u);
    if (elf::observe_erx_stub_range(*elf::observe_erx_record_header(erx)))
    {
        return 12;
    }
    using slot = elf::e_erx_stub_slot;
    for (unsigned ordinal = 0; ordinal <= 65535u; ++ordinal)
    {
        const auto result = elf::observe_erx_stub_slot(0x4du, 0x24000000u | ordinal);
        if (result.kind != slot::ordinal_candidate || !result.ordinal || *result.ordinal != ordinal)
        {
            return 13;
        }
    }
    if (elf::observe_erx_stub_slot(0, 0).kind != slot::padding ||
        elf::observe_erx_stub_slot(0x4du, 0x24200000u).kind != slot::unknown ||
        elf::observe_erx_stub_slot(0x4du, 0x24010000u).kind != slot::unknown ||
        elf::observe_erx_stub_slot(0x03e00008u, 0x24000001u).ordinal)
    {
        return 14;
    }
    std::array<std::uint8_t, 40> window{};
    window[0] = 0x80u;
    window[1] = 'A';
    put(window, 8, 0x4du);
    put(window, 12, 0x24000007u);
    put(window, 24, 0x03e00008u);
    put(window, 28, 0x24000009u);
    auto stub_header = *header;
    stub_header.raw[4] = 0x1000u;
    stub_header.raw[6] = 0x1008u;
    stub_header.raw[7] = 0x1020u;
    const elf::s_erx_address_window source_window{0x1000u, window};
    const auto name = elf::observe_erx_name(stub_header, source_window);
    const auto slots = elf::observe_erx_stub_slots(stub_header, source_window);
    if (!name || name->size() != 2u ||
        static_cast<unsigned char>((*name)[0]) != 0x80u || (*name)[1] != 'A' ||
        !slots || slots->size() != 3u ||
        (*slots)[0].address != 0x1008u || (*slots)[0].slot.ordinal != 7u ||
        (*slots)[1].slot.kind != slot::padding ||
        (*slots)[2].slot.kind != slot::unknown)
    {
        return 15;
    }
    if (elf::observe_erx_name(stub_header, source_window, 2u) ||
        elf::observe_erx_stub_slots(stub_header, source_window, 2u) ||
        elf::observe_erx_stub_slots(stub_header, {0x1000u, std::span(window).first(31)}) ||
        elf::erx_window_bytes({0xfffffff0u, window}, 0xfffffff0u, 4) ||
        elf::erx_window_bytes(source_window, 0xfffu, 1) ||
        elf::erx_window_bytes(source_window, 0x1000u, 0x100000000ULL))
    {
        return 16;
    }
    constexpr elf::s_relocation lo{0x1004u, 6u, 0u, 6u, std::nullopt, sony};
    constexpr elf::s_relocation other_symbol{0x100cu, 0x106u, 1u, 6u, std::nullopt, sony};
    const std::array stream{first, second, lo, lo, other_symbol, lo, first, second};
    const auto group = elf::observe_erx_mhi16_group(stream, 0);
    const auto last = elf::observe_erx_mhi16_group(stream, 6);
    if (!group || group->pair.addend_raw != 0xdeadbeefu || group->following_lo16_count != 2u ||
        !last || last->following_lo16_count != 0u ||
        elf::observe_erx_mhi16_group(stream, 1) || elf::observe_erx_mhi16_group(stream, 7) ||
        elf::observe_erx_mhi16_group(stream, stream.size()))
    {
        return 17;
    }
    auto bad_stream = stream;
    bad_stream[1].symbol_field = 1u;
    if (elf::observe_erx_mhi16_group(bad_stream, 0))
    {
        return 18;
    }
    return 0;
}
