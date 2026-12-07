#include <ee_reference/device_streams.hpp>
#include <ee_reference/vif_transport.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <span>
#include <vector>

namespace d = ee_reference::devices;

void put(std::span<std::uint8_t> bytes,std::size_t offset,std::uint32_t value)
{
    for (unsigned i=0u;i<4u;++i)
    {
        bytes[offset+i]=static_cast<std::uint8_t>(value>>(8u*i));
    }
}

void append_word(std::vector<std::uint8_t>& bytes,std::uint32_t value)
{
    const auto offset=bytes.size();
    bytes.resize(offset+4u);
    put(bytes,offset,value);
}

bool vif_cycle_sequences()
{
    constexpr std::array<unsigned,5> counts{0u,1u,2u,7u,255u};
    constexpr std::array<unsigned,5> cycles{0u,1u,2u,7u,255u};
    constexpr std::array<unsigned,16> widths{4u,2u,1u,0u,8u,4u,2u,0u,12u,6u,3u,0u,16u,8u,4u,2u};
    for (auto cl:cycles)
    {
        for (auto wl:cycles)
        {
            for (auto num:counts)
            {
                for (unsigned fmt=0u;fmt<widths.size();++fmt)
                {
                    const unsigned period=wl==0u?256u:wl;
                    unsigned vectors{};
                    for (unsigned i=0u;i<(num==0u?256u:num);++i)
                    {
                        vectors+=period<=cl || i%period<cl?1u:0u;
                    }
                    const auto words=(vectors*widths[fmt]+3u)/4u;
                    std::vector<std::uint8_t> bytes;
                    append_word(bytes,0x01000000u|(wl<<8u)|cl);
                    append_word(bytes,((0x60u|fmt)<<24u)|(num<<16u));
                    bytes.resize(8u+4u*words);
                    append_word(bytes,0u);
                    const auto cycle=d::read_vif_entry(bytes,0u);
                    if (!cycle || cycle->next_offset!=4u || !cycle->next_cycle ||
                        cycle->next_cycle->cl!=cl || cycle->next_cycle->wl!=wl)
                    {
                        return false;
                    }
                    const auto no_cycle=d::read_vif_entry(bytes,4u);
                    if (no_cycle || no_cycle.error()!=d::e_stream_error::unknown_payload)
                    {
                        return false;
                    }
                    const auto entry=d::read_vif_entry(bytes,4u,cycle->next_cycle);
                    if (widths[fmt]==0u)
                    {
                        if (entry || entry.error()!=d::e_stream_error::unknown_payload)
                        {
                            return false;
                        }
                        continue;
                    }
                    if (!entry || entry->payload.words!=words ||
                        entry->payload.consumed_vectors!=vectors || entry->next_offset!=8u+words*4u)
                    {
                        return false;
                    }
                    const auto next=d::read_vif_entry(bytes,entry->next_offset,entry->next_cycle);
                    if (!next || next->code.raw!=0u || next->next_offset!=bytes.size())
                    {
                        return false;
                    }
                    const auto short_entry=d::read_vif_entry(std::span(bytes).first(entry->next_offset-1u),
                        4u,cycle->next_cycle);
                    if (short_entry || short_entry.error()!=(words==0u?d::e_stream_error::truncated_tag:
                        d::e_stream_error::truncated_payload))
                    {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

bool fragmented_vif()
{
    // Two local commands, an external DIRECT, a local suffix. Every
    // split point, plus one-byte delivery, must give the same result.
    std::vector<std::uint8_t> bytes;
    append_word(bytes,0x01000101u);
    append_word(bytes,0x4a0207ffu); // MPG 2, wraps VIF1 micro-memory
    for (auto word:{0x12345678u,0x87654321u,0x11111111u,0x22222222u})
    {
        append_word(bytes,word);
    }
    append_word(bytes,0x50000001u);
    for (unsigned i=0u;i<4u;++i)
    {
        append_word(bytes,0xabcdef00u+i);
    }
    append_word(bytes,0x07001234u);
    for (std::size_t split=0u;split<=bytes.size()+1u;++split)
    {
        d::c_vif_transport queue(d::e_vif_unit::vif1,bytes.size());
        d::s_vif_packet_state context{};
        std::array<d::t_vif_vector,1024> data{};
        std::array<d::t_vif_micro_pair,2048> micro{};
        std::size_t supplied{},retired{};
        constexpr std::array<std::size_t,4> starts{0u,4u,24u,44u};
        constexpr std::array<std::size_t,4> lengths{4u,20u,20u,4u};
        for (;supplied<bytes.size() || retired<starts.size();)
        {
            if (supplied<bytes.size())
            {
                const auto count=split==bytes.size()+1u?1u:
                    supplied==0u && split!=0u?split:bytes.size()-supplied;
                if (!queue.append(std::span(bytes).subspan(supplied,count)))
                {
                    return false;
                }
                supplied+=count;
            }
            const auto before=queue.stream_offset();
            if (retired==starts.size())
            {
                return false;
            }
            const auto frame=queue.front(context);
            if (!frame)
            {
                if (supplied==bytes.size() || queue.stream_offset()!=before)
                {
                    return false;
                }
                continue;
            }
            if (frame->stream_offset!=starts[retired] || frame->bytes!=lengths[retired])
            {
                return false;
            }
            if (retired==2u)
            {
                const auto pending=std::vector<std::uint8_t>(queue.pending_bytes().begin(),queue.pending_bytes().end());
                auto wrong=*frame;
                ++wrong.stream_offset;
                if (queue.retire_local(context,data,micro) ||
                    queue.settle_external(wrong,context,d::e_vif_external_disposition::accepted))
                {
                    return false;
                }
                for (auto disposition:{d::e_vif_external_disposition::pending,
                    d::e_vif_external_disposition::rejected,d::e_vif_external_disposition::cancelled})
                {
                    if (!queue.settle_external(*frame,context,disposition) ||
                        queue.stream_offset()!=before || !std::ranges::equal(queue.pending_bytes(),pending))
                    {
                        return false;
                    }
                }
                if (!queue.settle_external(*frame,context,d::e_vif_external_disposition::accepted) ||
                    queue.settle_external(*frame,context,d::e_vif_external_disposition::accepted))
                {
                    return false;
                }
            }
            else if (!queue.retire_local(context,data,micro))
            {
                return false;
            }
            if (queue.stream_offset()!=starts[retired]+lengths[retired] ||
                queue.pending_bytes().size()!=supplied-queue.stream_offset())
            {
                return false;
            }
            ++retired;
        }
        if (!context.unpack.cycle || context.unpack.cycle->cl!=1u || context.unpack.cycle->wl!=1u ||
            micro[2047]!=d::t_vif_micro_pair{0x12345678u,0x87654321u} ||
            micro[0]!=d::t_vif_micro_pair{0x11111111u,0x22222222u} ||
            context.mark!=0x1234u || !context.mark_pending || !queue.pending_bytes().empty())
        {
            return false;
        }
    }
    return true;
}

bool dma_sequences()
{
    constexpr std::uint32_t base=0x100u;
    std::array<std::uint8_t,96> bytes{};
    // CALL, nested CALL, RET, RET, END, in deliberately non-linear order.
    put(bytes,0u,0x50000000u); put(bytes,4u,0x120u);
    put(bytes,16u,0x70000000u);
    put(bytes,32u,0x50000000u); put(bytes,36u,0x140u);
    put(bytes,48u,0x60000000u);
    put(bytes,64u,0x60000000u);
    constexpr std::array<std::uint32_t,5> pcs{0x100u,0x120u,0x140u,0x130u,0x110u};
    constexpr std::array<unsigned,5> depths{1u,2u,1u,0u,0u};
    d::s_dma_stack stack{};
    for (std::size_t i=0u;i<pcs.size();++i)
    {
        const auto entry=d::read_dma_capture_entry(bytes,base,pcs[i],stack);
        if (!entry || entry->step.stack.size!=depths[i] ||
            entry->step.terminal!=(i==pcs.size()-1u) || entry->payload_size!=0u ||
            (i+1u<pcs.size() && entry->step.next_tag!=pcs[i+1u]))
        {
            return false;
        }
        stack=entry->step.stack;
    }
    stack.size=2u;
    const auto full=d::read_dma_capture_entry(bytes,base,base,stack);
    if (full || full.error().step_error!=d::e_dma_error::stack_overflow)
    {
        return false;
    }
    stack.size=3u;
    const auto bad=d::read_dma_capture_entry(bytes,base,base,stack);
    if (bad || bad.error().step_error!=d::e_dma_error::invalid_stack)
    {
        return false;
    }
    const auto wrap=d::read_dma_capture_entry(bytes,0xfffffff0u,0xfffffff0u);
    if (wrap || wrap.error().code!=d::e_dma_capture_error::invalid_range)
    {
        return false;
    }
    const auto end=d::read_dma_capture_entry(std::span(bytes).first(16u),0xfffffff0u,0xfffffff0u);
    return !end && end.error().step_error==d::e_dma_error::overflow;
}

bool gif_sequences()
{
    for (unsigned a=0u;a<4u;++a)
    {
        for (unsigned b=0u;b<4u;++b)
        {
            std::vector<std::uint8_t> bytes;
            std::array<std::size_t,3> boundaries{};
            unsigned k{};
            for (auto format:{a,b})
            {
                const auto offset=bytes.size();
                // Three loops, three registers: odd REGLIST rounding.
                const unsigned qwc=format==0u?9u:format==1u?5u:3u;
                bytes.resize(offset+16u+qwc*16u);
                put(bytes,offset,0x8003u);
                put(bytes,offset+4u,(format<<26u)|(3u<<28u));
                boundaries[++k]=bytes.size();
            }
            for (std::size_t limit=0u;limit<=bytes.size();++limit)
            {
                for (std::size_t i=0u;i<2u && boundaries[i]<=limit;++i)
                {
                    const auto entry=d::read_gif_entry(std::span(bytes).first(limit),boundaries[i]);
                    if (limit>=boundaries[i+1u])
                    {
                        if (!entry || !entry->tag.eop || entry->next_offset!=boundaries[i+1u])
                        {
                            return false;
                        }
                    }
                    else
                    {
                        const auto remain=limit-boundaries[i];
                        const auto want=remain==0u?d::e_stream_error::end:
                            remain<16u?d::e_stream_error::truncated_tag:d::e_stream_error::truncated_payload;
                        if (entry || entry.error()!=want)
                        {
                            return false;
                        }
                    }
                }
            }
        }
    }
    return true;
}

int main()
{
    if (!vif_cycle_sequences())
    {
        std::cerr<<"VIF cycle sequences\n";
        return 1;
    }
    if (!fragmented_vif())
    {
        std::cerr<<"VIF fragmented sequence\n";
        return 2;
    }
    if (!dma_sequences())
    {
        std::cerr<<"DMA sequence\n";
        return 3;
    }
    if (!gif_sequences())
    {
        std::cerr<<"GIF sequences\n";
        return 4;
    }
    std::cout<<"2000 VIF cycle/format combinations, 50 fragmentation schedules, 16 GIF pairs and nested DMA controls\n";
    return 0;
}
