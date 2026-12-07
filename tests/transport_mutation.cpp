#include <ee_reference/device_streams.hpp>
#include <ee_reference/ps2gdb_payload.hpp>
#include <ee_reference/vutrace.hpp>

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace d = ee_reference::devices;
namespace a = ee_reference::analysis;

template<std::size_t t_size>
void put(std::array<std::uint8_t,t_size>& bytes, std::size_t offset, std::uint32_t value)
{
    for (unsigned i = 0; i < 4u; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

int main()
{
    // Fixed commands: the counts below are independent of vif_payload.
    std::array<std::uint8_t,4> vif{};
    for (unsigned num : {0u,1u,2u,255u})
    {
        for (unsigned command : {0u,0x20u,0x30u,0x31u,0x4au,0x50u,0x51u,0x6cu})
        {
            for (unsigned irq : {0u,1u})
            {
                const unsigned expanded = num == 0u ? 256u : num;
                const unsigned words = command == 0x20u ? 1u :
                    command == 0x30u || command == 0x31u ? 4u :
                    command == 0x4au ? expanded * 2u :
                    command == 0x50u || command == 0x51u ? 8u :
                    command == 0x6cu ? expanded * 4u : 0u;
                const auto extent = std::size_t{4u} + words * 4u;
                std::vector<std::uint8_t> bytes(extent);
                put(vif,0u,(irq << 31u) | (command << 24u) | (num << 16u) | 2u);
                std::copy_n(vif.begin(),4u,bytes.begin());
                for (std::size_t size = 0; size <= extent; ++size)
                {
                    const auto result = d::read_vif_entry(std::span(bytes).first(size),0u,d::s_vif_cycle{1u,1u});
                    if (size == extent)
                    {
                        if (!result || result->next_offset != extent || result->payload.words != words ||
                            result->code.irq != (irq != 0u))
                        {
                            return 1;
                        }
                    }
                    else
                    {
                        using e = d::e_stream_error;
                        const auto expected = size == 0u ? e::end : size < 4u ? e::truncated_tag : e::truncated_payload;
                        if (result || result.error() != expected)
                        {
                            return 2;
                        }
                    }
                }
            }
        }
    }
    // Flat capture: every tag ID, small QWC, TIE and IRQ combinations.
    std::array<std::uint8_t,96> dma{};
    for (unsigned id = 0; id < 8u; ++id)
    {
        for (unsigned qwc = 0; qwc <= 4u; ++qwc)
        {
            for (unsigned irq : {0u,1u})
            {
                for (bool tie : {false,true})
                {
                    put(dma,0u,(irq << 31u) | (id << 28u) | qwc);
                    put(dma,4u,0x120u);
                    const bool external = id == 0u || id == 3u || id == 4u;
                    const std::size_t offset = external ? 32u : 16u;
                    const std::size_t extent = qwc == 0u ? 16u : offset + qwc * 16u;
                    for (std::size_t size = 0; size <= dma.size(); ++size)
                    {
                        const auto result = d::read_dma_capture_entry(std::span(dma).first(size),0x100u,0x100u,{},tie);
                        if (size >= extent)
                        {
                            if (!result || result->payload_size != qwc * 16u ||
                                result->payload_offset != (qwc == 0u ? 0u : offset) ||
                                result->step.terminal != (id == 0u || id == 6u || id == 7u || (tie && irq != 0u)))
                            {
                                return 3;
                            }
                        }
                        else
                        {
                            using e = d::e_dma_capture_error;
                            const auto expected = size < 16u ? e::tag_outside_range : e::payload_outside_range;
                            if (result || result.error().code != expected)
                            {
                                return 4;
                            }
                        }
                    }
                }
            }
        }
    }
    // VUTR complete initial images; mutate register index and memory patch
    // address exhaustively after the first valid snapshot.
    std::vector<std::uint8_t> trace{'V','U','T','R',3,0,0,0,'R'};
    trace.resize(trace.size() + 67u * 16u);
    trace.push_back('M');
    trace.resize(trace.size() + 16384u);
    trace.push_back('I');
    trace.resize(trace.size() + 16384u);
    trace.push_back('P');
    const auto prefix = trace.size();
    trace.insert(trace.end(),{'r',0u});
    trace.resize(trace.size() + 16u);
    trace.push_back('P');
    using ve = d::e_vutrace_error;
    for (unsigned index = 0; index < 256u; ++index)
    {
        trace[prefix + 1u] = static_cast<std::uint8_t>(index);
        auto reader = d::c_vutrace_reader::open(trace);
        if (!reader || reader->next() != true)
        {
            return 5;
        }
        const auto result = reader->next();
        if (index < 67u ? result != true : result || result.error().code != ve::register_index)
        {
            return 6;
        }
        if (index >= 67u)
        {
            const auto failed = reader->next();
            if (failed || failed.error().code != ve::failed_reader)
            {
                return 7;
            }
        }
    }
    trace.resize(prefix);
    trace.insert(trace.end(),{'m',0u,0u,1u,2u,3u,4u,'P'});
    for (unsigned address = 0; address < 65536u; ++address)
    {
        trace[prefix + 1u] = static_cast<std::uint8_t>(address);
        trace[prefix + 2u] = static_cast<std::uint8_t>(address >> 8u);
        auto reader = d::c_vutrace_reader::open(trace);
        if (!reader || reader->next() != true)
        {
            return 8;
        }
        const auto result = reader->next();
        if (address <= 16380u)
        {
            if (result != true || reader->snapshot().data[address] != 1u ||
                reader->snapshot().data[address + 3u] != 4u)
            {
                return 9;
            }
        }
        else if (result || result.error().code != ve::memory_range)
        {
            return 10;
        }
    }
    // All byte values at one hex position, and every incomplete prefix.
    std::string payload(1440u,'0');
    using ge = a::e_ps2gdb_payload_error;
    for (unsigned byte = 0; byte < 256u; ++byte)
    {
        payload[0] = static_cast<char>(byte);
        const unsigned nibble = byte >= '0' && byte <= '9' ? byte - '0' :
            byte >= 'A' && byte <= 'F' ? byte - 'A' + 10u :
            byte >= 'a' && byte <= 'f' ? byte - 'a' + 10u : 16u;
        const auto result = a::decode_ps2gdb_payload(payload);
        if (nibble < 16u ? !result || (*result)[0] != nibble * 16u : result || result.error() != ge::non_hex)
        {
            return 11;
        }
    }
    payload[0] = '0';
    for (std::size_t size = 0; size < payload.size(); ++size)
    {
        const auto result = a::decode_ps2gdb_payload(std::string_view(payload).substr(0u,size));
        if (result || result.error() != ge::extent)
        {
            return 12;
        }
    }
    return 0;
}
