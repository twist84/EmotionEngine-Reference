#pragma once

#include <ee_reference/mwo3.hpp>

#include <vector>

namespace ee_reference::elf
{
enum class e_mwo3_entry_kind
{
    leading_code, direct_jal, frame_after_return, text_word, data_word, external_reference
};

enum class e_mwo3_entry_error { invalid_text, work_limit, evidence_limit };

struct s_mwo3_external_reference
{
    std::uint32_t target;
    std::uint64_t source_key; // opaque caller-defined provenance, not overlay identity
};

struct s_mwo3_entry_observation
{
    e_mwo3_entry_kind kind;
    std::uint32_t target, target_word;
    std::optional<std::uint64_t> source_file_offset;
    std::optional<std::uint32_t> source_word;
    std::optional<std::uint64_t> external_key;
};

struct s_mwo3_entries
{
    std::uint32_t number, load;
    std::uint64_t text_begin, text_end;
    std::size_t text_words, data_words, data_tail_bytes, external_count;
    std::vector<s_mwo3_entry_observation> observations;
};

// Source-shaped candidates only, not proof of instructions, reachability,
// function boundaries, or which overlay instance is resident.
inline std::expected<s_mwo3_entries,e_mwo3_entry_error> observe_mwo3_entries(
    const s_mwo3_image& image,std::span<const s_mwo3_external_reference> external = {})
{
    using k=e_mwo3_entry_kind;
    using e=e_mwo3_entry_error;
    const auto range=image.placement().text;
    if (!range.fits_address_space() || range.begin%4u != 0u ||
        image.text.size()%4u != 0u || image.text.size()!=image.header.text_size ||
        image.data.size()!=image.header.data_size)
    {
        return std::unexpected(e::invalid_text);
    }
    const auto count=image.text.size()/4u, data_count=image.data.size()/4u;
    constexpr std::size_t max_words=1048576u, max_evidence=65536u;
    if (count>max_words || data_count>max_words-count ||
        external.size()>max_words-count-data_count)
    {
        return std::unexpected(e::work_limit);
    }
    s_mwo3_entries result{image.header.number,image.header.load,range.begin,range.end,
        count,data_count,image.data.size()%4u,external.size(),{}};
    const auto word=[&](std::size_t index) { return detail::u32(image.text,index*4u); };
    const auto frame=[](std::uint32_t raw)
    {
        return (raw&0xffff8000u)==0x27bd8000u || (raw&0xffff8000u)==0x67bd8000u;
    };
    const auto inside=[&](std::uint32_t address)
    {
        return address%4u==0u && address>=range.begin && address<range.end;
    };
    const auto index_of=[&](std::uint32_t address)
    {
        return static_cast<std::size_t>((std::uint64_t{address}-range.begin)/4u);
    };
    const auto address_of=[&](std::size_t index)
    {
        return static_cast<std::uint32_t>(range.begin+index*4u);
    };
    const auto entry_like=[&](std::uint32_t address)
    {
        if (!inside(address))
        {
            return false;
        }
        const auto i=index_of(address);
        return word(i)!=0u && (frame(word(i)) || i==0u ||
            (word(i-1u)==0u && (i==1u || word(i-2u)==0u || word(i-2u)==0x03e00008u)));
    };
    const auto append=[&](k kind,std::uint32_t target,
        std::optional<std::uint64_t> source_offset,std::optional<std::uint32_t> source_word,
        std::optional<std::uint64_t> key)
    {
        if (result.observations.size()==max_evidence)
        {
            return false;
        }
        result.observations.push_back({kind,target,word(index_of(target)),source_offset,source_word,key});
        return true;
    };
    std::size_t first=0u;
    for (;first<count && word(first)==0u;++first)
    {
    }
    if (first<count && !append(k::leading_code,address_of(first),{},{},{}))
    {
        return std::unexpected(e::evidence_limit);
    }
    for (std::size_t i=0u;i<count;++i)
    {
        const auto raw=word(i);
        const auto offset=mwo3_header_size+i*4u;
        if (raw>>26u==3u)
        {
            const auto pc=address_of(i);
            const auto target=((pc+4u)&0xf0000000u)|((raw&0x03ffffffu)<<2u);
            if (inside(target) && !append(k::direct_jal,target,offset,raw,{}))
            {
                return std::unexpected(e::evidence_limit);
            }
        }
        if (raw==0x03e00008u && i+2u<count)
        {
            std::size_t next=i+2u;
            for (;next<count && word(next)==0u;++next)
            {
            }
            if (next<count && frame(word(next)) &&
                !append(k::frame_after_return,address_of(next),offset,raw,{}))
            {
                return std::unexpected(e::evidence_limit);
            }
        }
        if (entry_like(raw) && !append(k::text_word,raw,offset,raw,{}))
        {
            return std::unexpected(e::evidence_limit);
        }
    }
    for (std::size_t i=0u;i<data_count;++i)
    {
        const auto raw=detail::u32(image.data,i*4u);
        if (entry_like(raw) && !append(k::data_word,raw,
            mwo3_header_size+std::uint64_t{image.header.text_size}+i*4u,raw,{}))
        {
            return std::unexpected(e::evidence_limit);
        }
    }
    for (const auto reference : external)
    {
        if (entry_like(reference.target) && !append(k::external_reference,reference.target,
            {},{},reference.source_key))
        {
            return std::unexpected(e::evidence_limit);
        }
    }
    return result;
}
}
