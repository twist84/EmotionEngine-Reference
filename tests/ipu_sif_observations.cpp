#include <ee_reference/ipu_stream.hpp>
#include <ee_reference/ipu_codec.hpp>
#include <ee_reference/sif_rpc.hpp>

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
    // Raw 64-byte SDK RPC packets, with body words and external
    // data length kept separate. No host pointer interpretation.
    std::array<std::uint8_t,64> wire{};
    const auto put = [&](unsigned word,std::uint32_t value)
    {
        for (unsigned byte = 0u; byte < 4u; ++byte)
        {
            wire[word*4u+byte] = static_cast<std::uint8_t>(value >> (byte*8u));
        }
    };
    put(0u,0x00002040u);
    put(1u,0x00123400u);
    put(2u,0x8000000au);
    put(3u,0xaabbccddu);
    put(4u,0x00010006u);
    put(5u,0x00100000u);
    put(6u,7u);
    put(7u,0x00102000u);
    put(8u,0xfffffffdu);
    put(9u,32u);
    put(10u,0x00104000u);
    put(11u,16u);
    put(12u,1u);
    put(13u,0x00045600u);
    put(15u,0xdeadbeefu);
    const auto call = d::read_sif_rpc(wire);
    if (!call || call->header.dsize != 32u || call->header.dest != 0x00123400u ||
        call->header.opt != 0xaabbccddu || call->tail[7] != 0xdeadbeefu)
    {
        return 16;
    }
    const auto fields = d::sif_rpc_call_fields(*call);
    if (!fields || fields->number != 0xfffffffdu || fields->send_size != 32u ||
        fields->receive_buffer != 0x00104000u || fields->receive_size != 16u ||
        fields->response_mode != 1u || fields->server != 0x00045600u ||
        d::sif_rpc_end_fields(*call))
    {
        return 17;
    }
    for (std::size_t length = 0u; length < wire.size(); ++length)
    {
        if (d::read_sif_rpc(std::span(wire).first(length)))
        {
            return 18;
        }
    }
    put(0u,36u);
    if (d::read_sif_rpc(wire))
    {
        return 19;
    }
    put(0u,64u);
    put(2u,0x80000009u);
    const auto bind = d::read_sif_rpc(wire);
    put(2u,0x8000000cu);
    const auto other = d::read_sif_rpc(wire);
    put(2u,0x80000008u);
    put(5u,0u); // call END need not echo the packet address
    put(6u,0u);
    put(8u,0x8000000au);
    const auto reply = d::read_sif_rpc(wire);
    if (!bind || !other || !reply || bind->kind != d::e_sif_rpc_kind::bind ||
        other->kind != d::e_sif_rpc_kind::other_data ||
        !d::sif_rpc_end_fields(*reply))
    {
        return 20;
    }
    auto second_call = *call;
    second_call.packet_address += 64u;
    second_call.rpc_id += 1u;
    const std::array<d::s_sif_rpc_request_view,5> requests{{
        {side::ee,*call,10u},{side::ee,second_call,11u},{side::ee,*bind,12u},
        {side::ee,*other,13u},{side::iop,*call,14u}}};
    const auto matches = d::correlate_sif_rpc_end(side::iop,*reply,requests);
    if (!matches || matches->size() != 2u || (*matches)[0].observation_id != 10u ||
        (*matches)[1].observation_id != 11u || (*matches)[0].packet_address_equal ||
        (*matches)[0].rpc_id_equal || !(*matches)[0].record_id_equal ||
        d::correlate_sif_rpc_end(side::iop,*reply,requests,4u))
    {
        return 21;
    }
    put(8u,0x80000009u);
    put(5u,bind->packet_address);
    const auto bind_reply = d::read_sif_rpc(wire);
    const auto binding = d::correlate_sif_rpc_end(side::iop,*bind_reply,requests);
    if (!binding || binding->size() != 1u || (*binding)[0].index != 2u ||
        !(*binding)[0].packet_address_equal)
    {
        return 22;
    }
    put(2u,0x80000007u);
    if (d::read_sif_rpc(wire))
    {
        return 23;
    }
    constexpr std::array<d::s_ipu_vlc_entry, 3> codebook{{
        {1u, 0u, 10u}, {2u, 2u, 20u}, {3u, 6u, 30u}}};
    using vlc_status = d::e_ipu_vlc_status;
    for (unsigned raw = 0u; raw < 256u; ++raw)
    {
        const std::array<std::uint8_t, 1> sample{static_cast<std::uint8_t>(raw)};
        const auto result = d::observe_ipu_vlc(sample, 0u, codebook);
        const unsigned length = raw < 128u ? 1u : raw < 192u ? 2u : raw < 224u ? 3u : 0u;
        if (result.next_bit != length || result.value != length * 10u ||
            result.status != (length != 0u ? vlc_status::ready : vlc_status::invalid_code))
        {
            return 24;
        }
    }
    constexpr std::array<std::uint8_t, 1> prefix{3u};
    constexpr std::array<d::s_ipu_vlc_entry, 2> conflict{{{1u, 1u, 0u}, {2u, 3u, 0u}}};
    if (d::observe_ipu_vlc(prefix, 6u, codebook).status != vlc_status::need_data ||
        d::observe_ipu_vlc(prefix, 9u, codebook).status != vlc_status::invalid_input ||
        d::observe_ipu_vlc(prefix, 0u, conflict).status != vlc_status::invalid_input)
    {
        return 25;
    }
    for (unsigned width_bits = 0u; width_bits <= 16u; ++width_bits)
    {
        for (unsigned raw = 0u; raw < (1u << width_bits); ++raw)
        {
            const auto expected = width_bits != 0u && raw < (1u << (width_bits - 1u)) ?
                -static_cast<int>((1u << width_bits) - 1u - raw) : static_cast<int>(raw);
            if (d::ipu_dc_difference(width_bits, raw) != expected)
            {
                return 26;
            }
        }
    }
    for (unsigned raw = 0u; raw < 4096u; ++raw)
    {
        const auto packed = (17u << 18u) | (raw << 6u);
        const std::array<std::uint8_t, 3> sample{
            static_cast<std::uint8_t>(packed >> 16u),
            static_cast<std::uint8_t>(packed >> 8u), static_cast<std::uint8_t>(packed)};
        const auto escaped = d::observe_ipu_escape(sample, 0u, false);
        if (!escaped || escaped->run != 17u || escaped->next_bit != 18u ||
            escaped->level != (raw < 2048u ? static_cast<int>(raw) : static_cast<int>(raw) - 4096))
        {
            return 27;
        }
    }
    for (unsigned raw : {0u, 128u})
    {
        for (unsigned extension = 0u; extension < 256u; ++extension)
        {
            const auto packed = (63u << 18u) | (raw << 10u) | (extension << 2u);
            const std::array<std::uint8_t, 3> sample{
                static_cast<std::uint8_t>(packed >> 16u),
                static_cast<std::uint8_t>(packed >> 8u), static_cast<std::uint8_t>(packed)};
            const auto escaped = d::observe_ipu_escape(sample, 0u, true);
            if (!escaped || escaped->run != 63u || escaped->next_bit != 22u ||
                escaped->level != static_cast<int>(extension) - (raw == 128u ? 256 : 0) ||
                d::observe_ipu_escape(std::span(sample).first(2u), 0u, true))
            {
                return 28;
            }
        }
    }
    if (d::observe_ipu_csc_pixel(16u, 128u, 128u, 0u, 0u) != d::s_ipu_rgb{0u, 0u, 0u, 128u} ||
        d::observe_ipu_csc_pixel(235u, 128u, 128u, 0u, 0u) != d::s_ipu_rgb{255u, 255u, 255u, 128u} ||
        d::observe_ipu_csc_pixel(16u, 128u, 128u, 1u, 1u) != d::s_ipu_rgb{0u, 0u, 0u, 0u} ||
        d::observe_ipu_csc_pixel(16u, 128u, 128u, 0u, 1u) != d::s_ipu_rgb{0u, 0u, 0u, 64u} ||
        d::observe_ipu_rgb16({255u, 128u, 0u, 128u}) != 0x821fu ||
        d::observe_ipu_rgb16({255u, 128u, 0u, 64u}) != 0x021fu ||
        d::observe_ipu_csc_pixel(256u, 128u, 128u, 0u, 0u))
    {
        return 29;
    }
    return 0;
}
