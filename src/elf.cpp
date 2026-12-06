#include <ee_reference/elf.hpp>

#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace elf = ee_reference::elf;

namespace
{
constexpr std::uint64_t max_file_bytes = 256ULL * 1024ULL * 1024ULL;
constexpr std::size_t max_entries = 1000000;

std::string hex32(std::uint32_t word)
{
    std::string result = "0x00000000";
    for (unsigned i = 0; i < 8; ++i)
    {
        result[9u - i] = "0123456789abcdef"[(word >> (4u * i)) & 15u];
    }
    return result;
}

// File names and symbol strings may contain arbitrary bytes, not UTF-8.
std::string quoted(std::string_view value)
{
    std::string result = "\"";
    for (const char ch : value)
    {
        const auto byte = static_cast<unsigned char>(ch);
        if (byte == '"' || byte == '\\')
        {
            result += '\\';
            result += ch;
        }
        else if (byte < 32u || byte >= 127u)
        {
            result += "\\x";
            result += "0123456789abcdef"[byte >> 4u];
            result += "0123456789abcdef"[byte & 15u];
        }
        else
        {
            result += ch;
        }
    }
    result += '"';
    return result;
}

bool report_error(elf::s_error error)
{
    std::cerr << "error: " << elf::error_name(error.code) << " (index "
              << error.index << ")\n";
    return false;
}

bool metadata(std::uint32_t type, bool program, std::span<const std::uint8_t> bytes)
{
    if (type == elf::sony_iop_module || type == elf::sony_ee_module)
    {
        const auto module = elf::parse_module(bytes, type == elf::sony_ee_module);
        if (!module)
        {
            return report_error(module.error());
        }
        std::cout << "  " << (module->ee ? "EEMOD" : "IOPMOD")
                  << " name=" << quoted(module->name)
                  << " version=" << hex32(module->version)
                  << " moduleinfo=" << hex32(module->moduleinfo)
                  << " entry=" << hex32(module->entry)
                  << " gp=" << hex32(module->gp_value)
                  << " text=" << module->text_size << " data=" << module->data_size
                  << " bss=" << module->bss_size << '\n';
        if (module->ee)
        {
            std::cout << "  ERX library address=" << hex32(module->erx_lib_addr)
                      << " size=" << module->erx_lib_size
                      << " stub address=" << hex32(module->erx_stub_addr)
                      << " size=" << module->erx_stub_size << '\n';
        }
    }
    else if (type == (program ? elf::pt_reginfo : elf::sht_reginfo))
    {
        const auto info = elf::parse_reginfo(bytes);
        if (!info)
        {
            return report_error(info.error());
        }
        std::cout << "  REGINFO gp=" << hex32(info->gp_value)
                  << " gprmask=" << hex32(info->gprmask);
        for (unsigned i = 0; i < 4; ++i)
        {
            std::cout << " cprmask" << i << '=' << hex32(info->cprmask[i]);
        }
        std::cout << '\n';
    }
    return true;
}

bool inspect(const elf::c_file& file)
{
    const auto& header = file.header();
    std::cout << elf::kind_name(header.kind()) << " type=" << hex32(header.type)
              << " entry=" << hex32(header.entry) << " flags=" << hex32(header.flags)
              << " r5900_flag=" << (header.r5900_flag() ? "yes" : "no") << '\n';
    std::cout << "programs=" << header.phnum << " sections=" << header.shnum << '\n';
    for (unsigned i = 0; i < header.phnum; ++i)
    {
        const auto p = *file.program(i);
        std::cout << "PH[" << i << "] type=" << hex32(p.type)
                  << " offset=" << hex32(p.offset) << " vaddr=" << hex32(p.vaddr)
                  << " paddr=" << hex32(p.paddr) << " filesz=" << p.filesz
                  << " memsz=" << p.memsz << " flags=" << hex32(p.flags)
                  << " align=" << p.align << '\n';
        if (!metadata(p.type, true, *file.program_bytes(i)))
        {
            return false;
        }
    }
    std::size_t remaining = max_entries;
    for (unsigned i = 0; i < header.shnum; ++i)
    {
        const auto s = *file.section(i);
        const auto name = file.section_name(i);
        if (!name)
        {
            return report_error(name.error());
        }
        std::cout << "SH[" << i << "] name=" << quoted(*name)
                  << " type=" << hex32(s.type) << " offset=" << hex32(s.offset)
                  << " addr=" << hex32(s.addr) << " size=" << s.size
                  << " flags=" << hex32(s.flags) << " link=" << s.link
                  << " info=" << s.info << " entsize=" << s.entsize << '\n';
        if (const auto bytes = file.section_bytes(i); bytes && !metadata(s.type, false, *bytes))
        {
            return false;
        }
        const bool symbols = s.type == elf::sht_symtab || s.type == elf::sht_dynsym;
        const bool relocs = s.type == elf::sht_rel || s.type == elf::sht_rela;
        if (!symbols && !relocs)
        {
            continue;
        }
        const auto count = symbols ? file.symbol_count(i) : file.relocation_count(i);
        if (!count)
        {
            return report_error(count.error());
        }
        if (*count > remaining)
        {
            std::cerr << "error: inspection entry limit exceeded\n";
            return false;
        }
        remaining -= *count;
        for (std::size_t index = 0; index < *count; ++index)
        {
            if (symbols)
            {
                const auto symbol = file.symbol(i, index);
                if (!symbol)
                {
                    return report_error(symbol.error());
                }
                std::cout << "  SYM[" << index << "] name=" << quoted(symbol->name)
                          << " value=" << hex32(symbol->value) << " size=" << symbol->size
                          << " info=" << static_cast<unsigned>(symbol->info)
                          << " other=" << static_cast<unsigned>(symbol->other)
                          << " shndx=" << symbol->shndx << '\n';
            }
            else
            {
                const auto relocation = file.relocation(i, index);
                if (!relocation)
                {
                    return report_error(relocation.error());
                }
                const auto* kind = elf::find_relocation_kind(relocation->type);
                const bool sony = relocation->domain == elf::e_relocation_domain::sony_module;
                std::cout << "  REL[" << index << "] offset=" << hex32(relocation->offset)
                          << " info=" << hex32(relocation->info)
                          << " domain=" << (sony ? "sony" : "ordinary")
                          << " type=" << static_cast<unsigned>(relocation->type)
                          << ' ' << (kind != nullptr ? kind->name : "unknown")
                          << (sony ? " raw_high24=" : " symbol=") << relocation->symbol_field;
                if (relocation->explicit_addend)
                {
                    std::cout << " explicit_addend=" << *relocation->explicit_addend;
                }
                if (sony && kind != nullptr &&
                    (header.kind() == elf::e_file_kind::irx || header.kind() == elf::e_file_kind::irx_v2))
                {
                    std::cout << " pinned_irx_support=" << (kind->pinned_irx_loader_supported ? "yes" : "no");
                }
                std::cout << '\n';
            }
        }
    }
    return true;
}
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: ee-elf FILE\n";
        return 2;
    }
    std::ifstream stream(argv[1], std::ios::binary | std::ios::ate);
    if (!stream)
    {
        std::cerr << "error: cannot open file\n";
        return 1;
    }
    const auto end = stream.tellg();
    if (end < std::streampos{0} || static_cast<std::uint64_t>(static_cast<std::streamoff>(end)) > max_file_bytes)
    {
        std::cerr << "error: invalid file size or file exceeds 256 MiB\n";
        return 1;
    }
    const auto size = static_cast<std::size_t>(static_cast<std::streamoff>(end));
    std::vector<std::uint8_t> bytes(size);
    stream.seekg(0);
    if (!stream || (size != 0 && !stream.read(reinterpret_cast<char*>(bytes.data()),
                                             static_cast<std::streamsize>(size))))
    {
        std::cerr << "error: cannot read file\n";
        return 1;
    }
    const auto file = elf::c_file::open(bytes);
    if (!file)
    {
        report_error(file.error());
        return 1;
    }
    return inspect(*file) ? 0 : 1;
}
