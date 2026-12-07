#include <ee_reference/primary_ipu_constraints.hpp>

namespace d = ee_reference::devices;

int main()
{
    using reg = d::e_specified_ipu_register;
    constexpr unsigned widths[] = {64u,32u,32u,64u};
    constexpr std::uint64_t reads[] = {0x80000000ffffffffull,0x87f3ffffull,0x30f7full,0x80000000ffffffffull};
    constexpr std::uint64_t writes[] = {0xffffffffull,0x47f30000ull,0ull,0ull};
    for (unsigned index = 0u; index < 5u; ++index)
    {
        const auto value = d::specified_ipu_register(static_cast<reg>(index));
        if (value.has_value() != (index < 4u) ||
            (value && (value->address != 0x10002000u + index * 16u ||
                value->width_bits != widths[index] || value->read_mask != reads[index] ||
                value->write_mask != writes[index])))
        {
            return 1;
        }
    }
    for (unsigned bit = 0u; bit < 32u; ++bit)
    {
        for (bool busy : {false,true})
        {
            for (bool context : {false,true})
            {
                const auto raw = std::uint32_t{1} << bit;
                const auto value = d::specified_ipu_data_read(raw | 0x7fffffff00000000ull |
                    (busy ? 0x8000000000000000ull : 0ull),context);
                if (value.busy != busy || value.raw_data != raw ||
                    value.data != (!busy && context ? std::optional<std::uint32_t>{raw} : std::nullopt) ||
                    value.outside_fields != 0x7fffffff00000000ull)
                {
                    return 2;
                }
            }
        }
    }
    for (unsigned bits = 0u; bits < 8192u; ++bits)
    {
        const unsigned input = bits & 15u;
        const unsigned output = (bits >> 4u) & 15u;
        const unsigned idp = (bits >> 8u) & 3u;
        const unsigned picture = (bits >> 10u) & 7u;
        const auto word = input | (output << 4u) | (idp << 16u) | (picture << 24u) | 0x780c0000u;
        const auto value = d::specified_ipu_ctrl(word);
        const auto write = d::specified_ipu_ctrl_write(word);
        if (value.input_qwords != input || value.output_qwords != output ||
            value.input_count_documented != (input <= 8u) || value.output_count_documented != (output <= 8u) ||
            value.dc_precision != (idp < 3u ? std::optional<unsigned>{idp + 8u} : std::nullopt) ||
            value.picture_type != picture || value.picture_type_documented != (picture >= 1u && picture <= 4u) ||
            value.outside_fields != 0x780c0000u || !write.reset_requested ||
            write.configuration != ((idp << 16u) | (picture << 24u)) ||
            write.outside_fields != (0x380c0000u | input | (output << 4u)))
        {
            return 3;
        }
    }
    for (unsigned bits = 0u; bits < 8192u; ++bits)
    {
        const unsigned bp = bits & 127u;
        const unsigned input = (bits >> 7u) & 15u;
        const unsigned internal = bits >> 11u;
        const auto word = bp | (input << 8u) | (internal << 16u) | 0xfffcf080u;
        const auto count = (input + internal) * 128u;
        for (bool suspended : {false,true})
        {
            const auto value = d::specified_ipu_bp(word,suspended);
            const auto restart = d::specified_ipu_restart(0x1000u,word,suspended);
            const bool valid = suspended && input <= 8u && count >= bp;
            if (value.bit_position != bp || value.input_qwords != input || value.internal_qwords != internal ||
                value.outside_fields != 0xfffcf080u ||
                value.remaining_bits != (valid ? std::optional<unsigned>{count - bp} : std::nullopt) ||
                restart.has_value() != valid ||
                (restart && (restart->madr != 0x1000u - (input + internal) * 16u || restart->bclr_word != bp)))
            {
                return 4;
            }
        }
    }
    constexpr std::uint32_t masks[] = {127u,0x0f1f003fu,0x0e1f003fu,0x0c00003fu,63u,0x0800003fu,
        0u,0x0c0007ffu,0x0c0007ffu,0x01ff01ffu};
    for (unsigned code = 0u; code < 16u; ++code)
    {
        for (unsigned low = 0u; low < 128u; ++low)
        {
            const auto word = (code << 28u) | 0x0fffff80u | low;
            const auto value = d::specified_ipu_command(word);
            if (value.has_value() != (code < 10u))
            {
                return 5;
            }
            if (!value)
            {
                continue;
            }
            const bool fb_used = code >= 1u && code <= 5u;
            const unsigned fb = low & 63u;
            if (value->selector != code || value->option_mask != masks[code] ||
                value->options != (word & masks[code]) ||
                value->outside_options != ((word & 0x0fffffffu) & ~masks[code]) ||
                value->forward_bits != (fb_used ? std::optional<unsigned>{fb} : std::nullopt) ||
                value->forward_documented != (fb_used ? std::optional<bool>{fb <= 32u} : std::nullopt) ||
                value->bit_position != (code == 0u ? std::optional<unsigned>{low} : std::nullopt))
            {
                return 6;
            }
            std::optional<unsigned> minimum;
            if (fb <= 32u && code >= 3u && code <= 5u)
            {
                minimum = fb + (code == 5u ? 512u : 32u);
            }
            if (code == 6u)
            {
                minimum = 256u;
            }
            if (value->minimum_input_bits != minimum ||
                value->macroblocks != (code == 7u || code == 8u ?
                    std::optional<unsigned>{word & 2047u} : std::nullopt))
            {
                return 7;
            }
        }
    }
    if (d::specified_ipu_restart(0u,0x100u,true) ||
        d::specified_ipu_restart(17u,0x100u,true) ||
        d::specified_ipu_bclr_context(true) || !d::specified_ipu_bclr_context(false))
    {
        return 8;
    }

    using event = d::e_specified_ipu_event;
    constexpr std::uint32_t sets[] = {0x80000000u,0u,0u,0x4000u,0x8000u};
    constexpr std::uint32_t clears[] = {0xc000u,0x80000000u,0x800000ffu,0u,0u};
    for (unsigned index = 0u; index < 6u; ++index)
    {
        const auto observation = d::specified_ipu_event(static_cast<event>(index));
        if (observation.has_value() != (index < 5u) ||
            (observation && (observation->ctrl_set != sets[index] ||
                observation->ctrl_clear != clears[index] ||
                (observation->ctrl_set & observation->ctrl_clear) != 0u ||
                observation->abandon_decoding != (index == 2u) ||
                observation->interrupt_source != (index == 1u ? std::optional<unsigned>{8u} : std::nullopt))))
        {
            return 9;
        }
    }
    for (bool input : {false,true})
    {
        const auto fifo = d::specified_ipu_fifo(input);
        if (fifo.address != (input ? 0x10007010u : 0x10007000u) ||
            fifo.width_bits != 128u || fifo.capacity_qwords != 8u ||
            fifo.dma_channel != (input ? 4u : 3u) ||
            fifo.access != (input ? d::e_specified_register_access::write_only : d::e_specified_register_access::read_only))
        {
            return 10;
        }
    }
    for (unsigned code = 0u; code < 16u; ++code)
    {
        for (unsigned flags = 0u; flags < 4u; ++flags)
        {
            for (unsigned count = 0u; count < 2048u; ++count)
            {
                const auto size = d::specified_ipu_conversion_size((code << 28u) | (flags << 26u) | count);
                const bool valid = (code == 7u || code == 8u) && count != 0u;
                if (size.has_value() != valid)
                {
                    return 11;
                }
                if (!size)
                {
                    continue;
                }
                const bool rgb16 = (flags & 2u) != 0u;
                const bool dither = (flags & 1u) != 0u;
                const bool indexed = code == 8u && !rgb16;
                const auto input = count * (code == 7u ? 24u : 64u);
                const auto output = count * (rgb16 ? 32u : indexed ? 8u : 64u);
                if (size->macroblocks != count || size->input_qwords != input ||
                    size->output_qwords != output || size->indexed_output != indexed ||
                    size->dither_requested != dither ||
                    size->dither_effective != (indexed && dither ? std::nullopt : std::optional<bool>{rgb16 && dither}))
                {
                    return 12;
                }
            }
        }
    }
    return 0;
}
