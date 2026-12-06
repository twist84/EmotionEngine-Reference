#pragma once

#include <ee_reference/elf.hpp>

#include <array>

namespace ee_reference::elf
{
inline constexpr std::size_t mdebug_header_size = 96;
enum class e_mdebug_table : unsigned
{
    lines, dense, procedures, locals, optimization, auxiliary,
    local_strings, external_strings, files, relative_files, externals, count
};

struct s_mdebug_table
{
    std::string_view name;
    std::uint32_t count, offset;
    unsigned stride; // zero means size not established
    std::uint64_t bytes;
};

struct s_mdebug_symbol
{
    std::uint32_t string_offset, value, bits;
    constexpr unsigned type() const { return bits & 63u; }
    constexpr unsigned storage_class() const { return (bits >> 6) & 31u; }
    constexpr unsigned index() const { return bits >> 12; }
    constexpr bool stabs() const { return (index() & 0xfff00u) == 0x8f300u; }
    constexpr std::optional<unsigned> stabs_code() const
    {
        return stabs() ? std::optional<unsigned>{index() & 255u} : std::nullopt;
    }
};

struct s_mdebug_procedure
{
    std::uint32_t address, symbol_index, frame_size_raw;
    std::uint16_t frame_register_raw, return_register_raw;
};

struct s_mdebug_header
{
    std::uint16_t version_stamp;
    std::array<s_mdebug_table, static_cast<unsigned>(e_mdebug_table::count)> tables;
};

class c_mdebug
{
public:
    // Absolute offsets refer to the complete file, not section-relative
    // bytes. Only the header must lie within the declared section.
    // No heuristic correction of moved debug sections is applied.
    static constexpr t_result<c_mdebug> open(std::span<const std::uint8_t> file,
        std::uint32_t section_offset, std::uint32_t section_size)
    {
        if (section_size < mdebug_header_size ||
            !detail::fits(file, section_offset, section_size) ||
            detail::u16(file, section_offset) != 0x7009u)
        {
            return std::unexpected(s_error{e_error::bad_metadata});
        }
        const auto data = file.subspan(section_offset, mdebug_header_size);
        const auto read = [&](unsigned offset) { return detail::u32(data, offset); };
        s_mdebug_header header{detail::u16(data, 2), {{
            {"lines", read(4), read(12), 0, read(8)},
            {"dense", read(16), read(20), 8, std::uint64_t{read(16)} * 8},
            {"procedures", read(24), read(28), 52, std::uint64_t{read(24)} * 52},
            {"locals", read(32), read(36), 12, std::uint64_t{read(32)} * 12},
            {"optimization", read(40), read(44), 0, 0},
            {"auxiliary", read(48), read(52), 4, std::uint64_t{read(48)} * 4},
            {"local_strings", read(56), read(60), 1, read(56)},
            {"external_strings", read(64), read(68), 1, read(64)},
            {"files", read(72), read(76), 72, std::uint64_t{read(72)} * 72},
            {"relative_files", read(80), read(84), 4, std::uint64_t{read(80)} * 4},
            {"externals", read(88), read(92), 16, std::uint64_t{read(88)} * 16}
        }}};
        for (std::size_t i = 0; i < header.tables.size(); ++i)
        {
            const auto& table = header.tables[i];
            if ((table.bytes != 0 || table.count != 0) &&
                !detail::fits(file, table.offset, table.bytes))
            {
                return std::unexpected(s_error{e_error::bad_entry, i});
            }
        }
        return c_mdebug(file, header);
    }

    constexpr const s_mdebug_header& header() const { return m_header; }

    constexpr std::optional<std::span<const std::uint8_t>> symbol_bytes(bool external, std::size_t index) const
    {
        const auto& table = m_header.tables[static_cast<unsigned>(
            external ? e_mdebug_table::externals : e_mdebug_table::locals)];
        if (index >= table.count)
        {
            return std::nullopt;
        }
        return m_file.subspan(std::size_t{table.offset} + index * table.stride, table.stride);
    }

    constexpr std::optional<std::span<const std::uint8_t>> procedure_bytes(std::size_t index) const
    {
        const auto& table = m_header.tables[static_cast<unsigned>(e_mdebug_table::procedures)];
        if (index >= table.count)
        {
            return std::nullopt;
        }
        return m_file.subspan(std::size_t{table.offset} + index * table.stride, table.stride);
    }

    constexpr t_result<s_mdebug_symbol> symbol(bool external, std::size_t index) const
    {
        const auto& table = m_header.tables[static_cast<unsigned>(
            external ? e_mdebug_table::externals : e_mdebug_table::locals)];
        if (index >= table.count)
        {
            return std::unexpected(s_error{e_error::bad_entry, index});
        }
        const auto p = std::size_t{table.offset} + index * table.stride + (external ? 4u : 0u);
        return s_mdebug_symbol{detail::u32(m_file, p), detail::u32(m_file, p + 4),
            detail::u32(m_file, p + 8)};
    }

    constexpr t_result<s_mdebug_procedure> procedure(std::size_t index) const
    {
        const auto& table = m_header.tables[static_cast<unsigned>(e_mdebug_table::procedures)];
        if (index >= table.count)
        {
            return std::unexpected(s_error{e_error::bad_entry, index});
        }
        const auto p = std::size_t{table.offset} + index * table.stride;
        return s_mdebug_procedure{detail::u32(m_file, p), detail::u32(m_file, p + 4),
            detail::u32(m_file, p + 32), detail::u16(m_file, p + 36), detail::u16(m_file, p + 38)};
    }

private:
    constexpr c_mdebug(std::span<const std::uint8_t> file, s_mdebug_header header)
        : m_file(file), m_header(header) {}

    std::span<const std::uint8_t> m_file;
    s_mdebug_header m_header;
};
}
