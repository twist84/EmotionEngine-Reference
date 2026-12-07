#include <ee_reference/primary_gs_constraints.hpp>

namespace d = ee_reference::devices;

int main()
{
    constexpr unsigned psms[] = {0u,1u,2u,10u,19u,20u,27u,36u,44u,48u,49u,50u,58u};
    constexpr unsigned widths[] = {32u,24u,16u,16u,8u,4u,8u,4u,4u,32u,24u,16u,16u};
    for (unsigned psm = 0u; psm < 64u; ++psm)
    {
        unsigned expected = 0u;
        for (unsigned index = 0u; index < 13u; ++index)
        {
            if (psm == psms[index])
            {
                expected = widths[index];
            }
        }
        const auto format = d::specified_gs_transfer_format(psm);
        if (format.has_value() != (expected != 0u) ||
            (format && (format->pixel_bits != expected ||
                format->start_x_multiple != (expected == 4u ? 4u : expected == 8u ? 2u : 1u) ||
                format->width_multiple != (expected == 32u ? 2u : expected == 16u ? 4u : 8u) ||
                format->download_documented != (expected != 4u))))
        {
            return 1;
        }
    }
    for (unsigned src = 0u; src < 13u; ++src)
    {
        for (unsigned dst = 0u; dst < 13u; ++dst)
        {
            for (unsigned direction = 0u; direction < 4u; ++direction)
            {
                for (unsigned width = 1u; width <= 16u; ++width)
                {
                    for (unsigned x = 0u; x < 8u; ++x)
                    {
                        const d::s_gs_transfer_descriptor desc{{0u,1u,psms[src]},{0u,1u,psms[dst]},
                            x,0u,x,0u,0u,width,1u,direction};
                        const auto result = d::specified_gs_transfer(desc);
                        if (!result || result->deactivated != (direction == 3u) ||
                            result->source_used != (direction == 1u || direction == 2u) ||
                            result->destination_used != (direction == 0u || direction == 2u))
                        {
                            return 2;
                        }
                        if (direction == 3u)
                        {
                            if (result->payload_bits || result->matching_depth) { return 3; }
                            continue;
                        }
                        const auto source = *d::specified_gs_transfer_format(psms[src]);
                        const auto dest = *d::specified_gs_transfer_format(psms[dst]);
                        const bool matching = widths[src] == widths[dst];
                        if (result->source_format_documented != (direction == 0u ? std::nullopt :
                            std::optional<bool>{direction != 1u || widths[src] != 4u}) ||
                            result->destination_format_documented != (direction == 1u ? std::nullopt : std::optional<bool>{true}) ||
                            result->matching_depth != (direction == 2u ? std::optional<bool>{matching} : std::nullopt) ||
                            result->source_x_aligned != (direction == 2u ? std::optional<bool>{x % source.start_x_multiple == 0u} : std::nullopt) ||
                            result->destination_x_aligned != (direction != 1u ? std::optional<bool>{x % dest.start_x_multiple == 0u} : std::nullopt) ||
                            result->width_aligned != (direction != 1u ? std::optional<bool>{width % dest.width_multiple == 0u &&
                                (direction != 2u || width % source.width_multiple == 0u)} : std::nullopt))
                        {
                            return 4;
                        }
                        const std::uint64_t bits = std::uint64_t{width} * (direction == 1u ? widths[src] : widths[dst]);
                        if (result->payload_bits != (direction == 2u && !matching ? std::nullopt : std::optional<std::uint64_t>{bits}) ||
                            result->download_dma_size_aligned != (direction == 1u ? std::optional<bool>{bits % 1024u == 0u} : std::nullopt) ||
                            result->download_io_size_aligned != (direction == 1u ? std::optional<bool>{bits % 128u == 0u} : std::nullopt))
                        {
                            return 5;
                        }
                    }
                }
            }
        }
    }
    for (unsigned start = 0u; start < 2048u; ++start)
    {
        for (unsigned offset = 0u; offset < 4096u; ++offset)
        {
            if (d::specified_gs_transfer_coordinate(start,offset) != ((start + offset) & 2047u))
            {
                return 6;
            }
        }
    }
    using reg = d::e_specified_gs_transfer_register;
    constexpr std::uint64_t masks[] = {0x3f3f3fff3f3f3fffull,0x1fff07ff07ff07ffull,
        0x00000fff00000fffull,3ull,0xffffffffffffffffull};
    for (unsigned index = 0u; index < 6u; ++index)
    {
        const auto entry = d::specified_gs_transfer_register(static_cast<reg>(index));
        if (entry.has_value() != (index < 5u) ||
            (entry && (entry->address != 0x50u + index || entry->documented_mask != masks[index] ||
                entry->access != d::e_specified_register_access::write_only)))
        {
            return 7;
        }
    }
    for (unsigned bits = 0u; bits < 16u; ++bits)
    {
        const auto direction = bits & 3u;
        const bool active = (bits & 4u) != 0u;
        const bool effective = (bits & 8u) != 0u;
        const auto control = d::specified_gs_trxdir_write(direction | 0xfffffffffffffffcull,active);
        if (d::specified_gs_hwreg_enabled(direction,active,effective) != (direction == 0u && active && effective) ||
            control.ends_prior_transfer != active || control.direction != direction ||
            control.requests_start != (direction != 3u) || control.deactivates != (direction == 3u))
        {
            return 8;
        }
    }
    for (bool current : {false,true})
    {
        for (bool requested : {false,true})
        {
            for (const auto empty : {std::optional<bool>{},std::optional<bool>{false},std::optional<bool>{true}})
            {
                if (d::specified_gs_busdir_switch(current,requested,empty) !=
                    (current == requested ? std::optional<bool>{true} : empty) ||
                    d::specified_gs_general_port_available(current) == current)
                {
                    return 9;
                }
            }
        }
    }
    for (unsigned flags = 0u; flags < 32u; ++flags)
    {
        for (unsigned mask = 0u; mask < 32u; ++mask)
        {
            if (d::specified_gs_pending(flags | 0xffffffe0u,mask << 8u) != (flags & ~mask))
            {
                return 10;
            }
        }
    }
    for (unsigned bit = 0u; bit < 32u; ++bit)
    {
        const auto value = 1u << bit;
        if (d::specified_gs_id_update(0u,(std::uint64_t{value} << 32u) | 0xffffffffu) != value ||
            d::specified_gs_id_update(0xffffffffu,std::uint64_t{value} << 32u) != ~value ||
            d::specified_gs_id_update(value,0xffffffffu) != value)
        {
            return 11;
        }
    }
    for (unsigned word = 0u; word < 1024u; ++word)
    {
        const auto csr = d::specified_gs_csr_write(word | 0xfffffffffffffc00ull);
        if (csr.acknowledge_requested != (word & 31u) ||
            csr.flush_requested != ((word & 256u) != 0u) ||
            csr.reset_requested != ((word & 512u) != 0u) ||
            csr.outside_fields != ((word & ~0x31fu) | 0xfffffffffffffc00ull))
        {
            return 12;
        }
    }
    if (d::specified_gs_transfer_coordinate(2048u,0u) ||
        d::specified_gs_transfer_coordinate(0u,4096u))
    {
        return 13;
    }

    for (unsigned direction = 0u; direction < 4u; ++direction)
    {
        for (unsigned sw = 0u; sw < 64u; ++sw)
        {
            for (unsigned dw = 0u; dw < 64u; ++dw)
            {
                const d::s_gs_transfer_descriptor desc{{0u,sw,0u},{0u,dw,0u},
                    0u,0u,0u,0u,0u,2u,1u,direction};
                const auto result = d::specified_gs_transfer(desc);
                if (!result || result->source_buffer_width_documented !=
                    (direction == 1u || direction == 2u ?
                        std::optional<bool>{sw >= 1u && sw <= 32u} : std::nullopt) ||
                    result->destination_buffer_width_documented !=
                    (direction == 0u || direction == 2u ?
                        std::optional<bool>{dw >= 1u && dw <= 32u} : std::nullopt))
                {
                    return 14;
                }
            }
        }
    }
    using privileged = d::e_specified_gs_privileged_register;
    constexpr unsigned indices[] = {0x40u,0x41u,0x44u,0x48u};
    constexpr std::uint64_t reads[] = {0xfffff01full,0ull,0ull,~0ull};
    constexpr std::uint64_t writes[] = {0x31full,0x1f00ull,1ull,~0ull};
    for (unsigned index = 0u; index < 5u; ++index)
    {
        const auto entry = d::specified_gs_privileged_register(static_cast<privileged>(index));
        if (entry.has_value() != (index < 4u) ||
            (entry && (entry->index != indices[index] || entry->read_mask != reads[index] ||
                entry->write_mask != writes[index] ||
                entry->required_one_mask != (index == 1u ? 0x6000ull : 0ull) ||
                entry->required_zero_mask != (index == 0u ? 0x60ull : 0ull) ||
                entry->access != (index == 0u || index == 3u ?
                    d::e_specified_register_access::read_write : d::e_specified_register_access::write_only))))
        {
            return 15;
        }
    }
    for (unsigned bits = 0u; bits < 512u; ++bits)
    {
        const std::uint64_t word = (bits & 31u) | (std::uint64_t{bits >> 5u} << 12u) |
            0xa65b0000ull | 0xffffffff00000fe0ull;
        const auto status = d::specified_gs_csr_read(word);
        if (status.events != (bits & 31u) || status.fifo != (bits >> 7u) ||
            status.nfield != ((bits & 32u) != 0u) || status.field != ((bits & 64u) != 0u) ||
            status.fifo_documented != ((bits >> 7u) != 3u) || status.id != 0xa6u ||
            status.revision != 0x5bu || status.outside_fields != 0xffffffff00000fe0ull)
        {
            return 16;
        }
    }
    for (unsigned bits = 0u; bits < 128u; ++bits)
    {
        const auto mask = d::specified_gs_imr_write((std::uint64_t{bits} << 8u) | 0x8000000000008001ull);
        if (mask.masked_events != (bits & 31u) || mask.prescribed_ones_present != (bits >= 96u) ||
            mask.outside_fields != 0x8000000000008001ull)
        {
            return 17;
        }
    }
    for (unsigned bits = 0u; bits < 8u; ++bits)
    {
        const bool pending = (bits & 1u) != 0u;
        const bool masked = (bits & 2u) != 0u;
        const bool next_mask = (bits & 4u) != 0u;
        const auto signal = d::specified_gs_signal_request(0x12345678u,0x00ff00ffabcdef01ull,pending,masked);
        const auto ack = d::specified_gs_signal_ack(pending);
        if (signal.drawing_blocked != pending || signal.interrupt_requested != (!pending && !masked) ||
            signal.signal_id != (pending ? std::nullopt : std::optional<std::uint32_t>{0x12cd5601u}) ||
            ack.drawing_resumes != pending || ack.signal_pending != pending ||
            d::specified_gs_second_signal_unmask(pending,masked,next_mask) != (pending && masked && !next_mask) ||
            d::specified_gs_finish_boundary(pending,masked) != (pending && masked))
        {
            return 18;
        }
    }
    return 0;
}
