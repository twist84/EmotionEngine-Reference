#include <ee_reference/primary_sif_constraints.hpp>

namespace d = ee_reference::devices;

int main()
{
    using stall = d::e_specified_sif_stall;
    for (unsigned channel = 0u; channel < 16u; ++channel)
    {
        const bool valid = channel >= 5u && channel <= 7u;
        const auto metadata = d::specified_sif_channel(channel);
        if (metadata.has_value() != valid)
        {
            return 1;
        }
        if (metadata && (metadata->channel != channel ||
            metadata->priority_group != (channel == 7u ? 2u : 3u) ||
            metadata->chcr_address != 0x1000c000u + (channel - 5u) * 1024u ||
            metadata->to_iop != (channel != 5u) || metadata->from_iop != (channel != 6u) ||
            metadata->direction_selectable != (channel == 7u) ||
            metadata->source_chain != (channel == 6u) || metadata->destination_chain != (channel == 5u) ||
            metadata->stall != (channel == 5u ? stall::source : channel == 6u ? stall::drain : stall::none)))
        {
            return 2;
        }
        for (unsigned mode = 0u; mode < 4u; ++mode)
        {
            for (unsigned direction = 0u; direction < 2u; ++direction)
            {
                const auto transfer = d::specified_sif_dma(channel,0xfffffff2u | (mode << 2u) | direction);
                if (transfer.has_value() != valid)
                {
                    return 3;
                }
                if (transfer && (transfer->to_iop != (channel == 6u || (channel == 7u && direction != 0u)) ||
                    transfer->direction_field_effective != (channel == 7u) ||
                    transfer->mode_documented != (mode == 0u || (mode == 1u && channel != 7u)) ||
                    transfer->source_chain != (mode == 1u && channel == 6u) ||
                    transfer->destination_chain != (mode == 1u && channel == 5u)))
                {
                    return 4;
                }
            }
        }
    }
    for (bool previous : {false,true})
    {
        for (bool current : {false,true})
        {
            const bool falling = previous && !current;
            if (d::specified_sif_sbus_edge(previous,current) != falling)
            {
                return 5;
            }
            if (falling)
            {
                const auto latch = d::specified_intc_edge({0u,2u},d::specified_sif_sbus_interrupt_source);
                if (!latch || !latch->newly_latched || d::specified_intc_pending(latch->fields) != 2u)
                {
                    return 6;
                }
            }
        }
    }
    return d::specified_sif_smflg_address == 0x1000f230u ? 0 : 7;
}
