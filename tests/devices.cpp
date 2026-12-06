#include <ee_reference/devices.hpp>

namespace d = ee_reference::devices;

static_assert(d::all_mmio_policies().size() == 29);
static_assert(d::find_mmio_policy(0x1000e010u)->policy == "split");
static_assert(d::mmio_policy_fields(*d::find_mmio_policy(0x1000e010u)).size() == 2);
static_assert(!d::find_mmio_policy(0x1000e030u)->mask);
static_assert(d::gs_ad_layout(7)->name == "gs_tex0");
static_assert(d::gs_ad_layout(67)->name == "alpha");
static_assert(d::gs_ad_layout(127) == nullptr);
static_assert(d::gs_privileged_layout(0x120000a0u)->name == "display");
static_assert(d::ipu_command_layout(0x80000000u)->name == "csc_pack");
static_assert(d::all_dma_kinds().size() == 8);
static_assert(d::all_dma_channels().size() == 10);
static_assert(d::all_vif_commands().size() == 20);
static_assert(d::all_unpack_formats().size() == 16);
static_assert(d::all_gif_formats().size() == 4);
static_assert(d::all_ipu_commands().size() == 10);
static_assert(d::all_sif_mailboxes().size() == 4);
static_assert(d::all_sif_commands().size() == 8);
static_assert(d::all_timers().size() == 4);
static_assert(d::all_gs_ad().size() == 68);
static_assert(d::all_gs_privileged().size() == 19);
static_assert(d::all_gs_pixel_modes().size() == 14);

static_assert(d::decode_dma_tag({0x80000100f0000002ULL, 0x1234}).spr);
static_assert(d::decode_dma_tag({0x80000100f0000002ULL, 0x1234}).irq);
static_assert(d::decode_dma_tag({0x80000100f0000002ULL, 0x1234}).raw.high == 0x1234u);
static_assert(d::decode_ipu(0x80000000u)->name == "pack");
static_assert(!d::decode_ipu(0x80000000u)->pinned_runtime_handler);
static_assert(d::decode_ipu(0xf0000000u) == nullptr);
static_assert(d::decode_sif_header({0x12345610u, 0x1000, 0x8000000au, 0}).dsize == 0x123456u);
static_assert(d::decode_sif_header({16, 0, 0x8000000au, 0}).command()->name == "rpc_call");
static_assert(d::find_timer(2)->has_hold == false);
static_assert(d::decode_timer_mode(0x00000fc3u).overflow_flag);
static_assert(d::find_gs_ad(0)->name == "prim");
static_assert(d::find_gs_privileged(0x12000000u)->name == "pmode");
static_assert(d::find_gs_pixel_mode(0)->name == "psmct32");

int main()
{
    struct s_unpack_case { unsigned selector, num, cl, wl, words; };
    constexpr s_unpack_case cases[] = {
        {12, 0, 1, 1, 1024}, {13, 3, 1, 1, 6}, {14, 3, 1, 2, 2},
        {15, 3, 1, 1, 2}, {0, 3, 4, 2, 3}, {1, 5, 2, 4, 2},
        {2, 1, 1, 0, 1}, {8, 1, 1, 1, 3}, {12, 0, 0, 0, 0}
    };
    for (const auto& c : cases)
    {
        const auto code = d::decode_vif(((0x60u | c.selector) << 24) | (c.num << 16));
        const auto payload = d::vif_payload(code, d::s_vif_cycle{c.cl, c.wl});
        if (!payload || payload->words != c.words)
        {
            return 1;
        }
    }
    if (d::vif_payload(d::decode_vif(0x63010000u), d::s_vif_cycle{1, 1}) ||
        d::vif_payload(d::decode_vif(0x6c010000u)) ||
        d::vif_payload(d::decode_vif(0x4a000000u))->words != 512u ||
        d::vif_payload(d::decode_vif(0x50000000u))->words != 262144u)
    {
        return 2;
    }
    constexpr auto packed = d::decode_gif({2, 0xfedcba9876543210ULL});
    static_assert(packed.nreg() == 16 && packed.descriptor(15) == 15u);
    static_assert(!packed.descriptor(16));
    static_assert(d::gif_payload_qwords(packed) == 32u);
    static_assert(d::gif_payload_qwords(d::decode_gif({(1ULL << 58) | (1ULL << 60) | 3, 0})) == 2u);
    static_assert(d::gif_payload_qwords(d::decode_gif({(3ULL << 58) | 7, 0})) == 7u);
    const auto call = d::dma_source_step(d::decode_dma_tag({0x0000080050000002ULL, 0}), 0x100);
    if (!call || call->payload_address != 0x110u || call->next_tag != 0x800u ||
        call->stack.size != 1 || call->stack.addresses[0] != 0x130u)
    {
        return 3;
    }
    const auto ret = d::dma_source_step(d::decode_dma_tag({0x60000001u, 0}), 0x800, call->stack);
    if (!ret || ret->next_tag != 0x130u || ret->stack.size != 0 || ret->terminal)
    {
        return 4;
    }
    const auto end = d::dma_source_step(d::decode_dma_tag({0x60000000u, 0}), 0x900);
    const auto stall = d::dma_source_step(d::decode_dma_tag({0x0000080040000002ULL, 0}), 0x100);
    const auto irq = d::dma_source_step(d::decode_dma_tag({0x90000000u, 0}), 0x100, {}, true);
    if (!end || !end->terminal || end->next_tag || !stall || !stall->stall_control ||
        stall->payload_address != 0x800u || !irq || !irq->terminal)
    {
        return 5;
    }
    if (d::dma_source_step(d::decode_dma_tag({0x8000080030000002ULL, 0}), 0x100) ||
        d::dma_source_step(d::decode_dma_tag({0x10000001u, 0}), 0xfffffff0u) ||
        d::dma_source_step(d::decode_dma_tag({0x10000001u, 0}), 3))
    {
        return 6;
    }
    return 0;
}
