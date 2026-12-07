#pragma once

#include <ee_reference/mdebug.hpp>

namespace ee_reference::elf
{
struct s_mdebug_file_descriptor
{
    std::uint32_t address_raw, name_offset_raw, strings_base, strings_size, symbols_base, symbols_count;
    std::uint16_t procedures_base_raw, procedures_count_raw;
    std::span<const std::uint8_t> raw;
};

enum class e_mdebug_file_error
{
    file_index, strings_range, symbols_range, procedures_range,
    disputed_procedure_count, name_range, procedure_index, symbol_index
};

struct s_mdebug_file_context
{
    s_mdebug_file_descriptor descriptor;
    std::optional<std::span<const std::uint8_t>> name;
    std::span<const std::uint8_t> strings;
};

struct s_mdebug_procedure_association
{
    std::size_t file_index, procedure_index, symbol_index;
    s_mdebug_procedure procedure;
    s_mdebug_symbol symbol;
    std::span<const std::uint8_t> symbol_name;
    std::uint64_t file_relative_address_candidate;
    bool procedure_symbol_type;
    bool candidate_matches_symbol_value;
};

// Additive bounded FDR/PDR/SYMR observations. Caller supplies a file
// descriptor and its relative PDR ordinal; no exclusive owner inference.
// Retain the PDR address and SYMR value independently of the peer's
// relative-address interpretation. Existing raw MDEBUG API unchanged.
class c_mdebug_files
{
public:
    static constexpr t_result<c_mdebug_files> open(std::span<const std::uint8_t> bytes,
        std::uint32_t section_offset,std::uint32_t section_size)
    {
        const auto debug = c_mdebug::open(bytes,section_offset,section_size);
        if (!debug)
        {
            return std::unexpected(debug.error());
        }
        return c_mdebug_files(bytes,*debug);
    }

    constexpr std::optional<s_mdebug_file_descriptor> descriptor(std::size_t index) const
    {
        const auto& files = table(e_mdebug_table::files);
        if (index >= files.count)
        {
            return {};
        }
        const auto data = m_bytes.subspan(std::size_t{files.offset} + index * files.stride,files.stride);
        return s_mdebug_file_descriptor{detail::u32(data,0u),detail::u32(data,4u),
            detail::u32(data,8u),detail::u32(data,12u),detail::u32(data,16u),
            detail::u32(data,20u),detail::u16(data,40u),detail::u16(data,42u),data};
    }

    constexpr std::expected<s_mdebug_file_context,e_mdebug_file_error> file(std::size_t index) const
    {
        using e = e_mdebug_file_error;
        const auto d = descriptor(index);
        if (!d)
        {
            return std::unexpected(e::file_index);
        }
        const auto& strings = table(e_mdebug_table::local_strings);
        if (std::uint64_t{d->strings_base} + d->strings_size > strings.count)
        {
            return std::unexpected(e::strings_range);
        }
        if (std::uint64_t{d->symbols_base} + d->symbols_count > table(e_mdebug_table::locals).count)
        {
            return std::unexpected(e::symbols_range);
        }
        // Historical BFD uses unsigned first index, signed count;
        // CCC uses unsigned raw fields. Preserve high-bit counts but
        // do not enumerate them under an assumed unsigned meaning.
        if ((d->procedures_count_raw & 0x8000u) != 0u)
        {
            return std::unexpected(e::disputed_procedure_count);
        }
        if (std::uint32_t{d->procedures_base_raw} + d->procedures_count_raw >
            table(e_mdebug_table::procedures).count)
        {
            return std::unexpected(e::procedures_range);
        }
        // c_mdebug validates nonempty table spans; an empty table may
        // retain an arbitrary raw offset, so avoid subspan on that case.
        const auto names = strings.count == 0u ? std::span<const std::uint8_t>{} :
            m_bytes.subspan(std::size_t{strings.offset} + d->strings_base,d->strings_size);
        std::optional<std::span<const std::uint8_t>> name;
        if (d->name_offset_raw != 0xffffffffu)
        {
            name = bounded_name(names,d->name_offset_raw);
            if (!name)
            {
                return std::unexpected(e::name_range);
            }
        }
        return s_mdebug_file_context{*d,name,names};
    }

    constexpr std::expected<s_mdebug_procedure_association,e_mdebug_file_error> association(
        std::size_t file_index,std::size_t ordinal) const
    {
        using e = e_mdebug_file_error;
        const auto context = file(file_index);
        if (!context)
        {
            return std::unexpected(context.error());
        }
        const auto& d = context->descriptor;
        if (ordinal >= d.procedures_count_raw)
        {
            return std::unexpected(e::procedure_index);
        }
        const auto pi = std::size_t{d.procedures_base_raw} + ordinal;
        const auto p = m_debug.procedure(pi);
        if (!p || p->symbol_index >= d.symbols_count)
        {
            return std::unexpected(e::symbol_index);
        }
        const auto si = std::size_t{d.symbols_base} + p->symbol_index;
        const auto s = m_debug.symbol(false,si);
        if (!s)
        {
            return std::unexpected(e::symbol_index);
        }
        const auto name = bounded_name(context->strings,s->string_offset);
        if (!name)
        {
            return std::unexpected(e::name_range);
        }
        const auto candidate = std::uint64_t{d.address_raw} + p->address;
        return s_mdebug_procedure_association{file_index,pi,si,*p,*s,*name,candidate,
            s->type() == 6u || s->type() == 14u,candidate == s->value};
    }

private:
    constexpr c_mdebug_files(std::span<const std::uint8_t> bytes,c_mdebug debug)
        : m_bytes(bytes),m_debug(debug) {}

    constexpr const s_mdebug_table& table(e_mdebug_table kind) const
    {
        return m_debug.header().tables[static_cast<unsigned>(kind)];
    }

    static constexpr std::optional<std::span<const std::uint8_t>> bounded_name(
        std::span<const std::uint8_t> strings,std::uint32_t offset)
    {
        if (offset >= strings.size())
        {
            return {};
        }
        const auto tail = strings.subspan(offset);
        for (std::size_t i = 0u; i < tail.size(); ++i)
        {
            if (tail[i] == 0u)
            {
                return tail.first(i);
            }
        }
        return {};
    }

    std::span<const std::uint8_t> m_bytes;
    c_mdebug m_debug;
};
}
