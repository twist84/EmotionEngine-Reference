#pragma once

#include <ee_reference/elf.hpp>

namespace ee_reference::elf
{
inline constexpr std::uint32_t irx_import_magic = 0x41e00000u;
inline constexpr std::uint32_t irx_export_magic = 0x41c00000u;
inline constexpr std::size_t irx_library_header_size = 20;

enum class e_irx_library_kind { import, export_table };
enum class e_irx_error { bad_header, bad_name, bad_stub, missing_terminator, entry_limit };

struct s_irx_stub
{
    std::uint32_t jump;
    std::uint32_t delay_word;
    std::uint16_t ordinal;
};

struct s_irx_library
{
    e_irx_library_kind kind;
    std::uint32_t next_raw;
    std::uint16_t version;
    std::uint16_t mode;
    std::string_view name;
    std::span<const std::uint8_t> entries;
    std::size_t entry_count;
    std::size_t byte_size;

    std::optional<s_irx_stub> import_stub(std::size_t index) const
    {
        if (kind != e_irx_library_kind::import || index >= entry_count ||
            index >= entries.size() / 8)
        {
            return std::nullopt;
        }
        const auto jump = detail::u32(entries, index * 8);
        const auto delay = detail::u32(entries, index * 8 + 4);
        return s_irx_stub{jump, delay, static_cast<std::uint16_t>(delay & 0xffffu)};
    }

    std::optional<std::uint32_t> export_address(std::size_t index) const
    {
        if (kind != e_irx_library_kind::export_table || index >= entry_count ||
            index >= entries.size() / 4)
        {
            return std::nullopt;
        }
        return detail::u32(entries, index * 4);
    }
};

// Conservative static candidate parser, not the dynamic loadcore linker.
// The caller supplies a single bounded file-backed range starting at magic.
inline std::expected<s_irx_library, e_irx_error> parse_irx_library(
    std::span<const std::uint8_t> bytes, std::size_t max_entries = 4096)
{
    if (bytes.size() < irx_library_header_size)
    {
        return std::unexpected(e_irx_error::bad_header);
    }
    const auto magic = detail::u32(bytes, 0);
    if (magic != irx_import_magic && magic != irx_export_magic)
    {
        return std::unexpected(e_irx_error::bad_header);
    }
    std::size_t name_size = 0;
    for (; name_size < 8 && bytes[12 + name_size] != 0; ++name_size)
    {
        const auto byte = bytes[12 + name_size];
        if (byte < 32u || byte >= 127u)
        {
            return std::unexpected(e_irx_error::bad_name);
        }
    }
    if (name_size == 0)
    {
        return std::unexpected(e_irx_error::bad_name);
    }
    const auto name = std::string_view(reinterpret_cast<const char*>(bytes.data() + 12), name_size);
    const bool import = magic == irx_import_magic;
    const std::size_t stride = import ? 8u : 4u;
    const auto data = bytes.subspan(irx_library_header_size);
    for (std::size_t index = 0; index < data.size() / stride; ++index)
    {
        const auto p = index * stride;
        const auto first = detail::u32(data, p);
        const auto second = import ? detail::u32(data, p + 4) : 0u;
        if (first == 0 && second == 0)
        {
            if (index == 0)
            {
                return std::unexpected(e_irx_error::bad_stub);
            }
            return s_irx_library{import ? e_irx_library_kind::import : e_irx_library_kind::export_table,
                detail::u32(bytes, 4), detail::u16(bytes, 8), detail::u16(bytes, 10), name,
                data.first(p), index, irx_library_header_size + p + stride};
        }
        if (index >= max_entries)
        {
            return std::unexpected(e_irx_error::entry_limit);
        }
        // Static PS2SDK stubs use JR RA or J with ADDIU zero,zero,ordinal.
        // The runtime loadcore check accepts a broader ADDIU opcode pattern.
        if (import && ((first != 0x03e00008u && first >> 26 != 2u) ||
                       (second & 0xffff0000u) != 0x24000000u))
        {
            return std::unexpected(e_irx_error::bad_stub);
        }
    }
    return std::unexpected(e_irx_error::missing_terminator);
}
}
