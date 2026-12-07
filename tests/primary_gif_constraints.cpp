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
    return 0;
}
