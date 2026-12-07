#include <ee_reference/device_streams.hpp>
#include <ee_reference/ee_flow.hpp>
#include <ee_reference/elf.hpp>
#include <ee_reference/vu_flow.hpp>

#include <array>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <span>
#include <set>

namespace ee = ee_reference;
namespace a = ee_reference::analysis;
namespace d = ee_reference::devices;
namespace elf = ee_reference::elf;

// Explicit fixed seed and unsigned arithmetic: identical corpus on both hosts.
struct s_generator
{
    std::uint32_t m_state = 0x81741802u;

    std::uint32_t next()
    {
        m_state ^= m_state << 13u;
        m_state ^= m_state >> 17u;
        m_state ^= m_state << 5u;
        return m_state;
    }
};

void put(std::span<std::uint8_t> bytes,std::size_t offset,std::uint32_t value)
{
    for (unsigned i = 0u; i < 4u; ++i)
    {
        bytes[offset+i] = static_cast<std::uint8_t>(value >> (i*8u));
    }
}

bool valid_decoder(std::uint32_t word)
{
    // Independent ordered table selection; check full identity and raw value,
    // including scalar precedence and unknown status, not architectural legality.
    const ee::s_instruction* first = nullptr;
    for (const auto domain : {ee::e_domain::r5900,ee::e_domain::cop2_macro})
    {
        for (const auto& row : ee::all_instructions())
        {
            if (row.domain == domain && (word & row.mask) == row.value)
            {
                first = &row;
                break;
            }
        }
        if (first != nullptr)
        {
            break;
        }
    }
    const auto decoded = ee::decode_ee(word);
    return decoded.raw == word && decoded.instruction == first &&
        (decoded.status == ee::e_selector_status::unknown) == (first == nullptr);
}

bool check_ee(s_generator& gen,std::uint32_t base,std::size_t bound)
{
    constexpr std::array<std::uint32_t,8> templates{
        0u,0x10000000u,0x50220000u,0x08000000u,0x0c000000u,
        0x03e00008u,0x0320f809u,0x0000000cu};
    std::array<std::optional<std::uint32_t>,32> words{};
    for (auto& slot : words)
    {
        const auto kind = gen.next()%10u;
        const auto raw = gen.next();
        if (kind < templates.size())
        {
            auto word = templates[kind];
            if (kind == 1u || kind == 2u)
            {
                word |= raw & 31u;
            }
            else if (kind == 3u || kind == 4u)
            {
                word |= ((base + (raw%32u)*4u)>>2u)&0x03ffffffu;
            }
            slot = word;
        }
        else if (kind == 8u)
        {
            slot = raw;
        }
    }
    const auto lookup = [&](std::uint32_t pc) -> std::optional<std::uint32_t>
    {
        const auto offset = pc-base; // modular address space, including wrap
        if (offset%4u != 0u || offset/4u >= words.size())
        {
            return {};
        }
        return words[offset/4u];
    };
    for (const auto policy : {a::e_ee_flow_policy::direct_edges,
                              a::e_ee_flow_policy::intraprocedural_candidates})
    {
        std::size_t reads{};
        const auto graph = a::inspect_ee_flow(base,[&](std::uint32_t pc)
        {
            ++reads;
            return lookup(pc);
        },{},bound,policy);
        if (reads > 2u*bound)
        {
            return false;
        }
        if (!graph)
        {
            if (graph.error() != a::e_ee_flow_error::node_limit)
            {
                return false;
            }
            continue;
        }
        if (graph->entry != base || graph->nodes.empty() || graph->nodes.size() > bound)
        {
            return false;
        }
        std::set<std::uint32_t> pcs;
        for (const auto& node : graph->nodes)
        {
            if (node.pc%4u != 0u || !pcs.insert(node.pc).second ||
                node.word != lookup(node.pc))
            {
                return false;
            }
            if (node.delay_pc && (*node.delay_pc != node.pc+4u ||
                node.delay_word != lookup(*node.delay_pc)))
            {
                return false;
            }
        }
        for (const auto& node : graph->nodes)
        {
            for (const auto& edge : node.successors)
            {
                if (edge.target%4u != 0u ||
                    (a::traversed_ee_edge(edge.kind,policy) && !pcs.contains(edge.target)))
                {
                    return false;
                }
            }
        }
    }
    return true;
}

bool check_vu(s_generator& gen,ee::e_vu_unit unit,std::size_t bound)
{
    const auto extent = unit == ee::e_vu_unit::vu0 ? 4096u : 16384u;
    const auto start = extent-8u;
    std::array<std::optional<a::s_vu_words>,32> words{};
    constexpr std::array<std::uint32_t,5> lower{0x8000033cu,0x40000000u,0x50000000u,0x48000000u,0u};
    for (auto& slot : words)
    {
        const auto kind = gen.next()%7u;
        const auto raw = gen.next();
        const auto upper = 0x000002ffu | ((gen.next()%5u == 0u) ? 0x40000000u : 0u);
        if (kind < lower.size())
        {
            slot = a::s_vu_words{lower[kind] | ((kind == 1u || kind == 2u) ? raw&31u : 0u),upper};
        }
        else if (kind == 5u)
        {
            slot = a::s_vu_words{raw,upper | 0x80000000u};
        }
    }
    const auto lookup = [&](std::uint32_t pc) -> std::optional<a::s_vu_words>
    {
        const auto offset = (pc-start)&(extent-1u);
        if (pc>=extent || offset%8u != 0u || offset/8u>=words.size())
        {
            return {};
        }
        return words[offset/8u];
    };
    const auto equal = [](const auto& x,const auto& y)
    {
        return x.has_value()==y.has_value() && (!x || (x->lower==y->lower && x->upper==y->upper));
    };
    std::size_t reads{};
    const auto graph = a::inspect_vu_flow(unit,start,[&](std::uint32_t pc)
    {
        ++reads;
        return lookup(pc);
    },bound);
    if (reads > 2u*bound)
    {
        return false;
    }
    if (!graph)
    {
        return graph.error() == a::e_vu_flow_error::node_limit;
    }
    if (graph->entry != start || graph->unit != unit || graph->nodes.empty() || graph->nodes.size()>bound)
    {
        return false;
    }
    std::set<std::uint32_t> pcs;
    for (const auto& node : graph->nodes)
    {
        if (node.pc>=extent || node.pc%8u != 0u || !pcs.insert(node.pc).second ||
            !equal(node.words,lookup(node.pc)))
        {
            return false;
        }
        if (node.delay_pc && (*node.delay_pc != ((node.pc+8u)&(extent-1u)) ||
            !equal(node.delay_words,lookup(*node.delay_pc))))
        {
            return false;
        }
    }
    for (const auto& node : graph->nodes)
    {
        for (const auto target : node.successors)
        {
            if (target>=extent || target%8u != 0u || !pcs.contains(target))
            {
                return false;
            }
        }
    }
    return true;
}

bool check_streams(std::span<const std::uint8_t> bytes,std::size_t offset)
{
    const auto vif = d::read_vif_entry(bytes,offset,d::s_vif_cycle{1,1});
    if (vif && (vif->offset!=offset || offset>bytes.size() ||
        vif->next_offset>bytes.size() || vif->next_offset<=offset ||
        (vif->next_offset-offset)%4u != 0u))
    {
        return false;
    }
    const auto gif = d::read_gif_entry(bytes,offset);
    if (gif && (gif->offset!=offset || offset>bytes.size() ||
        gif->next_offset>bytes.size() || gif->next_offset<=offset ||
        (gif->next_offset-offset)%16u != 0u ||
        gif->next_offset-offset!=16u+16u*gif->payload_qwords))
    {
        return false;
    }
    return true;
}

bool check_elf(std::span<const std::uint8_t> bytes)
{
    const auto file = elf::c_file::open(bytes);
    if (!file)
    {
        return true;
    }
    for (std::size_t i = 0u; i < file->header().phnum; ++i)
    {
        const auto ph = file->program(i);
        const auto data = file->program_bytes(i);
        if (data && (!ph || ph->offset>bytes.size() || ph->filesz>bytes.size()-ph->offset ||
            data->size()!=ph->filesz || data->data()!=bytes.data()+ph->offset))
        {
            return false;
        }
    }
    for (std::size_t i = 0u; i < file->header().shnum; ++i)
    {
        const auto sh = file->section(i);
        const auto data = file->section_bytes(i);
        if (data && (!sh || sh->offset>bytes.size() || sh->size>bytes.size()-sh->offset ||
            data->size()!=sh->size || data->data()!=bytes.data()+sh->offset))
        {
            return false;
        }
    }
    return !file->program(file->header().phnum) && !file->section(file->header().shnum);
}

int main()
{
    constexpr std::size_t cases = 4096u;
    s_generator gen{};
    for (std::size_t i = 0u; i < cases; ++i)
    {
        const auto raw = gen.next();
        const auto bound = static_cast<std::size_t>(gen.next()%33u);
        if (!valid_decoder(raw) ||
            !check_ee(gen,(i%2u == 0u) ? 0xfffffff0u : 0x1000u,bound) ||
            !check_vu(gen,(i%2u == 0u) ? ee::e_vu_unit::vu0 : ee::e_vu_unit::vu1,bound))
        {
            std::cerr << "graph/decoder case " << i << '\n';
            return 1;
        }
        std::array<std::uint8_t,256> bytes{};
        for (auto& byte : bytes)
        {
            byte = static_cast<std::uint8_t>(gen.next());
        }
        const auto extent = gen.next()%(bytes.size()+1u);
        const auto offset = (i%4u == 0u) ? std::numeric_limits<std::size_t>::max() :
            static_cast<std::size_t>(gen.next()%272u);
        if (!check_streams(std::span(bytes).first(extent),offset))
        {
            std::cerr << "stream case " << i << '\n';
            return 2;
        }
        // Mix arbitrary input with multi-bit changes to a valid synthetic ELF.
        if (!check_elf(std::span(bytes).first(extent)))
        {
            return 3;
        }
        bytes.fill(0);
        bytes[0]=0x7fu; bytes[1]='E'; bytes[2]='L'; bytes[3]='F';
        bytes[4]=1u; bytes[5]=1u; bytes[6]=1u;
        put(bytes,16u,0x00080002u); put(bytes,20u,1u);
        put(bytes,28u,52u); put(bytes,40u,0x00200034u); put(bytes,44u,1u);
        put(bytes,52u,1u); put(bytes,56u,84u); put(bytes,60u,0x1000u);
        put(bytes,68u,16u); put(bytes,72u,16u); put(bytes,76u,5u); put(bytes,80u,4u);
        for (unsigned j=0u; j<1u+(i%8u); ++j)
        {
            const auto bit=gen.next()%(100u*8u);
            bytes[bit/8u]^=static_cast<std::uint8_t>(1u<<(bit%8u));
        }
        if (!check_elf(std::span(bytes).first(100u)))
        {
            std::cerr << "ELF mutation case " << i << '\n';
            return 4;
        }
    }
    std::cout << cases << " seeded mixed-input cases; seed 81741802\n";
    return 0;
}
