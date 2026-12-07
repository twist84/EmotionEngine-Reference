#include <ee_reference/elf.hpp>
#include <ee_reference/primary_constraints.hpp>
#include <ee_reference/reference.hpp>

#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

namespace ee = ee_reference;

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        return 1;
    }
    std::ifstream input(argv[1], std::ios::binary | std::ios::ate);
    const auto length = input.tellg();
    if (length < 52 || length > 16 * 1024 * 1024)
    {
        return 2;
    }
    std::vector<std::uint8_t> data(static_cast<std::size_t>(length));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size())))
    {
        return 2;
    }
    const auto file = ee::elf::c_file::open(data);
    if (!file || file->header().kind() != ee::elf::e_file_kind::relocatable)
    {
        return 3;
    }
    std::cout << "H\t" << std::hex << file->header().flags << std::dec
        << '\t' << file->header().r5900_flag() << '\n';
    std::size_t words = 0u;
    for (unsigned index = 1u; index < file->header().shnum; ++index)
    {
        const auto section = *file->section(index);
        std::cout << "Q\t" << index << '\t' << section.name << '\t' << section.type
            << '\t' << section.flags << '\t' << section.size << '\t' << section.addralign << '\n';
        if ((section.flags & 4u) != 0u)
        {
            const auto bytes = file->section_bytes(index);
            if (section.type != 1u || !bytes || bytes->size() % 4u != 0u)
            {
                return 4;
            }
            for (std::size_t off = 0u; off < bytes->size(); off += 4u)
            {
                const auto raw = std::uint32_t{(*bytes)[off]} |
                    (std::uint32_t{(*bytes)[off + 1u]} << 8u) |
                    (std::uint32_t{(*bytes)[off + 2u]} << 16u) |
                    (std::uint32_t{(*bytes)[off + 3u]} << 24u);
                const auto decoded = ee::decode_ee(raw);
                const auto* ins = decoded.instruction;
                std::cout << "W\t" << index << '\t' << off << '\t'
                    << std::hex << std::setw(8) << std::setfill('0') << raw << std::dec
                    << '\t' << (ins ? ins->identity : "-")
                    << '\t' << (ins ? ins->name : "-")
                    << '\t' << static_cast<unsigned>(decoded.status)
                    << '\t' << static_cast<unsigned>(ins ? ee::specified_encoding_fields(*ins,raw) :
                        ee::e_spec_constraint::no_observation) << '\n';
                ++words;
            }
        }
        if (section.type == ee::elf::sht_symtab)
        {
            const auto count = file->symbol_count(index);
            if (!count)
            {
                return 5;
            }
            for (std::size_t i = 0u; i < *count; ++i)
            {
                const auto symbol = file->symbol(index,i);
                if (!symbol)
                {
                    return 5;
                }
                std::cout << "S\t" << index << '\t' << i << '\t' << symbol->shndx
                    << '\t' << symbol->value << '\t' << symbol->size << '\t';
                // Exact symbol bytes, without TSV escaping or text assumptions.
                for (const unsigned char ch : symbol->name)
                {
                    std::cout << std::hex << std::setw(2) << std::setfill('0')
                        << static_cast<unsigned>(ch);
                }
                std::cout << std::dec << '\n';
                std::cout << "T\t" << index << '\t' << i << '\t'
                    << static_cast<unsigned>(symbol->info) << '\t'
                    << static_cast<unsigned>(symbol->other) << '\n';
            }
        }
        if (section.type == ee::elf::sht_rel || section.type == ee::elf::sht_rela)
        {
            const auto count = file->relocation_count(index);
            if (!count)
            {
                return 6;
            }
            for (std::size_t i = 0u; i < *count; ++i)
            {
                const auto rel = file->relocation(index,i);
                if (!rel)
                {
                    return 6;
                }
                std::cout << "R\t" << index << '\t' << section.info << '\t' << section.link
                    << '\t' << rel->offset << '\t' << rel->info << '\t';
                if (rel->explicit_addend)
                {
                    std::cout << *rel->explicit_addend;
                }
                else
                {
                    std::cout << '-';
                }
                std::cout << '\n';
            }
        }
    }
    return words != 0u && std::cout ? 0 : 7;
}
