#include <ee_reference/irq_observations.hpp>

#include <initializer_list>

namespace d = ee_reference::devices;

static_assert(d::observe_dmac_status_write(0x8000ffffu, 0x80000001u) == 0xfffeu);
static_assert(d::observed_dmac_pending(0xfffffc00u) == 0);
static_assert(!d::observe_dmac_raise(0, 10));
static_assert(!d::observe_intc_raise({0, 0}, 32));
static_assert(d::observe_device_irq_lines(0xffffffffu, {0, 0}, 0) == 0xfffff3ffu);

int main()
{
    for (unsigned channel = 0; channel < 10; ++channel)
    {
        const auto bit = std::uint32_t{1} << channel;
        auto dmac = *d::observe_dmac_raise(0, channel);
        if (dmac != bit || d::observed_dmac_pending(dmac) != 0)
        {
            return 1;
        }
        dmac = d::observe_dmac_status_write(dmac, bit << 16u);
        if (d::observed_dmac_pending(dmac) != bit ||
            d::observe_device_irq_lines(0x8000u, {0, 0}, dmac) != 0x8800u)
        {
            return 2;
        }
        dmac = d::observe_dmac_status_write(dmac, bit << 16u);
        if (dmac != bit || d::observed_dmac_pending(dmac))
        {
            return 3;
        }
        dmac = d::observe_dmac_status_write(dmac, bit | (bit << 16u));
        if (dmac != bit << 16u || d::observed_dmac_pending(dmac))
        {
            return 4;
        }
    }
    for (unsigned cause = 0; cause < 32; ++cause)
    {
        const auto bit = std::uint32_t{1} << cause;
        auto intc = *d::observe_intc_raise({0, 0}, cause);
        if (intc.status != bit || d::observed_intc_pending(intc))
        {
            return 5;
        }
        intc = d::observe_intc_mask_write(intc, bit);
        if (d::observe_device_irq_lines(0x8000u, intc, 0x00010001u) != 0x8c00u)
        {
            return 6;
        }
        intc = d::observe_intc_status_write(intc, bit);
        if (intc.status != 0 || intc.mask != bit || d::observed_intc_pending(intc))
        {
            return 7;
        }
    }
    using result = d::e_deferred_dma_result;
    for (bool chain : {false, true})
    {
        for (auto status : {result::pending, result::completed, result::rejected, result::cancelled})
        {
            const auto publication = d::observe_deferred_vif1_publication(status, chain);
            if (publication.pending != (status == result::pending) ||
                publication.publish_channel != (status == result::completed) ||
                publication.latch_channel_irq != publication.publish_channel ||
                publication.record_chain_rejection != (chain && status == result::rejected))
            {
                return 8;
            }
        }
    }
    return 0;
}
