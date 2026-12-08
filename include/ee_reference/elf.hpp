#pragma once

#include <array>
#include <cstddef>
#include <cstring>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string_view>

namespace ee_reference
{
namespace elf
{
inline constexpr std::uint32_t pt_load = 1;
inline constexpr std::uint32_t pt_reginfo = 0x70000000u;
inline constexpr std::uint32_t sht_null = 0;
inline constexpr std::uint32_t sht_symtab = 2;
inline constexpr std::uint32_t sht_strtab = 3;
inline constexpr std::uint32_t sht_rela = 4;
inline constexpr std::uint32_t sht_nobits = 8;
inline constexpr std::uint32_t sht_rel = 9;
inline constexpr std::uint32_t sht_dynsym = 11;
inline constexpr std::uint32_t sht_reginfo = 0x70000006u;
inline constexpr std::uint32_t sony_iop_module = 0x70000080u;
inline constexpr std::uint32_t sony_ee_module = 0x70000090u;

enum class e_error
{
    truncated_header, bad_magic, unsupported_encoding, unsupported_machine,
    bad_version, bad_header_size, extended_numbering, bad_table,
    bad_segment, bad_section, bad_string_table, bad_name, bad_entry,
    bad_link, bad_metadata, name_work_limit
};

constexpr std::string_view error_name(e_error error)
{
    switch (error)
    {
    case e_error::truncated_header: return "truncated ELF header";
    case e_error::bad_magic: return "invalid ELF magic";
    case e_error::unsupported_encoding: return "expected little-endian ELF32";
    case e_error::unsupported_machine: return "expected EM_MIPS";
    case e_error::bad_version: return "unsupported ELF version";
    case e_error::bad_header_size: return "invalid ELF header size";
    case e_error::extended_numbering: return "extended ELF numbering not supported";
    case e_error::bad_table: return "invalid header table";
    case e_error::bad_segment: return "invalid program segment";
    case e_error::bad_section: return "invalid section";
    case e_error::bad_string_table: return "invalid string table";
    case e_error::bad_name: return "invalid string offset or termination";
    case e_error::bad_entry: return "invalid table entry or stride";
    case e_error::bad_link: return "invalid section link";
    case e_error::bad_metadata: return "invalid module/register metadata";
    case e_error::name_work_limit: return "ELF name lookup work limit exceeded";
    }
    return "unknown error";
}

struct s_error
{
    e_error code;
    std::size_t index = 0;
};

template<typename t_value>
using t_result = std::expected<t_value, s_error>;

enum class e_file_kind { other, relocatable, executable, shared, irx, irx_v2, erx, erx_v2 };

constexpr e_file_kind classify(std::uint16_t type)
{
    switch (type)
    {
    case 1: return e_file_kind::relocatable;
    case 2: return e_file_kind::executable;
    case 3: return e_file_kind::shared;
    case 0xff80: return e_file_kind::irx;
    case 0xff81: return e_file_kind::irx_v2;
    case 0xff90: return e_file_kind::erx;
    case 0xff91: return e_file_kind::erx_v2;
    default: return e_file_kind::other;
    }
}

constexpr std::string_view kind_name(e_file_kind kind)
{
    switch (kind)
    {
    case e_file_kind::relocatable: return "ELF relocatable";
    case e_file_kind::executable: return "ELF executable";
    case e_file_kind::shared: return "ELF shared";
    case e_file_kind::irx: return "IRX";
    case e_file_kind::irx_v2: return "IRX v2";
    case e_file_kind::erx: return "ERX";
    case e_file_kind::erx_v2: return "ERX v2";
    default: return "other";
    }
}

constexpr bool sony_module(e_file_kind kind)
{
    return kind == e_file_kind::irx || kind == e_file_kind::irx_v2 ||
           kind == e_file_kind::erx || kind == e_file_kind::erx_v2;
}

struct s_header
{
    std::uint16_t type;
    std::uint16_t machine;
    std::uint32_t entry;
    std::uint32_t phoff;
    std::uint32_t shoff;
    std::uint32_t flags;
    std::uint16_t phentsize;
    std::uint16_t phnum;
    std::uint16_t shentsize;
    std::uint16_t shnum;
    std::uint16_t shstrndx;

    constexpr e_file_kind kind() const { return classify(type); }
    constexpr bool r5900_flag() const { return (flags & 0x00ff0000u) == 0x00920000u; }
};

struct s_program
{
    std::uint32_t type, offset, vaddr, paddr, filesz, memsz, flags, align;
};

struct s_section
{
    std::uint32_t name, type, flags, addr, offset, size, link, info, addralign, entsize;
};

struct s_symbol
{
    std::uint32_t name_offset, value, size;
    std::uint8_t info, other;
    std::uint16_t shndx;
    std::string_view name;
};

enum class e_relocation_domain { ordinary_elf, sony_module };

struct s_relocation
{
    std::uint32_t offset, info;
    std::uint32_t symbol_field; // raw high 24 bits, not necessarily a symbol index
    std::uint8_t type;
    std::optional<std::int64_t> explicit_addend;
    e_relocation_domain domain;
};

struct s_relocation_kind
{
    unsigned id;
    std::string_view name;
    bool pinned_irx_loader_supported;
};

struct s_elf_value
{
    std::string_view field;
    std::string_view name;
    std::uint32_t value;
    std::uint32_t mask;
    std::string_view meaning;
};

struct s_elf_field
{
    std::string_view name;
    unsigned offset;
    unsigned size;
};

struct s_elf_layout
{
    std::string_view name;
    unsigned fixed_size;
    std::size_t field_offset;
    std::size_t field_count;
    std::string_view tail_kind;
    unsigned tail_offset;
};

namespace detail
{
#include "detail/formats.inc"

constexpr bool fits(std::span<const std::uint8_t> bytes, std::uint64_t offset, std::uint64_t size)
{
    return offset <= bytes.size() && size <= bytes.size() - offset;
}

// Call only after validating the enclosing range.
constexpr std::uint16_t u16(std::span<const std::uint8_t> bytes, std::size_t offset)
{
    return static_cast<std::uint16_t>(std::uint32_t{bytes[offset]} |
                                      (std::uint32_t{bytes[offset + 1]} << 8));
}

constexpr std::uint32_t u32(std::span<const std::uint8_t> bytes, std::size_t offset)
{
    return std::uint32_t{bytes[offset]} | (std::uint32_t{bytes[offset + 1]} << 8) |
           (std::uint32_t{bytes[offset + 2]} << 16) | (std::uint32_t{bytes[offset + 3]} << 24);
}

constexpr bool alignment(std::uint32_t value)
{
    return value == 0 || (value & (value - 1u)) == 0;
}

inline std::optional<std::string_view> string_at(std::span<const std::uint8_t> bytes,
                                                std::uint32_t offset)
{
    if (offset >= bytes.size())
    {
        return std::nullopt;
    }
    std::size_t end = offset;
    for (; end < bytes.size() && bytes[end] != 0; ++end)
    {
    }
    if (end == bytes.size())
    {
        return std::nullopt;
    }
    return std::string_view(reinterpret_cast<const char*>(bytes.data() + offset), end - offset);
}
}

constexpr std::span<const s_elf_value> all_elf_values()
{
    return detail::elf_values;
}

constexpr const s_elf_value* find_elf_value(std::string_view field, std::uint32_t value)
{
    for (const auto& record : all_elf_values())
    {
        if (record.field == field && (value & record.mask) == record.value)
        {
            return &record;
        }
    }
    return nullptr;
}

constexpr std::span<const s_elf_layout> all_elf_layouts()
{
    return detail::elf_layouts;
}

constexpr const s_elf_layout* find_elf_layout(std::string_view name)
{
    for (const auto& record : all_elf_layouts())
    {
        if (record.name == name)
        {
            return &record;
        }
    }
    return nullptr;
}

constexpr std::span<const s_elf_field> elf_fields(const s_elf_layout& record)
{
    const std::span<const s_elf_field> all = detail::elf_fields;
    if (record.field_offset > all.size() || record.field_count > all.size() - record.field_offset)
    {
        return {};
    }
    return all.subspan(record.field_offset, record.field_count);
}

constexpr std::span<const s_relocation_kind> all_relocation_kinds()
{
    return detail::relocation_kinds;
}

constexpr const s_relocation_kind* find_relocation_kind(unsigned type)
{
    for (const auto& record : all_relocation_kinds())
    {
        if (record.id == type)
        {
            return &record;
        }
    }
    return nullptr;
}

struct s_reginfo
{
    std::uint32_t gprmask;
    std::uint32_t cprmask[4];
    std::uint32_t gp_value;
};

struct s_module
{
    bool ee;
    std::uint32_t moduleinfo, entry, gp_value, text_size, data_size, bss_size;
    std::uint32_t erx_lib_addr, erx_lib_size, erx_stub_addr, erx_stub_size;
    std::uint16_t version;
    std::string_view name;
};

inline t_result<s_reginfo> parse_reginfo(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() != 24)
    {
        return std::unexpected(s_error{e_error::bad_metadata});
    }
    return s_reginfo{detail::u32(bytes, 0),
        {detail::u32(bytes, 4), detail::u32(bytes, 8), detail::u32(bytes, 12), detail::u32(bytes, 16)},
        detail::u32(bytes, 20)};
}

inline t_result<s_module> parse_module(std::span<const std::uint8_t> bytes, bool ee)
{
    const std::uint32_t prefix = ee ? 42u : 26u;
    if (bytes.size() <= prefix)
    {
        return std::unexpected(s_error{e_error::bad_metadata});
    }
    const auto name = detail::string_at(bytes, prefix);
    if (!name)
    {
        return std::unexpected(s_error{e_error::bad_name});
    }
    return s_module{ee, detail::u32(bytes, 0), detail::u32(bytes, 4), detail::u32(bytes, 8),
        detail::u32(bytes, 12), detail::u32(bytes, 16), detail::u32(bytes, 20),
        ee ? detail::u32(bytes, 24) : 0u, ee ? detail::u32(bytes, 28) : 0u,
        ee ? detail::u32(bytes, 32) : 0u, ee ? detail::u32(bytes, 36) : 0u,
        detail::u16(bytes, prefix - 2u), *name};
}

// Reusable, bounded lookup over immutable borrowed name-table spans.
// A cached interval proves that every suffix through its terminating NUL
// has the same endpoint. Cache hits require no repeated byte scan.
// Backing storage must outlive the lookup, and may not be modified.
class c_name_lookup
{
public:
    static constexpr std::size_t default_work = 256u * 1024u * 1024u;

    explicit constexpr c_name_lookup(std::size_t work = default_work) : m_remaining(work) {}

    constexpr std::size_t remaining() const { return m_remaining; }

    t_result<std::string_view> resolve(std::span<const std::uint8_t> bytes, std::uint32_t offset)
    {
        if (offset >= bytes.size())
        {
            return std::unexpected(s_error{e_error::bad_name});
        }
        for (const auto& entry : m_cache)
        {
            if (entry.table.data() == bytes.data() && entry.table.size() == bytes.size() &&
                offset >= entry.begin && offset <= entry.end)
            {
                return std::string_view(reinterpret_cast<const char*>(bytes.data() + offset),
                    entry.end - offset);
            }
        }
        const auto available = bytes.size() - offset;
        const auto count = available < m_remaining ? available : m_remaining;
        if (count == 0)
        {
            return std::unexpected(s_error{e_error::name_work_limit});
        }
        const auto start = bytes.data() + offset;
        const auto end = static_cast<const std::uint8_t*>(std::memchr(start, 0, count));
        if (!end)
        {
            m_remaining -= count;
            return std::unexpected(s_error{count < available ? e_error::name_work_limit : e_error::bad_name});
        }
        const auto length = static_cast<std::size_t>(end - start);
        m_remaining -= length + 1u;
        m_cache[m_next] = {bytes, offset, offset + length};
        m_next = (m_next + 1u) % m_cache.size();
        return std::string_view(reinterpret_cast<const char*>(start), length);
    }

    // Bound comparisons of equally long names as well as byte scans.
    t_result<bool> equal(std::string_view a, std::string_view b)
    {
        if (a.size() != b.size())
        {
            return false;
        }
        if (a.empty() || a.data() == b.data())
        {
            return true;
        }
        if (a.size() > m_remaining)
        {
            return std::unexpected(s_error{e_error::name_work_limit});
        }
        m_remaining -= a.size();
        return a == b;
    }

private:
    struct s_interval
    {
        std::span<const std::uint8_t> table{};
        std::size_t begin{}, end{};
    };

    std::array<s_interval,16> m_cache{};
    std::size_t m_remaining, m_next{};
};

namespace detail
{
inline t_result<std::string_view> inspection_name(std::span<const std::uint8_t> bytes,
    std::uint32_t offset, std::size_t index, c_name_lookup* lookup)
{
    if (lookup)
    {
        const auto name = lookup->resolve(bytes, offset);
        if (!name)
        {
            return std::unexpected(s_error{name.error().code, index});
        }
        return name;
    }
    const auto name = string_at(bytes, offset);
    if (!name)
    {
        return std::unexpected(s_error{e_error::bad_name, index});
    }
    return *name;
}
}

// Non-owning inspection view. The backing bytes must outlive this view and
// all returned string views and must not be modified while in use.
class c_file
{
public:
    static t_result<c_file> open(std::span<const std::uint8_t> bytes)
    {
        if (bytes.size() < 52)
        {
            return std::unexpected(s_error{e_error::truncated_header});
        }
        if (bytes[0] != 0x7f || bytes[1] != 'E' || bytes[2] != 'L' || bytes[3] != 'F')
        {
            return std::unexpected(s_error{e_error::bad_magic});
        }
        if (bytes[4] != 1 || bytes[5] != 1)
        {
            return std::unexpected(s_error{e_error::unsupported_encoding});
        }
        if (bytes[6] != 1 || detail::u32(bytes, 20) != 1)
        {
            return std::unexpected(s_error{e_error::bad_version});
        }
        if (detail::u16(bytes, 18) != 8)
        {
            return std::unexpected(s_error{e_error::unsupported_machine});
        }
        if (detail::u16(bytes, 40) != 52)
        {
            return std::unexpected(s_error{e_error::bad_header_size});
        }
        s_header header{detail::u16(bytes, 16), detail::u16(bytes, 18),
            detail::u32(bytes, 24), detail::u32(bytes, 28), detail::u32(bytes, 32),
            detail::u32(bytes, 36), detail::u16(bytes, 42), detail::u16(bytes, 44),
            detail::u16(bytes, 46), detail::u16(bytes, 48), detail::u16(bytes, 50)};
        if (header.phnum == 0xffffu || header.shnum >= 0xff00u ||
            header.shstrndx >= 0xff00u || (header.shnum == 0 && header.shoff != 0))
        {
            return std::unexpected(s_error{e_error::extended_numbering});
        }
        if (!valid_table(bytes, header.phoff, header.phentsize, header.phnum, 32) ||
            !valid_table(bytes, header.shoff, header.shentsize, header.shnum, 40) ||
            (header.shstrndx != 0 && header.shstrndx >= header.shnum))
        {
            return std::unexpected(s_error{e_error::bad_table});
        }
        c_file file(bytes, header);
        for (unsigned i = 0; i < header.phnum; ++i)
        {
            const auto p = *file.program(i);
            if (!detail::fits(bytes, p.offset, p.filesz) || !detail::alignment(p.align) ||
                (p.type == pt_load && (p.filesz > p.memsz ||
                 (p.align > 1 && p.offset % p.align != p.vaddr % p.align))))
            {
                return std::unexpected(s_error{e_error::bad_segment, i});
            }
        }
        for (unsigned i = 0; i < header.shnum; ++i)
        {
            const auto s = *file.section(i);
            if ((i == 0 && s.type != sht_null) ||
                (s.type != sht_null && (!detail::alignment(s.addralign) ||
                 (s.type != sht_nobits && !detail::fits(bytes, s.offset, s.size)))))
            {
                return std::unexpected(s_error{e_error::bad_section, i});
            }
        }
        if (header.shstrndx != 0 && !file.valid_strings(header.shstrndx))
        {
            return std::unexpected(s_error{e_error::bad_string_table, header.shstrndx});
        }
        return file;
    }

    const s_header& header() const { return m_header; }
    std::span<const std::uint8_t> header_bytes() const { return m_bytes.first(52); }

    std::optional<s_program> program(std::size_t index) const
    {
        if (index >= m_header.phnum)
        {
            return std::nullopt;
        }
        const auto p = static_cast<std::size_t>(m_header.phoff) + index * m_header.phentsize;
        return s_program{detail::u32(m_bytes, p), detail::u32(m_bytes, p + 4),
            detail::u32(m_bytes, p + 8), detail::u32(m_bytes, p + 12), detail::u32(m_bytes, p + 16),
            detail::u32(m_bytes, p + 20), detail::u32(m_bytes, p + 24), detail::u32(m_bytes, p + 28)};
    }

    std::optional<s_section> section(std::size_t index) const
    {
        if (index >= m_header.shnum)
        {
            return std::nullopt;
        }
        const auto p = static_cast<std::size_t>(m_header.shoff) + index * m_header.shentsize;
        return s_section{detail::u32(m_bytes, p), detail::u32(m_bytes, p + 4),
            detail::u32(m_bytes, p + 8), detail::u32(m_bytes, p + 12), detail::u32(m_bytes, p + 16),
            detail::u32(m_bytes, p + 20), detail::u32(m_bytes, p + 24), detail::u32(m_bytes, p + 28),
            detail::u32(m_bytes, p + 32), detail::u32(m_bytes, p + 36)};
    }

    std::optional<std::span<const std::uint8_t>> section_bytes(std::size_t index) const
    {
        const auto s = section(index);
        if (!s || s->type == sht_nobits || s->type == sht_null ||
            !detail::fits(m_bytes, s->offset, s->size))
        {
            return std::nullopt;
        }
        return m_bytes.subspan(s->offset, s->size);
    }

    std::optional<std::span<const std::uint8_t>> program_bytes(std::size_t index) const
    {
        const auto p = program(index);
        if (!p)
        {
            return std::nullopt;
        }
        return m_bytes.subspan(p->offset, p->filesz);
    }

    t_result<std::string_view> section_name(std::size_t index) const
    {
        return section_name_impl(index, nullptr);
    }

    t_result<std::string_view> section_name_with_lookup(std::size_t index, c_name_lookup& lookup) const
    {
        return section_name_impl(index, &lookup);
    }

    t_result<std::size_t> symbol_count(std::size_t index) const
    {
        const auto s = section(index);
        if (!s || (s->type != sht_symtab && s->type != sht_dynsym) ||
            s->entsize < 16 || s->size % s->entsize != 0)
        {
            return std::unexpected(s_error{e_error::bad_entry, index});
        }
        // Some linked EE images retain empty symbol and string
        // sections. No symbol name can be read in that case. Validate
        // the linked section type and file range even when empty;
        // keep the strict nonempty string-table check elsewhere.
        const auto strings = section(s->link);
        const auto data = section_bytes(s->link);
        if (!strings || strings->type != sht_strtab || !data ||
            (!valid_strings(s->link) && !(s->size == 0 && data->empty())))
        {
            return std::unexpected(s_error{e_error::bad_link, index});
        }
        return s->size / s->entsize;
    }

    t_result<s_symbol> symbol(std::size_t section_index, std::size_t index) const
    {
        return symbol_impl(section_index, index, nullptr);
    }

    t_result<s_symbol> symbol_with_lookup(std::size_t section_index, std::size_t index,
        c_name_lookup& lookup) const
    {
        return symbol_impl(section_index, index, &lookup);
    }

    t_result<std::size_t> relocation_count(std::size_t index) const
    {
        const auto s = section(index);
        if (!s || (s->type != sht_rel && s->type != sht_rela) ||
            s->entsize < (s->type == sht_rel ? 8u : 12u) || s->size % s->entsize != 0)
        {
            return std::unexpected(s_error{e_error::bad_entry, index});
        }
        if (!sony_module(m_header.kind()) && !symbol_count(s->link))
        {
            return std::unexpected(s_error{e_error::bad_link, index});
        }
        if (s->info != 0 && s->info >= m_header.shnum)
        {
            return std::unexpected(s_error{e_error::bad_link, index});
        }
        return s->size / s->entsize;
    }

    t_result<s_relocation> relocation(std::size_t section_index, std::size_t index) const
    {
        const auto count = relocation_count(section_index);
        if (!count)
        {
            return std::unexpected(count.error());
        }
        if (index >= *count)
        {
            return std::unexpected(s_error{e_error::bad_entry, index});
        }
        const auto s = *section(section_index);
        const auto bytes = *section_bytes(section_index);
        const auto p = index * s.entsize;
        const auto info = detail::u32(bytes, p + 4);
        const bool sony = sony_module(m_header.kind());
        if (!sony && (info >> 8) >= *symbol_count(s.link))
        {
            return std::unexpected(s_error{e_error::bad_link, index});
        }
        std::optional<std::int64_t> addend;
        if (s.type == sht_rela)
        {
            const auto raw = detail::u32(bytes, p + 8);
            addend = static_cast<std::int64_t>(raw) - ((raw & 0x80000000u) != 0 ? 0x100000000LL : 0LL);
        }
        return s_relocation{detail::u32(bytes, p), info, info >> 8,
            static_cast<std::uint8_t>(info & 0xffu), addend,
            sony ? e_relocation_domain::sony_module : e_relocation_domain::ordinary_elf};
    }

private:
    t_result<std::string_view> section_name_impl(std::size_t index, c_name_lookup* lookup) const
    {
        const auto s = section(index);
        if (!s)
        {
            return std::unexpected(s_error{e_error::bad_section, index});
        }
        if (s->name == 0)
        {
            return std::string_view{};
        }
        if (m_header.shstrndx == 0)
        {
            return std::unexpected(s_error{e_error::bad_name, index});
        }
        return detail::inspection_name(*section_bytes(m_header.shstrndx), s->name, index, lookup);
    }

    t_result<s_symbol> symbol_impl(std::size_t section_index, std::size_t index,
        c_name_lookup* lookup) const
    {
        const auto count = symbol_count(section_index);
        if (!count)
        {
            return std::unexpected(count.error());
        }
        if (index >= *count)
        {
            return std::unexpected(s_error{e_error::bad_entry, index});
        }
        const auto s = *section(section_index);
        const auto data = *section_bytes(section_index);
        const auto p = index * s.entsize;
        const auto offset = detail::u32(data, p);
        const auto name = detail::inspection_name(*section_bytes(s.link), offset, index, lookup);
        if (!name)
        {
            return std::unexpected(name.error());
        }
        const auto shndx = detail::u16(data, p + 14);
        if (shndx == 0xffffu)
        {
            return std::unexpected(s_error{e_error::extended_numbering, index});
        }
        if (shndx < 0xff00u && shndx != 0 && shndx >= m_header.shnum)
        {
            return std::unexpected(s_error{e_error::bad_link, index});
        }
        return s_symbol{offset, detail::u32(data, p + 4), detail::u32(data, p + 8),
            data[p + 12], data[p + 13], shndx, *name};
    }

    c_file(std::span<const std::uint8_t> bytes, s_header header) : m_bytes(bytes), m_header(header) {}

    static bool valid_table(std::span<const std::uint8_t> bytes, std::uint32_t offset,
                            std::uint16_t stride, std::uint16_t count, unsigned minimum)
    {
        return count == 0 || (offset >= 52 && offset % 4u == 0 && stride >= minimum &&
            stride % 4u == 0 && detail::fits(bytes, offset, std::uint64_t{stride} * count));
    }

    bool valid_strings(std::size_t index) const
    {
        const auto s = section(index);
        const auto data = section_bytes(index);
        return s && s->type == sht_strtab && data && !data->empty() &&
            data->front() == 0 && data->back() == 0;
    }

    std::span<const std::uint8_t> m_bytes;
    s_header m_header;
};
}
}
