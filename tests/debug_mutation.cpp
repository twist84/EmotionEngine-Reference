#include <ee_reference/dwarf1.hpp>
#include <ee_reference/mdebug.hpp>

#include <array>
#include <limits>

namespace elf = ee_reference::elf;

template<std::size_t t_size>
void put(std::array<std::uint8_t,t_size>& bytes, std::size_t offset, std::uint32_t value)
{
    for (unsigned i = 0; i < 4u; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

int main()
{
    // ELF with a DWARF 1 entry, non-file-backed BSS and section names.
    constexpr char names[] = "\0.debug\0.bss\0.shstrtab";
    std::array<std::uint8_t,224u + sizeof(names)> image{};
    image[0] = 0x7fu;
    image[1] = 'E';
    image[2] = 'L';
    image[3] = 'F';
    image[4] = image[5] = image[6] = 1u;
    put(image,16u,0x00080001u);
    put(image,20u,1u);
    put(image,32u,52u);
    put(image,40u,52u);
    put(image,44u,40u << 16u);
    put(image,48u,0x00030004u);
    put(image,92u,1u);
    put(image,96u,1u);
    put(image,108u,212u);
    put(image,112u,12u);
    put(image,132u,8u);
    put(image,136u,8u);
    put(image,148u,0xfffffff0u);
    put(image,152u,32u);
    put(image,172u,13u);
    put(image,176u,3u);
    put(image,188u,224u);
    put(image,192u,sizeof(names));
    put(image,212u,12u);
    put(image,216u,0x00060006u);
    put(image,220u,0x12345678u);
    for (std::size_t i = 0; i < sizeof(names); ++i)
    {
        image[224u + i] = static_cast<std::uint8_t>(names[i]);
    }
    const auto original = elf::c_file::open(image);
    if (!original || original->section_name(1u) != ".debug" || original->section_name(2u) != ".bss" ||
        original->section_name(3u) != ".shstrtab" || original->section_bytes(2u))
    {
        return 1;
    }
    const auto observed = elf::observe_dwarf1(*original);
    if (!observed || observed->size() != 1u || (*observed)[0].file_offset != 212u ||
        (*observed)[0].debug.attributes.size() != 1u ||
        (*observed)[0].debug.attributes[0].scalar != 0x12345678u)
    {
        return 2;
    }
    for (std::size_t size = 0; size <= image.size(); ++size)
    {
        if (elf::c_file::open(std::span(image).first(size)).has_value() != (size == image.size()))
        {
            return 3;
        }
    }
    for (std::size_t bit = 0; bit < image.size() * 8u; ++bit)
    {
        auto mutated = image;
        mutated[bit / 8u] ^= static_cast<std::uint8_t>(1u << (bit % 8u));
        const auto result = elf::c_file::open(mutated);
        if (!result)
        {
            continue;
        }
        for (std::size_t i = 0; i < result->header().shnum; ++i)
        {
            const auto section = result->section(i);
            const auto bytes = result->section_bytes(i);
            if (!section)
            {
                return 4;
            }
            if (section->type == elf::sht_null || section->type == elf::sht_nobits)
            {
                if (bytes)
                {
                    return 5;
                }
            }
            else if (!bytes || section->offset > mutated.size() ||
                section->size > mutated.size() - section->offset ||
                bytes->size() != section->size || bytes->data() != mutated.data() + section->offset)
            {
                return 6;
            }
        }
        if (result->section(result->header().shnum))
        {
            return 7;
        }
        // Exercise the named-section observer even when a bit flip
        // changes the format or the section identity.
        const auto debug = elf::observe_dwarf1(*result);
        if (debug)
        {
            for (const auto& entry : *debug)
            {
                if (entry.section_index >= result->header().shnum ||
                    entry.file_offset != result->section(entry.section_index)->offset)
                {
                    return 8;
                }
            }
        }
    }
    // Block forms: exactly one attribute consumes the whole record.
    using de = elf::e_dwarf1_error;
    for (unsigned form : {3u,4u})
    {
        const unsigned prefix = form == 3u ? 2u : 4u;
        for (unsigned count = 0; count < 256u; ++count)
        {
            std::array<std::uint8_t,32> record{};
            put(record,0u,32u);
            put(record,4u,6u | (form << 16u));
            put(record,8u,count);
            const auto parsed = elf::read_dwarf1(record);
            if (count == 24u - prefix)
            {
                if (!parsed || parsed->records.size() != 1u || parsed->attributes.size() != 1u ||
                    parsed->attributes[0].payload.size() != count ||
                    parsed->attributes[0].raw_value.size() != count + prefix ||
                    parsed->attributes[0].payload.data() != record.data() + 8u + prefix)
                {
                    return 9;
                }
            }
            else if (parsed || (count > 24u - prefix && parsed.error().code != de::truncated_value))
            {
                return 10;
            }
        }
    }
    // Absolute ECOFF table coordinates, independent of header section size.
    constexpr std::array fields{16u,24u,32u,48u,56u,64u,72u,80u,88u};
    constexpr std::array strides{8u,52u,12u,4u,1u,1u,72u,4u,16u};
    constexpr auto max = std::numeric_limits<std::uint32_t>::max();
    for (std::size_t table = 0; table < fields.size(); ++table)
    {
        for (unsigned c = 0; c <= 9u; ++c)
        {
            const std::uint32_t count = c == 9u ? max : c;
            for (unsigned o = 0; o <= 258u; ++o)
            {
                const std::uint32_t offset = o == 258u ? max : o;
                std::array<std::uint8_t,256> bytes{};
                put(bytes,16u,0x01007009u);
                put(bytes,16u + fields[table],count);
                put(bytes,20u + fields[table],offset);
                const bool expected = count == 0u ||
                    std::uint64_t{offset} + std::uint64_t{count} * strides[table] <= bytes.size();
                const auto result = elf::c_mdebug::open(bytes,16u,96u);
                if (result.has_value() != expected)
                {
                    return 11;
                }
                if (result && (table == 1u || table == 2u || table == 8u))
                {
                    const auto read = [&](std::size_t i)
                    {
                        return table == 1u ? result->procedure_bytes(i) : result->symbol_bytes(table == 8u,i);
                    };
                    if (read(count))
                    {
                        return 12;
                    }
                    if (count != 0u)
                    {
                        const auto last = read(count - 1u);
                        if (!last || last->size() != strides[table] ||
                            last->data() != bytes.data() + offset + (count - 1u) * strides[table])
                        {
                            return 13;
                        }
                    }
                }
            }
        }
    }
    return 0;
}
