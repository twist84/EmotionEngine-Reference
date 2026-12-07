#include <ee_reference/sony_relocations.hpp>
#include <ee_reference/erx.hpp>
#include <ee_reference/erx_provider_policy.hpp>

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
    // Raw ordinal lookup preserves lifecycle/zero words and all
    // same-name providers. No inferred version-compatibility rule.
    auto bind_stub = stub_header;
    bind_stub.raw[5] = 0x12340002u;
    const std::array<std::uint32_t,5> words_a{0x1000u,0x2000u,0u,0x4000u,0x5000u};
    const std::array<std::uint32_t,2> words_b{0x6000u,0x7000u};
    const std::array<elf::s_erx_export_view,4> providers{{
        {1u,0x2000u,"lib",0x43210002u,words_a,stop::sentinel},
        {2u,0x3000u,"lib",0x00000003u,words_b,stop::next_marker},
        {3u,0x4000u,"lib",0x00000002u,words_a,stop::word_limit},
        {4u,0x5000u,"Lib",0x00000002u,words_a,stop::sentinel}}};
    const elf::s_erx_addressed_slot bind_slot{0x1008u,
        elf::observe_erx_stub_slot(0x4du,0x24000002u)};
    using binding = elf::e_erx_binding_status;
    const auto matches = elf::observe_erx_binding_candidates(bind_stub,"lib",bind_slot,providers);
    if (!matches || matches->ordinal != 2u || matches->import_version_raw != 0x12340002u ||
        matches->slot_address != 0x1008u || matches->candidates.size() != 3u)
    {
        return 19;
    }
    const auto& candidates = matches->candidates;
    if (candidates[0].provider_index != 0u || candidates[0].provider != 1u ||
        candidates[0].record_address != 0x2000u || candidates[0].version_raw != 0x43210002u ||
        !candidates[0].low_version_equal || candidates[0].status != binding::observed_word ||
        candidates[0].raw_word != 0u || candidates[1].low_version_equal ||
        candidates[1].status != binding::ordinal_outside_record || candidates[1].raw_word ||
        candidates[2].status != binding::incomplete_record || candidates[2].raw_word != 0u)
    {
        return 20;
    }
    const auto missing = elf::observe_erx_binding_candidates(bind_stub,"missing",bind_slot,providers);
    auto bad_slot = bind_slot;
    bad_slot.address += 4u;
    if (!missing || !missing->candidates.empty() ||
        elf::observe_erx_binding_candidates(bind_stub,"lib",bad_slot,providers) ||
        elf::observe_erx_binding_candidates(bind_stub,"lib",bind_slot,providers,3u))
    {
        return 21;
    }
    bad_slot = bind_slot;
    bad_slot.slot.ordinal = 1u;
    if (elf::observe_erx_binding_candidates(bind_stub,"lib",bad_slot,providers) ||
        elf::observe_erx_binding_candidates(bind_stub,"",bind_slot,providers) ||
        elf::observe_erx_binding_candidates(bind_stub,std::string_view("lib\0",4),bind_slot,providers))
    {
        return 22;
    }
    auto invalid_providers = providers;
    invalid_providers[3].name = {};
    if (elf::observe_erx_binding_candidates(bind_stub,"lib",bind_slot,invalid_providers))
    {
        return 23;
    }
    // Exact 16-bit ordinal boundary and incomplete-prefix evidence.
    const elf::s_erx_addressed_slot last_slot{0x1018u,
        elf::observe_erx_stub_slot(0x4du,0x2400ffffu)};
    const auto last_match = elf::observe_erx_binding_candidates(bind_stub,"lib",last_slot,providers);
    if (!last_match || last_match->ordinal != 65535u ||
        last_match->candidates[0].status != binding::ordinal_outside_record ||
        last_match->candidates[2].status != binding::incomplete_record ||
        last_match->candidates[2].raw_word)
    {
        return 24;
    }
    // Source-observed MHI16 projection walks every signed chain
    // step before exposing any result; it does not alter the bytes.
    put(bytes,8,0x3c01fffeu);
    put(bytes,0,0x3c020001u);
    put(bytes,4,0x3c030000u);
    const auto unmodified = bytes;
    const auto projected = elf::project_mhi16_chain({0x1008u,0x7fffu},
        0x1000u,bytes,1u);
    if (!projected || projected->relocated_addend != 0x8000u ||
        projected->words.size() != 3u || bytes != unmodified ||
        projected->words[0].address != 0x1008u ||
        projected->words[0].before != 0x3c01fffeu ||
        projected->words[0].after != 0x3c010001u ||
        projected->words[1].after != 0x3c020001u ||
        projected->words[2].after != 0x3c030001u)
    {
        return 25;
    }
    const auto wrapped = elf::project_mhi16_chain({0x1008u,0xffff8000u},
        0x1000u,bytes,0x10000u);
    if (!wrapped || wrapped->relocated_addend != 0x8000u ||
        wrapped->words[2].after != 0x3c030001u ||
        !failed_with(elf::project_mhi16_chain({0x1008u,0u},0x1000u,bytes,0u,2u),
            elf::e_chain_error::entry_limit))
    {
        return 26;
    }
    put(bytes,4,0x3c030001u);
    if (!failed_with(elf::project_mhi16_chain({0x1008u,0u},0x1000u,bytes,0u),
            elf::e_chain_error::cycle))
    {
        return 27;
    }
    // Independently reconstruct every signed low-half pattern at
    // representative upper boundaries (including modulo-32-bit carry).
    for (unsigned high : {0u,1u,0x7fffu,0x8000u,0xfffeu,0xffffu})
    {
        for (unsigned low = 0; low <= 0xffffu; ++low)
        {
            const std::uint32_t value = (high << 16u) | low;
            const auto expected = static_cast<std::uint16_t>(high + (low >= 0x8000u ? 1u : 0u));
            if (elf::project_sony_signed_low_hi(value) != expected)
            {
                return 28;
            }
        }
    }
    {
        using policy = elf::e_erx_version_policy;
        using status = elf::e_erx_policy_status;
        const std::array<std::uint64_t, 2> active_both{1u, 3u};
        const std::array<std::uint64_t, 1> active_first{1u};
        const std::array<std::uint64_t, 1> active_second{2u};
        const std::array<std::uint64_t, 1> active_third{3u};
        const std::array<std::uint64_t, 2> duplicate_active{1u, 1u};
        const elf::s_erx_addressed_slot nonzero_slot{0x1008u,
            elf::observe_erx_stub_slot(0x4du, 0x24000001u)};
        const auto ambiguous = elf::observe_erx_provider_policy(bind_stub, "lib",
            nonzero_slot, providers, active_both, policy::exact_low16);
        if (!ambiguous || ambiguous->status != status::ambiguous_records ||
            ambiguous->matching_records != 2u || ambiguous->unique_candidate ||
            ambiguous->binding.candidates.size() != 3u ||
            ambiguous->policy_candidates.size() != 3u ||
            ambiguous->policy_candidates[1].active || ambiguous->policy_candidates[1].version_matches)
        {
            return 29;
        }
        const auto unique = elf::observe_erx_provider_policy(bind_stub, "lib",
            nonzero_slot, providers, active_first, policy::exact_low16);
        const auto exact = elf::observe_erx_provider_policy(bind_stub, "lib",
            nonzero_slot, providers, active_first, policy::exact_raw);
        const auto zero = elf::observe_erx_provider_policy(bind_stub, "lib",
            bind_slot, providers, active_first, policy::ignore);
        const auto absent = elf::observe_erx_provider_policy(bind_stub, "lib",
            bind_slot, providers, active_second, policy::ignore);
        const auto incomplete = elf::observe_erx_provider_policy(bind_stub, "lib",
            nonzero_slot, providers, active_third, policy::ignore);
        if (!unique || unique->status != status::unique_nonzero_word ||
            unique->unique_candidate != 0u || unique->binding.candidates[0].raw_word != 0x2000u ||
            !exact || exact->status != status::no_matching_record || exact->unique_candidate ||
            !zero || zero->status != status::zero_word || zero->unique_candidate ||
            !absent || absent->status != status::missing_ordinal || absent->unique_candidate ||
            !incomplete || incomplete->status != status::incomplete_record || incomplete->unique_candidate)
        {
            return 30;
        }
        auto same_provider = providers;
        same_provider[2].provider = 1u;
        const auto duplicate_records = elf::observe_erx_provider_policy(bind_stub, "lib",
            nonzero_slot, same_provider, active_first, policy::exact_low16);
        if (!duplicate_records || duplicate_records->status != status::ambiguous_records ||
            elf::observe_erx_provider_policy(bind_stub, "lib", bind_slot,
                providers, duplicate_active, policy::ignore) ||
            elf::observe_erx_provider_policy(bind_stub, "lib", bind_slot,
                providers, active_first, static_cast<policy>(99)) ||
            elf::observe_erx_provider_policy(bind_stub, "lib", bind_slot,
                providers, active_first, policy::ignore, 3u))
        {
            return 31;
        }
    }
    return 0;
}
