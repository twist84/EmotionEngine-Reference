#pragma once

#include <ee_reference/elf.hpp>

#include <algorithm>
#include <vector>

namespace ee_reference::elf
{
enum class e_dwarf1_record_kind { entry, padding, short_record, zero_tail };
enum class e_dwarf1_error { truncated_length, invalid_length, truncated_record,
    truncated_attribute, unknown_form, truncated_value, unterminated_string,
    byte_limit, record_limit, attribute_limit, bad_section };

struct s_dwarf1_error
{
    e_dwarf1_error code;
    std::size_t offset;
};

struct s_dwarf1_attribute
{
    std::size_t offset; // section-relative attribute identifier
    std::uint16_t identifier;
    std::span<const std::uint8_t> raw_value; // includes length prefix or string NUL
    std::span<const std::uint8_t> payload;
    std::optional<std::uint64_t> scalar; // unsigned raw bits; not relocated
    constexpr unsigned form() const { return identifier & 15u; }
};

struct s_dwarf1_record
{
    std::size_t offset;
    std::span<const std::uint8_t> raw;
    std::optional<std::uint32_t> length;
    std::optional<std::uint16_t> tag;
    e_dwarf1_record_kind kind;
    std::size_t attribute_begin, attribute_count;
};

struct s_dwarf1_section
{
    std::vector<s_dwarf1_record> records;
    std::vector<s_dwarf1_attribute> attributes;
};

inline constexpr std::size_t dwarf1_max_bytes = 16u * 1024u * 1024u;
inline constexpr std::size_t dwarf1_max_records = 131072u;
inline constexpr std::size_t dwarf1_max_attributes = 262144u;

// Explicit ELF32 little-endian DWARF 1 profile. No autodetection,
// relocation, hierarchy construction or producer-specific fixups.
// Spans borrow the input; retain its lifetime. Errors are transactional.
inline std::expected<s_dwarf1_section,s_dwarf1_error> read_dwarf1(
    std::span<const std::uint8_t> bytes,
    std::size_t max_records = dwarf1_max_records,
    std::size_t max_attributes = dwarf1_max_attributes)
{
    using e = e_dwarf1_error;
    using k = e_dwarf1_record_kind;
    if (bytes.size() > dwarf1_max_bytes)
    {
        return std::unexpected(s_dwarf1_error{e::byte_limit,0u});
    }
    max_records = std::min(max_records,dwarf1_max_records);
    max_attributes = std::min(max_attributes,dwarf1_max_attributes);
    s_dwarf1_section result;
    for (std::size_t offset=0u;offset<bytes.size();)
    {
        if (result.records.size() == max_records)
        {
            return std::unexpected(s_dwarf1_error{e::record_limit,offset});
        }
        const auto tail = bytes.subspan(offset);
        if (tail.size() <= 7u && std::all_of(tail.begin(),tail.end(),
            [](auto byte) { return byte == 0u; }))
        {
            result.records.push_back({offset,tail,{},{},k::zero_tail,result.attributes.size(),0u});
            break;
        }
        if (tail.size() < 4u)
        {
            return std::unexpected(s_dwarf1_error{e::truncated_length,offset});
        }
        const auto length = detail::u32(tail,0u);
        if (length < 4u)
        {
            return std::unexpected(s_dwarf1_error{e::invalid_length,offset});
        }
        if (length > tail.size())
        {
            return std::unexpected(s_dwarf1_error{e::truncated_record,offset});
        }
        const auto raw = tail.first(length);
        s_dwarf1_record record{offset,raw,length,{},k::short_record,result.attributes.size(),0u};
        if (length >= 8u)
        {
            record.tag = detail::u16(raw,4u);
            record.kind = *record.tag == 0u ? k::padding : k::entry;
            if (record.kind == k::entry)
            {
                for (std::size_t pos=6u;pos<raw.size();)
                {
                    if (result.attributes.size() == max_attributes)
                    {
                        return std::unexpected(s_dwarf1_error{e::attribute_limit,offset+pos});
                    }
                    const auto start = pos;
                    if (raw.size()-pos < 2u)
                    {
                        return std::unexpected(s_dwarf1_error{e::truncated_attribute,offset+pos});
                    }
                    const auto id = detail::u16(raw,pos);
                    pos += 2u;
                    const auto value_start = pos;
                    std::size_t count=0u;
                    std::size_t prefix=0u;
                    bool numeric=false;
                    switch (id & 15u)
                    {
                    case 1u: case 2u: case 6u: count=4u; numeric=true; break;
                    case 5u: count=2u; numeric=true; break;
                    case 7u: count=8u; numeric=true; break;
                    case 3u: prefix=2u; break;
                    case 4u: prefix=4u; break;
                    case 8u:
                        for (;count<raw.size()-pos && raw[pos+count]!=0u;++count)
                        {
                        }
                        if (count == raw.size()-pos)
                        {
                            return std::unexpected(s_dwarf1_error{e::unterminated_string,offset+start});
                        }
                        break;
                    default:
                        return std::unexpected(s_dwarf1_error{e::unknown_form,offset+start});
                    }
                    if (prefix != 0u)
                    {
                        if (prefix > raw.size()-pos)
                        {
                            return std::unexpected(s_dwarf1_error{e::truncated_value,offset+start});
                        }
                        count = prefix == 2u ? detail::u16(raw,pos) : detail::u32(raw,pos);
                        pos += prefix;
                    }
                    const bool string = (id & 15u) == 8u;
                    if (count > raw.size()-pos)
                    {
                        return std::unexpected(s_dwarf1_error{e::truncated_value,offset+start});
                    }
                    const auto payload = raw.subspan(pos,count);
                    std::optional<std::uint64_t> scalar;
                    if (numeric)
                    {
                        std::uint64_t value=0u;
                        for (std::size_t i=0u;i<count;++i)
                        {
                            value |= std::uint64_t{payload[i]} << (8u*i);
                        }
                        scalar=value;
                    }
                    pos += count + (string ? 1u : 0u);
                    result.attributes.push_back({offset+start,id,raw.subspan(value_start,pos-value_start),
                        payload,scalar});
                    ++record.attribute_count;
                }
            }
        }
        result.records.push_back(record);
        offset += length;
    }
    return result;
}

struct s_dwarf1_elf_section
{
    unsigned section_index;
    std::uint32_t file_offset;
    s_dwarf1_section debug;
};

// Only explicitly named .debug sections. Bound aggregate work across
// sections, including duplicates; never read .debug_info as DWARF 1.
inline std::expected<std::vector<s_dwarf1_elf_section>,s_dwarf1_error> observe_dwarf1(const c_file& file)
{
    std::vector<s_dwarf1_elf_section> result;
    c_name_lookup names;
    std::size_t bytes_left=dwarf1_max_bytes, records_left=dwarf1_max_records,
        attributes_left=dwarf1_max_attributes;
    for (unsigned i=0u;i<file.header().shnum;++i)
    {
        const auto name=file.section_name_with_lookup(i,names);
        const auto section=*file.section(i);
        if (!name)
        {
            return std::unexpected(s_dwarf1_error{name.error().code==e_error::name_work_limit?
                e_dwarf1_error::byte_limit:e_dwarf1_error::bad_section,section.offset});
        }
        if (*name != ".debug")
        {
            continue;
        }
        const auto bytes=file.section_bytes(i);
        if (!bytes)
        {
            return std::unexpected(s_dwarf1_error{e_dwarf1_error::bad_section,section.offset});
        }
        if (bytes->size()>bytes_left)
        {
            return std::unexpected(s_dwarf1_error{e_dwarf1_error::byte_limit,section.offset});
        }
        auto parsed=read_dwarf1(*bytes,records_left,attributes_left);
        if (!parsed)
        {
            return std::unexpected(s_dwarf1_error{parsed.error().code,
                std::size_t{section.offset}+parsed.error().offset});
        }
        bytes_left-=bytes->size();
        records_left-=parsed->records.size();
        attributes_left-=parsed->attributes.size();
        result.push_back({i,section.offset,std::move(*parsed)});
    }
    return result;
}
}
