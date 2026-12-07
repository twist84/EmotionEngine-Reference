#include <ee_reference/primary_gif_constraints.hpp>

namespace d = ee_reference::devices;

int main()
{
    using reg = d::e_specified_gif_register;
    constexpr unsigned offsets[] = {0u,16u,32u,64u,80u,96u,112u,128u,144u,160u};
    for (unsigned index = 0u; index < 11u; ++index)
    {
        const auto entry = d::specified_gif_register(static_cast<reg>(index));
        if (entry.has_value() != (index < 10u))
        {
            return 1;
        }
        if (!entry)
        {
            continue;
        }
        if (entry->address != 0x10003000u + offsets[index] || entry->printed_page != 162u + index ||
            entry->requires_pause != (index >= 3u))
        {
            return 2;
        }
        for (bool write : {false,true})
        {
            for (const auto paused : {std::optional<bool>{},std::optional<bool>{false},std::optional<bool>{true}})
            {
                const auto expected = write != (index < 2u) ? std::optional<bool>{false} :
                    index >= 3u ? paused : std::optional<bool>{true};
                if (d::specified_gif_register_access(*entry,write,paused) != expected)
                {
                    return 3;
                }
            }
        }
    }
    for (unsigned fifo = 0u; fifo < 32u; ++fifo)
    {
        for (unsigned bits = 0u; bits < 4096u; ++bits)
        {
            const auto word = (bits & 15u) | ((bits & 0xff0u) << 1u);
            const auto status = d::specified_gif_status(word | (fifo << 24u) | 0xe0ffe010u);
            if (status.fifo_qwords != fifo || status.fifo_count_documented != (fifo <= 16u) ||
                status.outside_fields != 0xe0ffe010u ||
                status.active_path != ((word >> 10u) & 3u) ||
                status.gs_to_ee != ((word & 4096u) != 0u) ||
                status.register_mask != ((word & 1u) != 0u) ||
                status.vif_mask != ((word & 2u) != 0u))
            {
                return 4;
            }
        }
    }
    for (unsigned bits = 0u; bits < 32u; ++bits)
    {
        const bool initial_reg = (bits & 1u) != 0u;
        const bool initial_vif = (bits & 2u) != 0u;
        const bool set = (bits & 4u) != 0u;
        const bool active = (bits & 8u) != 0u;
        const bool vif_set = (bits & 16u) != 0u;
        const auto masked = d::specified_gif_register_mask({initial_reg,initial_vif,false},set,active);
        const auto changed = d::specified_gif_vif_mask(masked,vif_set);
        const auto ended = d::specified_gif_transmission_end(changed);
        if (masked.register_mask != (set && (initial_reg || !active)) ||
            masked.register_set_pending != (set && active && !initial_reg) ||
            masked.vif_mask != initial_vif || changed.vif_mask != vif_set ||
            changed.register_mask != masked.register_mask ||
            ended.register_mask != set || ended.register_set_pending ||
            d::specified_gif_path3_masked(ended) != (set || vif_set))
        {
            return 5;
        }
    }
    using boundary = d::e_specified_gif_boundary;
    using p2 = d::e_specified_gif_path2_request;
    for (unsigned bits = 0u; bits < 64u; ++bits)
    {
        for (unsigned selector = 0u; selector < 3u; ++selector)
        {
            const bool p1 = (bits & 1u) != 0u;
            const bool p3 = (bits & 2u) != 0u;
            const bool m3r = (bits & 4u) != 0u;
            const bool m3p = (bits & 8u) != 0u;
            const bool pause = (bits & 16u) != 0u;
            const bool imt = (bits & 32u) != 0u;
            const d::s_specified_gif_requests requests{p1,p3,static_cast<p2>(selector)};
            const d::s_specified_gif_masks masks{m3r,m3p,false};
            const auto packet = d::specified_gif_boundary_priority(boundary::packet_end,requests,masks,pause,imt);
            const auto slice = d::specified_gif_boundary_priority(boundary::image_slice_end,requests,masks,pause,imt);
            if (packet != (pause ? std::nullopt : std::optional<unsigned>{
                    p1 ? 1u : selector != 0u ? 2u : p3 && !m3r && !m3p ? 3u : 0u}) ||
                slice != (pause || !imt ? std::nullopt : std::optional<unsigned>{
                    p1 ? 1u : selector == 1u ? 2u : 3u}))
            {
                return 6;
            }
        }
    }
    using kick = d::e_specified_xgkick_disposition;
    for (unsigned path = 0u; path < 5u; ++path)
    {
        for (bool queued : {false,true})
        {
            const auto result = d::specified_gif_xgkick(path,queued);
            if (result != (path > 3u ? std::nullopt : std::optional<kick>{
                queued || path == 1u ? kick::stall : path == 0u ? kick::immediate_candidate : kick::queued_candidate}))
            {
                return 7;
            }
        }
    }
    for (unsigned loops = 0u; loops < 32768u; ++loops)
    {
        for (unsigned nreg = 0u; nreg < 16u; ++nreg)
        {
            for (unsigned format = 0u; format < 4u; ++format)
            {
                const auto raw = ee_reference::s_u128{std::uint64_t{loops} | 0x400000008000ull |
                    (std::uint64_t{format} << 58u) | (std::uint64_t{nreg} << 60u),0u};
                const auto tag = d::specified_gif_tag(raw);
                const unsigned count = loops * (nreg == 0u ? 16u : nreg);
                const auto peer = d::gif_payload_qwords(d::decode_gif(raw));
                if (tag.payload_qwords != peer || tag.logical_items != (format < 2u ? count : loops * 2u) ||
                    tag.disabled_format != (format == 3u) || !tag.packet_end ||
                    tag.emit_prim != (format == 0u && loops != 0u) ||
                    tag.reglist_padding != (format == 1u && count % 2u != 0u) ||
                    tag.outside_low_fields != 0u)
                {
                    return 8;
                }
            }
        }
    }
    using kind = d::e_specified_gif_descriptor_kind;
    for (unsigned format = 0u; format < 4u; ++format)
    {
        for (unsigned descriptor = 0u; descriptor < 17u; ++descriptor)
        {
            const auto entry = d::specified_gif_descriptor(format,descriptor);
            if (entry.has_value() != (format < 2u && descriptor < 16u))
            {
                return 9;
            }
            if (!entry)
            {
                continue;
            }
            const auto expected = descriptor == 11u ? kind::unspecified :
                descriptor == 15u || (format == 1u && descriptor == 14u) ? kind::no_output :
                descriptor == 14u ? kind::packed_address :
                format == 0u && (descriptor == 4u || descriptor == 5u) ? kind::packed_adc : kind::direct;
            if (entry->kind != expected ||
                entry->address != (expected == kind::direct ? std::optional<unsigned>{descriptor} : std::nullopt))
            {
                return 10;
            }
        }
    }
    // Independent bit-routing oracle. Source bit positions are absolute
    // within the input qword; Q is checked in a separate sequence.
    for (unsigned desc = 0u; desc < 16u; ++desc)
    {
        for (unsigned bit = 0u; bit < 128u; ++bit)
        {
            const ee_reference::s_u128 raw{bit < 64u ? 1ull << bit : 0ull,
                bit >= 64u ? 1ull << (bit - 64u) : 0ull};
            const auto packed = d::specified_gif_packed(desc,raw,{{0u}});
            if (!packed)
            {
                return 11;
            }
            std::optional<unsigned> output;
            switch (desc)
            {
            case 0u:
                if (bit < 11u) { output = bit; }
                break;
            case 1u:
                if (bit % 32u < 8u) { output = bit / 32u * 8u + bit % 32u; }
                break;
            case 3u:
                if (bit < 14u) { output = bit; }
                if (bit >= 32u && bit < 46u) { output = bit - 16u; }
                break;
            case 4u:
            case 5u:
                if (bit < 16u) { output = bit; }
                if (bit >= 32u && bit < 48u) { output = bit - 16u; }
                if (desc == 4u && bit >= 68u && bit < 92u) { output = bit - 36u; }
                if (desc == 4u && bit >= 100u && bit < 108u) { output = bit - 44u; }
                if (desc == 5u && bit >= 64u && bit < 96u) { output = bit - 32u; }
                break;
            case 10u:
                if (bit >= 100u && bit < 108u) { output = bit - 44u; }
                break;
            case 11u:
            case 15u:
                break;
            default:
                if (bit < 64u) { output = bit; }
                break;
            }
            const auto expected_data = output ? 1ull << *output : 0ull;
            if (packed->data != expected_data ||
                (packed->data & ~packed->known_fields) != 0u)
            {
                return 12;
            }
            if (desc == 4u || desc == 5u)
            {
                if (packed->address != desc + (bit == 111u ? 8u : 0u) ||
                    packed->drawing_kick != (bit != 111u))
                {
                    return 13;
                }
            }
            if (desc == 14u && packed->address != (bit >= 64u && bit < 72u ? 1u << (bit - 64u) : 0u))
            {
                return 14;
            }
            const auto expected_q = desc == 2u && bit >= 64u && bit < 96u ?
                1u << (bit - 64u) : 0u;
            if (packed->q_after.bits != expected_q)
            {
                return 15;
            }
        }
    }
    for (unsigned component = 0u; component < 256u; ++component)
    {
        const std::uint64_t rgba = std::uint64_t{component} * 0x01010101ull;
        const ee_reference::s_u128 colours{std::uint64_t{component} * 0x100000001ull,
            std::uint64_t{component} * 0x100000001ull};
        const auto initial = d::specified_gif_tag_q();
        const auto first = d::specified_gif_packed(1u,colours,initial);
        const auto st = d::specified_gif_packed(2u,{0x123456789abcdef0ull,0x7fffffffull},initial);
        const auto second = d::specified_gif_packed(1u,colours,st->q_after);
        const auto unknown = d::specified_gif_packed(1u,colours);
        if (first->data != (0x3f80000000000000ull | rgba) ||
            second->data != (0x7fffffff00000000ull | rgba) ||
            unknown->data != rgba || unknown->known_fields != 0xffffffffull ||
            unknown->q_after.bits || st->data != 0x123456789abcdef0ull ||
            d::specified_gif_tag_q().bits != 0x3f800000u)
        {
            return 16;
        }
    }
    for (unsigned path = 0u; path < 4u; ++path)
    {
        for (bool parallel : {false,true})
        {
            for (unsigned address = 0u; address < 256u; ++address)
            {
                const auto ad = d::specified_gif_packed(14u,{0xdeadbeefull,0xffffff00ull | address},{},path,parallel);
                if (!ad || ad->address != address || ad->data != 0xdeadbeefull ||
                    ad->parallel_ad_warning != (path == 3u && parallel))
                {
                    return 17;
                }
            }
        }
    }
    const auto reserved = d::specified_gif_packed(11u,{0u,0u});
    const auto nop = d::specified_gif_packed(15u,{0u,0u});
    if (!reserved || reserved->kind != kind::unspecified || reserved->address ||
        !nop || nop->kind != kind::no_output || nop->address ||
        d::specified_gif_packed(16u,{0u,0u}) || d::specified_gif_packed(14u,{0u,0u},{},4u))
    {
        return 18;
    }
    return 0;
}
