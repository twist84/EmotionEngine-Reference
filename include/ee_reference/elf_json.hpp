#pragma once

#include <ee_reference/elf.hpp>
#include <ee_reference/version.hpp>

#include <ostream>

namespace ee_reference::elf
{
enum class e_inspection_json_error { malformed, entry_limit, name_limit, output };

struct s_inspection_json_error
{
    e_inspection_json_error code;
    std::optional<s_error> parser_error;
};

namespace detail
{
inline constexpr std::size_t inspection_max_entries = 1000000;
inline constexpr std::size_t inspection_max_name_bytes = 16u * 1024u * 1024u;

// Charge raw bytes or entries before serialization, irrespective of encoding.
constexpr bool consume_inspection_budget(std::size_t& remaining, std::size_t amount)
{
    if (amount > remaining)
    {
        return false;
    }
    remaining -= amount;
    return true;
}
}

namespace json_detail
{
inline void byte_hex(std::ostream& out, unsigned value)
{
    constexpr char digits[] = "0123456789abcdef";
    out.put(digits[(value >> 4) & 15u]);
    out.put(digits[value & 15u]);
}

inline void name_hex(std::ostream& out, std::string_view value)
{
    out.put('"');
    for (const char ch : value)
    {
        byte_hex(out, static_cast<unsigned char>(ch));
    }
    out.put('"');
}

// Generated identity labels are ASCII; arbitrary file names use name_hex.
inline void identity(std::ostream& out, std::string_view value)
{
    out.put('"');
    for (const char ch : value)
    {
        const auto byte = static_cast<unsigned char>(ch);
        if (ch == '"' || ch == '\\')
        {
            out.put('\\');
            out.put(ch);
        }
        else if (byte < 32u || byte >= 127u)
        {
            out << "\\u00";
            byte_hex(out, byte);
        }
        else
        {
            out.put(ch);
        }
    }
    out.put('"');
}

inline void begin(std::ostream& out, std::string_view kind)
{
    out << std::dec << std::noshowpos << "{\"kind\":";
    identity(out, kind);
    out << ",\"interchange_version\":" << interchange_version
        << ",\"association\":\"embedded_elf\"";
}

inline void type_name(std::ostream& out, std::string_view field, std::uint32_t value)
{
    out << ",\"type_name\":";
    if (const auto* record = find_elf_value(field, value))
    {
        identity(out, record->name);
    }
    else
    {
        out << "null";
    }
}

inline void reginfo(std::ostream& out, const s_reginfo& info, bool program,
    std::size_t index, std::uint32_t offset)
{
    begin(out, "elf_reginfo");
    out << ",\"scope\":\"" << (program ? "program" : "section")
        << "\",\"index\":" << index << ",\"file_offset\":" << offset
        << ",\"gprmask\":" << info.gprmask << ",\"cprmask\":["
        << info.cprmask[0] << ',' << info.cprmask[1] << ','
        << info.cprmask[2] << ',' << info.cprmask[3] << "],\"gp_value\":" << info.gp_value
        << "}\n";
}
inline void module(std::ostream& out, const s_module& record, bool program,
    std::size_t index, std::uint32_t offset)
{
    begin(out, "sony_module_metadata");
    out << ",\"scope\":\"" << (program ? "program" : "section")
        << "\",\"index\":" << index << ",\"file_offset\":" << offset
        << ",\"module_kind\":\"" << (record.ee ? "ee" : "iop")
        << "\",\"name_hex\":";
    name_hex(out, record.name);
    out << ",\"moduleinfo\":" << record.moduleinfo << ",\"entry\":" << record.entry
        << ",\"gp_value\":" << record.gp_value << ",\"text_size\":" << record.text_size
        << ",\"data_size\":" << record.data_size << ",\"bss_size\":" << record.bss_size
        << ",\"version\":" << record.version << ",\"erx\":";
    if (record.ee)
    {
        out << "{\"lib_addr\":" << record.erx_lib_addr << ",\"lib_size\":" << record.erx_lib_size
            << ",\"stub_addr\":" << record.erx_stub_addr << ",\"stub_size\":" << record.erx_stub_size << '}';
    }
    else
    {
        out << "null";
    }
    out << "}\n";
}
}

// Emits bounded JSON Lines in header/program/section order. On failure a
// partial stream may already exist: only a successful return and summary
// constitute a completed inspection. No relocation or GP selection occurs.
inline std::expected<void, s_inspection_json_error> write_elf_inspection_jsonl(
    std::ostream& out, const c_file& file, std::size_t max_entries = detail::inspection_max_entries,
    std::size_t max_name_bytes = detail::inspection_max_name_bytes)
{
    using json_detail::begin;
    const auto malformed = [](s_error error)
    {
        return std::unexpected(s_inspection_json_error{e_inspection_json_error::malformed, error});
    };
    const auto output_error = std::unexpected(s_inspection_json_error{e_inspection_json_error::output, {}});
    const auto name_error = std::unexpected(s_inspection_json_error{e_inspection_json_error::name_limit, {}});
    const auto entry_error = std::unexpected(s_inspection_json_error{e_inspection_json_error::entry_limit, {}});
    const auto& h = file.header();
    c_name_lookup names;
    begin(out, "elf_header");
    out << ",\"ident_hex\":\"";
    for (const auto byte : file.header_bytes().first(16))
    {
        json_detail::byte_hex(out, byte);
    }
    out << "\",\"type\":" << h.type << ",\"file_kind\":";
    json_detail::identity(out, kind_name(h.kind()));
    out << ",\"machine\":" << h.machine << ",\"version\":1,\"ehsize\":52"
        << ",\"entry\":" << h.entry << ",\"phoff\":" << h.phoff << ",\"shoff\":" << h.shoff
        << ",\"flags\":" << h.flags << ",\"phentsize\":" << h.phentsize << ",\"phnum\":" << h.phnum
        << ",\"shentsize\":" << h.shentsize << ",\"shnum\":" << h.shnum
        << ",\"shstrndx\":" << h.shstrndx << ",\"r5900_flag\":"
        << (h.r5900_flag() ? "true" : "false") << "}\n";
    if (!out)
    {
        return output_error;
    }
    std::size_t reginfos = 0;
    std::size_t modules = 0;
    std::size_t symbols = 0;
    std::size_t relocations = 0;
    for (unsigned i = 0; i < h.phnum; ++i)
    {
        const auto p = *file.program(i);
        begin(out, "elf_program_header");
        out << ",\"index\":" << i << ",\"type\":" << p.type;
        json_detail::type_name(out, "p_type", p.type);
        out << ",\"offset\":" << p.offset << ",\"vaddr\":" << p.vaddr << ",\"paddr\":" << p.paddr
            << ",\"filesz\":" << p.filesz << ",\"memsz\":" << p.memsz << ",\"flags\":" << p.flags
            << ",\"align\":" << p.align << "}\n";
        if (p.type == pt_reginfo)
        {
            const auto info = parse_reginfo(*file.program_bytes(i));
            if (!info)
            {
                return malformed(info.error());
            }
            json_detail::reginfo(out, *info, true, i, p.offset);
            ++reginfos;
        }
        if (p.type == sony_iop_module || p.type == sony_ee_module)
        {
            const auto mod = parse_module(*file.program_bytes(i), p.type == sony_ee_module);
            if (!mod)
            {
                return malformed(mod.error());
            }
            if (!detail::consume_inspection_budget(max_name_bytes, mod->name.size()))
            {
                return name_error;
            }
            json_detail::module(out, *mod, true, i, p.offset);
            ++modules;
        }
        if (!out)
        {
            return output_error;
        }
    }
    for (unsigned i = 0; i < h.shnum; ++i)
    {
        const auto s = *file.section(i);
        const auto name = file.section_name_with_lookup(i, names);
        if (!name)
        {
            return malformed(name.error());
        }
        if (!detail::consume_inspection_budget(max_name_bytes, name->size()))
        {
            return name_error;
        }
        begin(out, "elf_section_header");
        out << ",\"index\":" << i << ",\"name_offset\":" << s.name << ",\"name_hex\":";
        json_detail::name_hex(out, *name);
        out << ",\"type\":" << s.type;
        json_detail::type_name(out, "sh_type", s.type);
        out << ",\"flags\":" << s.flags << ",\"addr\":" << s.addr << ",\"offset\":" << s.offset
            << ",\"size\":" << s.size << ",\"link\":" << s.link << ",\"info\":" << s.info
            << ",\"addralign\":" << s.addralign << ",\"entsize\":" << s.entsize
            << ",\"file_backed\":" << (file.section_bytes(i) ? "true" : "false") << "}\n";
        if (s.type == sht_reginfo)
        {
            const auto bytes = file.section_bytes(i);
            if (!bytes)
            {
                return malformed({e_error::bad_metadata, i});
            }
            const auto info = parse_reginfo(*bytes);
            if (!info)
            {
                return malformed(info.error());
            }
            json_detail::reginfo(out, *info, false, i, s.offset);
            ++reginfos;
        }
        if (s.type == sony_iop_module || s.type == sony_ee_module)
        {
            const auto bytes = file.section_bytes(i);
            if (!bytes)
            {
                return malformed({e_error::bad_metadata, i});
            }
            const auto mod = parse_module(*bytes, s.type == sony_ee_module);
            if (!mod)
            {
                return malformed(mod.error());
            }
            if (!detail::consume_inspection_budget(max_name_bytes, mod->name.size()))
            {
                return name_error;
            }
            json_detail::module(out, *mod, false, i, s.offset);
            ++modules;
        }
        if (!out)
        {
            return output_error;
        }
        const bool symbol_table = s.type == sht_symtab || s.type == sht_dynsym;
        const bool relocation_table = s.type == sht_rel || s.type == sht_rela;
        if (!symbol_table && !relocation_table)
        {
            continue;
        }
        const auto count = symbol_table ? file.symbol_count(i) : file.relocation_count(i);
        if (!count)
        {
            return malformed(count.error());
        }
        if (!detail::consume_inspection_budget(max_entries, *count))
        {
            return entry_error;
        }
        for (std::size_t index = 0; index < *count; ++index)
        {
            const auto offset = std::uint64_t{s.offset} + std::uint64_t{index} * s.entsize;
            if (symbol_table)
            {
                const auto sym = file.symbol_with_lookup(i, index, names);
                if (!sym)
                {
                    return malformed(sym.error());
                }
                if (!detail::consume_inspection_budget(max_name_bytes, sym->name.size()))
                {
                    return name_error;
                }
                begin(out, "elf_symbol");
                out << ",\"section_index\":" << i << ",\"index\":" << index
                    << ",\"file_offset\":" << offset << ",\"name_offset\":" << sym->name_offset
                    << ",\"name_hex\":";
                json_detail::name_hex(out, sym->name);
                out << ",\"value\":" << sym->value << ",\"size\":" << sym->size
                    << ",\"info\":" << static_cast<unsigned>(sym->info)
                    << ",\"other\":" << static_cast<unsigned>(sym->other)
                    << ",\"shndx\":" << sym->shndx << "}\n";
                ++symbols;
            }
            else
            {
                const auto rel = file.relocation(i, index);
                if (!rel)
                {
                    return malformed(rel.error());
                }
                const bool sony = rel->domain == e_relocation_domain::sony_module;
                begin(out, "elf_relocation");
                out << ",\"section_index\":" << i << ",\"index\":" << index
                    << ",\"file_offset\":" << offset << ",\"domain\":\""
                    << (sony ? "sony_module" : "ordinary_elf")
                    << "\",\"offset_raw\":" << rel->offset << ",\"info_raw\":" << rel->info
                    << ",\"high24_raw\":" << rel->symbol_field
                    << ",\"type\":" << static_cast<unsigned>(rel->type) << ",\"type_name\":";
                if (const auto* kind = find_relocation_kind(rel->type))
                {
                    json_detail::identity(out, kind->name);
                }
                else
                {
                    out << "null";
                }
                out << ",\"symbol_index\":";
                if (sony)
                {
                    out << "null,\"symbol_table\":null";
                }
                else
                {
                    out << rel->symbol_field << ",\"symbol_table\":" << s.link;
                }
                out << ",\"explicit_addend\":";
                if (rel->explicit_addend)
                {
                    out << *rel->explicit_addend;
                }
                else
                {
                    out << "null";
                }
                out << "}\n";
                ++relocations;
            }
            if (!out)
            {
                return output_error;
            }
        }
    }
    begin(out, "elf_inspection_summary");
    out << ",\"programs\":" << h.phnum << ",\"sections\":" << h.shnum
        << ",\"symbols\":" << symbols << ",\"relocations\":" << relocations
        << ",\"reginfos\":" << reginfos << ",\"modules\":" << modules << "}\n";
    if (!out)
    {
        return output_error;
    }
    return {};
}
}
