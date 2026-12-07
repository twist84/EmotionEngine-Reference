#include <ee_reference/dma_execution.hpp>
#include <ee_reference/gif_execution.hpp>

#include <array>
#include <fstream>

namespace d = ee_reference::devices;

template<std::size_t t_size>
void put(std::array<std::uint8_t, t_size>& bytes, std::size_t offset, std::uint32_t word)
{
    for (unsigned i = 0; i < 4; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(word >> (8u * i));
    }
}

template<typename t_result>
bool failed_with(const t_result& result, d::e_stream_error error)
{
    return !result && result.error() == error;
}

int main(int argc, char** argv)
{
    std::array<std::uint8_t, 28> vif{};
    put(vif, 0, 0x01000101u); // STCYCL CL=WL=1
    put(vif, 4, 0x6c010000u); // V4-32 NUM=1
    put(vif, 8, 0xffffffffu); // arbitrary payload must not be decoded
    put(vif, 24, 0x00000000u);
    const auto cycle = d::read_vif_entry(vif, 0);
    if (!cycle || cycle->next_offset != 4 || !cycle->next_cycle)
    {
        return 1;
    }
    const auto unpack = d::read_vif_entry(vif, 4, cycle->next_cycle);
    if (!unpack || unpack->next_offset != 24 || unpack->payload.words != 4 ||
        unpack->payload.consumed_vectors != 1)
    {
        return 2;
    }
    const auto nop = d::read_vif_entry(vif, 24, unpack->next_cycle);
    if (!nop || nop->next_offset != 28 ||
        !failed_with(d::read_vif_entry(vif, 28), d::e_stream_error::end) ||
        !failed_with(d::read_vif_entry(vif, 4), d::e_stream_error::unknown_payload) ||
        !failed_with(d::read_vif_entry(vif, 1), d::e_stream_error::unaligned) ||
        !failed_with(d::read_vif_entry(std::span(vif).first(23), 4, cycle->next_cycle),
                     d::e_stream_error::truncated_payload))
    {
        return 3;
    }
    std::array<std::uint8_t, 64> gif{};
    // REGLIST, three loops of one register, two payload qwords, EOP.
    put(gif, 0, 0x8003u);
    put(gif, 4, 0x14000000u);
    // Next GIFtag: no payload.
    put(gif, 48, 0x8000u);
    const auto first = d::read_gif_entry(gif, 0);
    if (!first || first->next_offset != 48 || first->payload_qwords != 2 || !first->tag.eop)
    {
        return 4;
    }
    const auto second = d::read_gif_entry(gif, 48);
    if (!second || second->next_offset != 64 || second->payload_qwords != 0 ||
        !failed_with(d::read_gif_entry(gif, 64), d::e_stream_error::end) ||
        !failed_with(d::read_gif_entry(std::span(gif).first(47), 0), d::e_stream_error::truncated_payload) ||
        !failed_with(d::read_gif_entry(std::span(gif).first(15), 0), d::e_stream_error::truncated_tag))
    {
        return 5;
    }
    std::array<std::uint8_t, 96> dma{};
    put(dma, 0, 0x50000001u); // CALL: inline QWC=1, return 0x120
    put(dma, 4, 0x140u);
    put(dma, 32, 0x70000000u); // END
    put(dma, 64, 0x60000001u); // RET, inline QWC=1
    const auto call = d::read_dma_capture_entry(dma, 0x100u, 0x100u);
    if (!call || call->payload_offset != 16 || call->payload_size != 16 ||
        call->step.next_tag != 0x140u)
    {
        return 6;
    }
    const auto ret = d::read_dma_capture_entry(dma, 0x100u, 0x140u, call->step.stack);
    if (!ret || ret->step.next_tag != 0x120u || ret->step.stack.size != 0)
    {
        return 7;
    }
    const auto end = d::read_dma_capture_entry(dma, 0x100u, 0x120u, ret->step.stack);
    if (!end || !end->step.terminal || end->payload_size != 0 ||
        d::read_dma_capture_entry(dma, 0x100u, 0x160u) ||
        d::read_dma_capture_entry(std::span(dma).first(95), 0x100u, 0x140u, call->step.stack))
    {
        return 8;
    }
    // Complete immutable chain planning and independent publication.
    // Reuse CALL subroutine with a distinct return stack; not a cycle.
    std::array<std::uint8_t,96> chain{};
    put(chain,0,0x50000000u);
    put(chain,4,0x140u);
    put(chain,8,0x01000101u);
    put(chain,12,0x02000002u);
    put(chain,16,0x50000000u);
    put(chain,20,0x140u);
    put(chain,32,0x70000000u);
    put(chain,64,0x60000001u);
    put(chain,80,0x12345678u);
    put(chain,84,0xaabbccddu);
    d::s_vif1_chain_state start{0x105u,0u,0u,0x100u,{0xdeadbeefu,0x12345678u}};
    using tte = d::e_vif1_tte_policy;
    using outcome = d::e_deferred_dma_result;
    using error = d::e_vif1_chain_error;
    const auto plan = d::plan_vif1_chain(chain,0x100u,start,tte::disabled);
    if (!plan || plan->tags.size() != 5u || plan->bytes.size() != 32u ||
        plan->tags[0].tadr != 0x100u || plan->tags[1].tadr != 0x140u ||
        plan->tags[2].tadr != 0x110u || plan->tags[3].tadr != 0x140u ||
        plan->tags[4].tadr != 0x120u || plan->after.chcr != 0x70000005u ||
        plan->after.tadr != 0x130u || plan->after.madr != 0x130u ||
        plan->after.asr != std::array<std::uint32_t,2>{0x120u,0x12345678u} ||
        d::detail::stream_u32(plan->bytes,0u) != 0x12345678u ||
        d::detail::stream_u32(plan->bytes,16u) != 0x12345678u)
    {
        return 11;
    }
    for (const auto disposition : {outcome::pending,outcome::completed,
        outcome::rejected,outcome::cancelled})
    {
        const auto published = d::project_vif1_chain_publication(*plan,start,0x00020000u,disposition);
        const bool completed = disposition == outcome::completed;
        if (!published || published->channel != (completed ? plan->after : start) ||
            published->dstat != (completed ? 0x00020002u : 0x00020000u) ||
            published->disposition.publish_channel != completed ||
            published->disposition.latch_channel_irq != completed ||
            published->disposition.record_chain_rejection != (disposition == outcome::rejected) ||
            published->disposition.pending != (disposition == outcome::pending))
        {
            return 12;
        }
    }
    auto stale = start;
    stale.madr = 16u;
    if (d::project_vif1_chain_publication(*plan,stale,0u,outcome::completed) ||
        d::project_vif1_chain_publication(*plan,plan->after,0u,outcome::completed))
    {
        return 13;
    }
    const auto tag_limit = d::plan_vif1_chain(chain,0x100u,start,tte::disabled,4u);
    const auto byte_limit = d::plan_vif1_chain(chain,0x100u,start,tte::disabled,5u,31u);
    if (tag_limit || tag_limit.error() != error::tag_limit ||
        byte_limit || byte_limit.error() != error::byte_limit)
    {
        return 14;
    }
    start.chcr |= 0x40u;
    const auto high = d::plan_vif1_chain(chain,0x100u,start,tte::high64);
    const auto padded = d::plan_vif1_chain(chain,0x100u,start,tte::zero_padded_qword);
    if (!high || !padded || high->bytes.size() != 72u || padded->bytes.size() != 112u ||
        d::detail::stream_u32(high->bytes,0u) != 0x01000101u ||
        d::detail::stream_u32(high->bytes,4u) != 0x02000002u ||
        d::detail::stream_u32(high->bytes,16u) != 0x12345678u ||
        d::detail::stream_u64(padded->bytes,0u) != 0u ||
        d::detail::stream_u32(padded->bytes,8u) != 0x01000101u ||
        d::detail::stream_u32(padded->bytes,32u) != 0x12345678u ||
        d::plan_vif1_chain(chain,0x100u,start,tte::disabled))
    {
        return 15;
    }
    // TIE terminates at the IRQ tag even if the CALL target is valid.
    start.chcr = 0x185u;
    put(chain,0,0xd0000000u);
    const auto tie = d::plan_vif1_chain(chain,0x100u,start,tte::disabled);
    if (!tie || tie->tags.size() != 1u || tie->after.tadr != 0x140u ||
        tie->after.asr[0] != 0x110u || (tie->after.chcr & 0x30u) != 0x10u)
    {
        return 16;
    }
    start.chcr = 0x105u;
    put(chain,0,0x20000000u);
    put(chain,4,0x100u);
    const auto cyclic_plan = d::plan_vif1_chain(chain,0x100u,start,tte::disabled);
    put(chain,0,0x40000000u);
    const auto refs = d::plan_vif1_chain(chain,0x100u,start,tte::disabled);
    if (cyclic_plan || cyclic_plan.error() != error::cyclic_chain ||
        refs || refs.error() != error::unsupported_stall)
    {
        return 17;
    }
    // PATH1/2/3 state is independent. A partial REGLIST cannot
    // be interleaved, and its final high half is not another item.
    std::array<std::uint8_t,48> reglist{};
    put(reglist,0u,0x8003u);
    put(reglist,4u,0x14000000u);
    put(reglist,8u,0x5u);
    put(reglist,16u,11u);
    put(reglist,24u,22u);
    put(reglist,32u,33u);
    put(reglist,40u,0xdeadbeefu);
    std::array<std::uint8_t,16> empty_tag{};
    put(empty_tag,0u,0x8000u);
    d::s_gif_context gif_context{};
    using gif_event = d::e_gif_event;
    using boundary = d::e_gif_boundary;
    using gif_error = d::e_gif_batch_error;
    const std::array<d::s_gif_segment,1> prefix{{{1u,std::span(reglist).first(32u)}}};
    const auto partial = d::plan_gif_batch(gif_context,prefix);
    if (!partial || partial->events.size() != 3u ||
        partial->after.paths[0].consumed != 2u || !partial->after.paths[0].active ||
        partial->events[1].descriptor != 5u || partial->events[2].low != 22u ||
        d::project_gif_acceptance(*partial,gif_context,false) != gif_context)
    {
        return 18;
    }
    gif_context = *d::project_gif_acceptance(*partial,gif_context,true);
    const std::array<d::s_gif_segment,1> other_path{{{2u,empty_tag}}};
    const auto conflict = d::plan_gif_batch(gif_context,other_path);
    if (conflict || conflict.error() != gif_error::path_conflict ||
        d::project_gif_acceptance(*partial,gif_context,true))
    {
        return 19;
    }
    const std::array<d::s_gif_segment,2> finish{{
        {1u,std::span(reglist).subspan(32u)},{2u,empty_tag}}};
    const auto finished = d::plan_gif_batch(gif_context,finish,boundary::eop);
    if (!finished || finished->events.size() != 4u ||
        finished->events[0].low != 33u || finished->events[0].kind != gif_event::reglist ||
        finished->events[1].kind != gif_event::packet_end ||
        finished->events[2].path != 2u || finished->events[2].byte_offset != 16u ||
        finished->after != d::s_gif_context{})
    {
        return 20;
    }
    // A zero-loop non-EOP tag releases the tag boundary, not the
    // stricter packet boundary. Neither candidate is hardware timing.
    std::array<std::uint8_t,16> no_eop{};
    const std::array<d::s_gif_segment,2> switches{{{1u,no_eop},{2u,empty_tag}}};
    const auto tag_switch = d::plan_gif_batch({},switches,boundary::tag);
    const auto eop_switch = d::plan_gif_batch({},switches,boundary::eop);
    if (!tag_switch || !tag_switch->after.paths[0].packet_open ||
        eop_switch || eop_switch.error() != gif_error::path_conflict)
    {
        return 21;
    }
    // PACKED PRE and descriptor cycling across a batch boundary;
    // IMAGE/IMAGE2 ignore NREG and produce raw qword events.
    for (unsigned flg = 0u; flg < 4u; ++flg)
    {
        std::array<std::uint8_t,48> raw_gif{};
        put(raw_gif,0u,0x8001u);
        put(raw_gif,4u,0x20004000u | (flg << 26u) | (7u << 15u));
        put(raw_gif,8u,0x21u);
        put(raw_gif,16u,0x12345678u);
        put(raw_gif,24u,0xaabbccddu);
        put(raw_gif,32u,0x87654321u);
        const auto length = flg == 0u ? 48u : 32u;
        const std::array<d::s_gif_segment,1> segments{{{3u,std::span(raw_gif).first(length)}}};
        const auto result = d::plan_gif_batch({},segments);
        if (!result || result->after != d::s_gif_context{} ||
            result->events.back().kind != gif_event::packet_end)
        {
            return 22;
        }
        if (flg == 0u)
        {
            if (result->events.size() != 5u || result->events[1].kind != gif_event::primitive ||
                result->events[1].low != 7u || result->events[2].descriptor != 1u ||
                result->events[3].descriptor != 2u)
            {
                return 23;
            }
        }
        else if (flg == 1u)
        {
            if (result->events.size() != 4u || result->events[2].descriptor != 2u ||
                result->events[2].byte_offset != 24u)
            {
                return 24;
            }
        }
        else if (result->events.size() != 3u || result->events[1].kind != gif_event::image ||
            result->events[1].high != 0xaabbccddu)
        {
            return 25;
        }
        d::s_gif_context masked{};
        masked.path3_masked = true;
        const auto blocked = d::plan_gif_batch(masked,segments);
        const auto limited = d::plan_gif_batch({},segments,boundary::tag,1u);
        if (blocked || blocked.error() != gif_error::path3_masked ||
            limited || limited.error() != gif_error::limit)
        {
            return 26;
        }
    }
    // Independently constructed graphics submission shapes: PATH3 image
    // followed by TEXFLUSH and FINISH, and a distinct PATH2 SIGNAL.
    // These are stream observations, not rendering completion events.
    std::array<std::uint8_t,80> upload{};
    put(upload,0u,1u); // one IMAGE qword, non-EOP
    put(upload,4u,0x08000000u);
    put(upload,16u,0x11223344u);
    put(upload,32u,0x8002u); // two PACKED A+D writes, EOP
    put(upload,36u,0x10000000u);
    put(upload,40u,0xeu);
    put(upload,56u,0x3fu); // TEXFLUSH address in high half
    put(upload,72u,0x61u); // FINISH address in high half
    std::array<std::uint8_t,32> signal{};
    put(signal,0u,0x8001u);
    put(signal,4u,0x10000000u);
    put(signal,8u,0xeu);
    put(signal,16u,0x12340001u);
    put(signal,20u,0xffffffffu);
    put(signal,24u,0x60u);
    const std::array<d::s_gif_segment,2> submissions{{
        {3u,upload},{2u,signal}}};
    const auto submitted = d::plan_gif_batch({},submissions,boundary::eop);
    if (!submitted || submitted->events.size()!=9u ||
        submitted->events[1].kind!=gif_event::image ||
        submitted->events[1].low!=0x11223344u ||
        submitted->events[3].kind!=gif_event::packed ||
        submitted->events[3].descriptor!=0xeu || submitted->events[3].high!=0x3fu ||
        submitted->events[4].kind!=gif_event::packed || submitted->events[4].high!=0x61u ||
        submitted->events[5].kind!=gif_event::packet_end ||
        submitted->events[7].kind!=gif_event::packed || submitted->events[7].path!=2u ||
        submitted->events[7].high!=0x60u || submitted->events[7].low!=0xffffffff12340001ull ||
        submitted->events[8].kind!=gif_event::packet_end || submitted->after!=d::s_gif_context{})
    {
        return 27;
    }
    const std::array<d::s_gif_segment,1> image_only{{{3u,std::span(upload).first(32u)}}};
    const auto uploaded = d::plan_gif_batch({},image_only,boundary::eop);
    if (!uploaded || !uploaded->after.paths[2].packet_open ||
        d::plan_gif_batch(uploaded->after,std::span(submissions).last(1),boundary::eop) ||
        d::project_gif_acceptance(*uploaded,{},false)!=d::s_gif_context{})
    {
        return 28;
    }
    if (argc == 5)
    {
        const auto write = [](const char* path, std::span<const std::uint8_t> bytes)
        {
            std::ofstream stream(path, std::ios::binary);
            stream.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            return static_cast<bool>(stream);
        };
        std::array<std::uint8_t, 16> cyclic{};
        put(cyclic, 0, 0x20000000u);
        put(cyclic, 4, 0x100u);
        if (!write(argv[1], vif) || !write(argv[2], gif) || !write(argv[3], dma) ||
            !write(argv[4], cyclic))
        {
            return 9;
        }
    }
    else if (argc != 1)
    {
        return 10;
    }
    return 0;
}
