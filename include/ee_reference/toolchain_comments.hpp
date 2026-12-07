#pragma once

#include <ee_reference/elf.hpp>

#include <vector>

namespace ee_reference::elf
{
enum class e_comment_kind { other, mw_mips_marker, ps2_platform };

struct s_comment_observation
{
    unsigned section_index;
    std::uint64_t file_offset;
    std::string_view bytes;
    bool terminated;
    e_comment_kind kind;
    std::string_view version_text;
};

struct s_toolchain_observations
{
    unsigned comment_sections{}, named_main{}, file_backed_wax{}, unnamed_file_backed_wax{};
    unsigned named_debug{}, named_mdebug{};
    std::vector<s_comment_observation> comments;
};

// A syntactic marker match, not a version attribution. No integer
// normalization: leading zeroes and arbitrarily long components within
// the bounded comment extent are part of the raw linker string.
constexpr std::optional<std::string_view> mw_mips_marker_version(std::string_view value)
{
    constexpr std::string_view prefix = "MW MIPS C Compiler (";
    if (!value.starts_with(prefix) || !value.ends_with(')'))
    {
        return {};
    }
    value.remove_prefix(prefix.size());
    value.remove_suffix(1u);
    unsigned separators = 0u;
    bool digits = false;
    for (const char ch : value)
    {
        if (ch >= '0' && ch <= '9')
        {
            digits = true;
        }
        else if (ch == '.' && digits && separators < 3u)
        {
            ++separators;
            digits = false;
        }
        else
        {
            return {};
        }
    }
    if (separators != 3u || !digits)
    {
        return {};
    }
    return value;
}

enum class e_toolchain_error { bad_section_name, non_file_backed_comment, byte_limit, record_limit };

// Opt-in bounded metadata inspection. Names must come from the
// validated ELF section-name table; no whole-file string search.
inline std::expected<s_toolchain_observations,e_toolchain_error> observe_toolchain(const c_file& file)
{
    using e = e_toolchain_error;
    s_toolchain_observations result{};
    constexpr std::size_t max_bytes = 1024u * 1024u;
    constexpr std::size_t max_records = 65536u;
    std::size_t consumed = 0u;
    for (unsigned i=0u;i<file.header().shnum;++i)
    {
        const auto section = *file.section(i);
        const auto name = file.section_name(i);
        if (!name)
        {
            return std::unexpected(e::bad_section_name);
        }
        if (*name == "main")
        {
            ++result.named_main;
        }
        if (*name == ".debug")
        {
            ++result.named_debug;
        }
        if (*name == ".mdebug")
        {
            ++result.named_mdebug;
        }
        if ((section.flags & 7u) == 7u && section.size != 0u && file.section_bytes(i))
        {
            ++result.file_backed_wax;
            if (name->empty())
            {
                ++result.unnamed_file_backed_wax;
            }
        }
        if (*name != ".comment")
        {
            continue;
        }
        ++result.comment_sections;
        const auto bytes = file.section_bytes(i);
        if (!bytes)
        {
            return std::unexpected(e::non_file_backed_comment);
        }
        if (bytes->size() > max_bytes - consumed)
        {
            return std::unexpected(e::byte_limit);
        }
        consumed += bytes->size();
        for (std::size_t begin=0u;begin<bytes->size();)
        {
            if (result.comments.size() == max_records)
            {
                return std::unexpected(e::record_limit);
            }
            std::size_t end = begin;
            for (;end<bytes->size() && (*bytes)[end]!=0u;++end)
            {
            }
            const bool terminated = end < bytes->size();
            const std::string_view value(reinterpret_cast<const char*>(bytes->data()+begin),end-begin);
            const auto marker = terminated ? mw_mips_marker_version(value) : std::nullopt;
            const auto kind = marker ? e_comment_kind::mw_mips_marker :
                terminated && value == "PlayStation2" ? e_comment_kind::ps2_platform : e_comment_kind::other;
            result.comments.push_back({i,std::uint64_t{section.offset}+begin,value,
                terminated,kind,marker.value_or(std::string_view{})});
            begin = end + (terminated ? 1u : 0u);
        }
    }
    return result;
}
}
