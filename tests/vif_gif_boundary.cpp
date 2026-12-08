#include <ee_reference/vif_gif_boundary.hpp>
#include <ee_reference/dma_execution.hpp>
#include <ee_reference/device_irq_sequence.hpp>

#include <algorithm>

namespace d=ee_reference::devices;
using disposition=d::e_vif_external_disposition;
using event=d::e_gif_event;

template<std::size_t n>
void put(std::array<std::uint8_t,n>& bytes,std::size_t offset,std::uint64_t word,unsigned width)
{
    for (unsigned i=0u;i<width;++i)
    {
        bytes[offset+i]=static_cast<std::uint8_t>(word>>(8u*i));
    }
}

int main()
{
    // Two one-qword VIF frames carry a single two-qword PACKED GIF
    // packet. A NOP suffix is deliberately outside both receipts.
    std::array<std::uint8_t,44> bytes{};
    put(bytes,0u,0x50000001u,4u);
    put(bytes,4u,0x1000000000008001ULL,8u);
    put(bytes,12u,5u,8u);
    put(bytes,20u,0x51000001u,4u);
    put(bytes,24u,0x1122334455667788ULL,8u);
    put(bytes,32u,0xaabbccddeeff0011ULL,8u);
    const d::s_vif_packet_state vif{};
    for (std::size_t split=0u;split<=bytes.size();++split)
    {
        d::c_vif_transport transport(d::e_vif_unit::vif1);
        d::s_gif_context gif{};
        if (!transport.append(std::span(bytes).first(split)) ||
            (split<20u && transport.front(vif)) ||
            !transport.append(std::span(bytes).subspan(split)))
        {
            return 1;
        }
        const auto first=transport.front(vif);
        if (!first || first->bytes!=20u)
        {
            return 2;
        }
        for (auto status:{disposition::pending,disposition::rejected,disposition::cancelled})
        {
            const auto result=d::settle_vif_direct(transport,vif,*first,gif,status);
            if (!result || result->published || !result->candidate ||
                result->candidate->events.size()!=1u ||
                gif!=d::s_gif_context{} || transport.stream_offset()!=0u)
            {
                return 3;
            }
        }
        const auto accepted=d::settle_vif_direct(transport,vif,*first,gif,disposition::accepted);
        if (!accepted || !accepted->published || accepted->command!=0x50u ||
            !gif.paths[1].active || !gif.paths[1].packet_open ||
            transport.stream_offset()!=20u ||
            d::settle_vif_direct(transport,vif,*first,gif,disposition::accepted))
        {
            return 4;
        }
        const auto second=transport.front(vif);
        if (!second || second->raw!=0x51000001u)
        {
            return 5;
        }
        const auto complete=d::settle_vif_direct(transport,vif,*second,gif,disposition::accepted);
        if (!complete || !complete->published || complete->command!=0x51u ||
            !complete->candidate || complete->candidate->events.size()!=2u ||
            complete->candidate->events[0].kind!=event::packed ||
            complete->candidate->events[0].descriptor!=5u ||
            complete->candidate->events[0].low!=0x1122334455667788ULL ||
            complete->candidate->events[1].kind!=event::packet_end ||
            gif.paths[1].active || gif.paths[1].packet_open ||
            transport.stream_offset()!=40u || transport.pending_bytes().size()!=4u)
        {
            return 6;
        }
    }

    d::c_vif_transport blocked(d::e_vif_unit::vif1);
    if (!blocked.append(std::span(bytes).first(20u)))
    {
        return 7;
    }
    const auto frame=blocked.front(vif);
    d::s_gif_context occupied{};
    occupied.paths[0]={0x1000000000008001ULL,0u,0u,true,true};
    const auto prior=occupied;
    const auto conflict=d::settle_vif_direct(blocked,vif,*frame,occupied,disposition::accepted);
    if (!conflict || conflict->published || conflict->gif_error!=d::e_gif_batch_error::path_conflict ||
        occupied!=prior || blocked.stream_offset()!=0u)
    {
        return 8;
    }
    d::s_gif_context masked{};
    masked.path3_masked=true;
    const auto path2=d::settle_vif_direct(blocked,vif,*frame,masked,disposition::accepted);
    if (!path2 || !path2->published || !masked.path3_masked)
    {
        return 9;
    }
    d::c_vif_transport wrong_unit(d::e_vif_unit::vif0);
    d::c_vif_transport irq(d::e_vif_unit::vif1);
    if (!wrong_unit.append(std::span(bytes).first(20u)))
    {
        return 10;
    }
    bytes[3]=0xd0u;
    if (!irq.append(std::span(bytes).first(20u)))
    {
        return 10;
    }
    const auto wrong=wrong_unit.front(vif);
    const auto interrupted=irq.front(vif);
    d::s_gif_context unchanged{};
    if (!wrong || !interrupted ||
        d::settle_vif_direct(wrong_unit,vif,*wrong,unchanged,disposition::accepted) ||
        d::settle_vif_direct(irq,vif,*interrupted,unchanged,disposition::accepted) ||
        unchanged!=d::s_gif_context{} || irq.stream_offset()!=0u)
    {
        return 11;
    }
    // Original complete flat source chain: END tag and three payload
    // qwords. The explicit completion receipt is still independent of
    // GIF EOP and retirement of all local VIF commands.
    bytes[3]=0x50u;
    std::array<std::uint8_t,64> capture{};
    put(capture,0u,0x70000003u,8u);
    std::copy(bytes.begin(),bytes.end(),capture.begin()+16u);
    const d::s_vif1_chain_state channel{0x105u,0u,0u,0x1000u,{}};
    const auto chain=d::plan_vif1_chain(capture,0x1000u,channel,d::e_vif1_tte_policy::disabled);
    if (!chain || chain->bytes.size()!=48u || chain->tags.size()!=1u)
    {
        return 12;
    }
    d::c_vif_transport stream(d::e_vif_unit::vif1);
    d::s_gif_context cursor{};
    auto context=vif;
    if (!stream.append(chain->bytes))
    {
        return 13;
    }
    for (unsigned n=0u;n<2u;++n)
    {
        const auto receipt=stream.front(context);
        if (!receipt)
        {
            return 14;
        }
        const auto settled=d::settle_vif_direct(stream,context,*receipt,cursor,disposition::accepted);
        if (!settled || !settled->published)
        {
            return 15;
        }
    }
    std::array<d::t_vif_vector,1024> data{};
    std::array<d::t_vif_micro_pair,2048> micro{};
    if (cursor.paths[1].packet_open ||
        !stream.retire_local(context,data,micro) ||
        !stream.retire_local(context,data,micro) || !stream.pending_bytes().empty())
    {
        return 16;
    }
    constexpr std::uint32_t dstat=0x20000u;
    using completion=d::e_deferred_dma_result;
    for (auto outcome:{completion::pending,completion::rejected,completion::cancelled})
    {
        const auto projected=d::project_vif1_chain_publication(*chain,channel,dstat,outcome);
        if (!projected || projected->channel!=channel || projected->dstat!=dstat)
        {
            return 17;
        }
    }
    const auto complete=d::project_vif1_chain_publication(*chain,channel,dstat,completion::completed);
    if (!complete || (complete->channel.chcr&0x100u)!=0u || complete->dstat!=0x20002u ||
        d::project_vif1_chain_publication(*chain,complete->channel,dstat,completion::completed))
    {
        return 18;
    }
    const d::s_device_irq_snapshot irq_state{0x10801u,0u,0u,0u,{0u,0u},complete->dstat};
    const auto line=d::observe_device_irq_event(irq_state,d::e_device_irq_event::status_snapshot,
        irq_state.status,d::e_device_irq_policy::documented_dmac);
    if (!line || line->eligible!=0x800u)
    {
        return 19;
    }
    return 0;
}
