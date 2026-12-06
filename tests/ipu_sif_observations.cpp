#include <ee_reference/ipu_stream.hpp>
#include <ee_reference/sif_observations.hpp>

namespace d = ee_reference::devices;

constexpr std::array<std::uint8_t, 5> input{0x12, 0x34, 0x56, 0x78, 0x9a};
constexpr auto peek = d::observe_ipu_fixed_input(input, 1, 0x40000003u);
static_assert(peek.status == d::e_ipu_input_status::ready && peek.next_bit == 4);
static_assert(peek.values[0] == 0x23456789u && peek.value_count == 1);
constexpr auto starved = d::observe_ipu_fixed_input(input, 1, 0x40000008u);
static_assert(starved.status == d::e_ipu_input_status::need_data &&
    starved.next_bit == 1 && starved.value_count == 0);
static_assert(d::observe_ipu_fixed_input(input, 41, 0x40000000u).status ==
    d::e_ipu_input_status::invalid_offset);
static_assert(d::observe_ipu_fixed_input(input, 0, 0x80000000u).status ==
    d::e_ipu_input_status::unsupported);
static_assert(d::observe_ipu_completion(true, true, true, true).busy);
static_assert(d::observe_ipu_completion(true, false, false, true).busy);
static_assert(d::observe_ipu_completion(true, false, true, true).raise_interrupt);
static_assert(!d::observe_ipu_completion(false, false, true, true).raise_interrupt);

int main()
{
    std::array<std::uint8_t, 65> bytes{};
    for (unsigned i = 0; i < bytes.size(); ++i)
    {
        bytes[i] = static_cast<std::uint8_t>(i);
    }
    const auto iq = d::observe_ipu_fixed_input(bytes, 0, 0x58000008u);
    if (iq.status != d::e_ipu_input_status::ready || iq.next_bit != 520 ||
        iq.value_count != 64 || !iq.nonintra_matrix || iq.values[0] != 1 || iq.values[63] != 64)
    {
        return 1;
    }
    const auto vq = d::observe_ipu_fixed_input(bytes, 0, 0x60000008u);
    if (vq.status != d::e_ipu_input_status::ready || vq.value_count != 16 ||
        vq.next_bit != 264 || vq.values[0] != 0x0102 || vq.values[15] != 0x1f20)
    {
        return 2;
    }
    for (unsigned size = 0; size < 65; ++size)
    {
        const auto short_iq = d::observe_ipu_fixed_input(std::span(bytes).first(size), 0, 0x50000008u);
        if (short_iq.status != d::e_ipu_input_status::need_data || short_iq.next_bit != 0 ||
            short_iq.value_count != 0)
        {
            return 3;
        }
    }
    using side = d::e_sif_side;
    d::s_sif_mailboxes initial{1, 2, 0x55, 0xaa, {3, 4, 5}};
    const auto rejected = d::observe_sif_write(initial, side::ee, 2, 0);
    const auto rejected_iop = d::observe_sif_write(initial, side::iop, 1, 0);
    if (rejected.accepted || rejected.state.smcom != 2 || rejected_iop.accepted ||
        rejected_iop.state.mscom != 1)
    {
        return 4;
    }
    auto state = d::observe_sif_write(initial, side::ee, 3, 0x80).state;
    state = d::observe_sif_write(state, side::iop, 3, 0x05).state;
    state = d::observe_sif_write(state, side::iop, 4, 0x01).state;
    state = d::observe_sif_write(state, side::ee, 4, 0x20).state;
    if (state.msflag != 0xd0 || state.smflag != 0x8b)
    {
        return 5;
    }
    state = d::observe_sif_write(state, side::ee, 0x80000001u, 9).state;
    if (d::observe_sif_write(state, side::iop, 0x80000001u, 0).accepted)
    {
        return 6;
    }
    state = d::observe_sif_reboot(state);
    if (state.mscom != 1 || state.smcom || state.msflag || state.smflag ||
        state.software != std::array<std::uint32_t, 3>{3, 9, 0})
    {
        return 7;
    }
    using step = d::e_ipu_stream_step;
    // SETIQ can starve at every byte split; no partial matrix or
    // cursor advance is visible. Complete read drops whole qwords.
    for (std::size_t split = 0u; split <= bytes.size(); ++split)
    {
        d::c_ipu_fixed_stream stream(bytes.size());
        if (!stream.begin(0x58000008u) || !stream.append(std::span(bytes).first(split)))
        {
            return 8;
        }
        if (split < bytes.size())
        {
            if (stream.step() != step::need_data || !stream.busy() || !stream.starved() ||
                stream.bit() != 0u || stream.state().nonintra || stream.begin(0x40000000u))
            {
                return 9;
            }
        }
        if (!stream.append(std::span(bytes).subspan(split)) ||
            stream.step() != step::completed || stream.busy() || stream.starved() ||
            stream.bit() != 8u || stream.input().size() != 1u ||
            !stream.state().nonintra || stream.state().intra ||
            (*stream.state().nonintra)[0] != 1u || (*stream.state().nonintra)[63] != 64u)
        {
            return 10;
        }
    }
    d::c_ipu_fixed_stream stream(80u);
    // BCLR discards input and sets BP, even before new bytes arrive.
    if (!stream.append(bytes) || !stream.begin(0x0000007fu) ||
        stream.step() != step::completed || stream.bit() != 127u || !stream.input().empty() ||
        !stream.begin(0x40000001u) || stream.step() != step::need_data ||
        !stream.append(std::span(bytes).first(16u)) || stream.step() != step::need_data ||
        stream.bit() != 127u || !stream.append(std::span(bytes).subspan(16u,4u)) ||
        stream.step() != step::completed || stream.bit() != 0u ||
        stream.input().size() != 4u || stream.state().result != 0x10111213u)
    {
        return 11;
    }
    // FDEC is a peek, so an identical no-skip command repeats it.
    if (!stream.begin(0x40000000u) || stream.step() != step::completed ||
        stream.state().result != 0x10111213u || stream.bit() != 0u ||
        !stream.begin(0x91ff01aau) || stream.step() != step::completed ||
        stream.state().th0 != 426u || stream.state().th1 != 511u ||
        stream.begin(0x30000000u) || stream.begin(0x80000000u) ||
        stream.step() != step::idle)
    {
        return 12;
    }
    if (!stream.begin(0u) || stream.step() != step::completed ||
        !stream.begin(0x60000008u) || !stream.append(bytes) ||
        stream.step() != step::completed || !stream.state().vq ||
        (*stream.state().vq)[0] != 0x0102u || (*stream.state().vq)[15] != 0x1f20u ||
        stream.bit() != 8u || stream.input().size() != 33u ||
        stream.append(bytes))
    {
        return 13;
    }
    // Source-model CTRL, BP, TOP projections with a partial first
    // qword, busy/empty and starvation distinctly represented.
    const auto regs = d::observe_ipu_fifo_registers(bytes,132u,144u,0x123400ffu,false,false);
    const auto waiting = d::observe_ipu_fifo_registers(bytes,132u,144u,0u,true,true);
    if (!regs || regs->ctrl != 0x12340084u || regs->bp != 0x10204u ||
        regs->top != 0x01112131u || regs->top_busy != 0u ||
        !waiting || waiting->ctrl != 0x80000080u ||
        waiting->bp != 0u || waiting->top != 0u || waiting->top_busy != 0x80000000u)
    {
        return 14;
    }
    const auto ahead = d::observe_ipu_fifo_registers(std::span(bytes).first(1u),127u,0u,0u,false,false);
    if (!ahead || ahead->bp != 127u || ahead->top != 0u || ahead->top_busy != 0x80000000u ||
        d::observe_ipu_output_drain(32u,0u,false) != 0u ||
        d::observe_ipu_output_drain(32u,0u,true) != 16u ||
        d::observe_ipu_output_drain(32u,16u,true) != 32u ||
        d::observe_ipu_output_drain(32u,32u,true) ||
        d::observe_ipu_output_drain(31u,0u,false) ||
        d::observe_ipu_output_drain(32u,1u,true))
    {
        return 15;
    }
    return 0;
}
