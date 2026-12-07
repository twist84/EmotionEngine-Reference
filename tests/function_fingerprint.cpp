#include <ee_reference/function_fingerprint.hpp>

#include <array>
#include <vector>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;
using e = a::e_fingerprint_error;
using t_bytes = std::vector<std::uint8_t>;

void put(t_bytes& bytes, std::size_t offset, std::uint32_t value, unsigned width = 4u)
{
    for (unsigned i = 0u; i < width; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (i * 8u));
    }
}

t_bytes fixture(bool alternate)
{
    t_bytes bytes(384u);
    bytes[0] = 0x7fu; bytes[1] = 'E'; bytes[2] = 'L'; bytes[3] = 'F';
    bytes[4] = 1u; bytes[5] = 1u; bytes[6] = 1u;
    put(bytes,16,1,2); put(bytes,18,8,2); put(bytes,20,1);
    put(bytes,32,52); put(bytes,40,52,2); put(bytes,46,40,2); put(bytes,48,5,2);
    // 1: executable PROGBITS; 2: strings; 3: symbols; 4: REL.
    put(bytes,92+4,1); put(bytes,92+8,6); put(bytes,92+16,252);
    put(bytes,92+20,24); put(bytes,92+32,4);
    put(bytes,132+4,3); put(bytes,132+16,276); put(bytes,132+20,5);
    bytes[277] = alternate ? 'b' : 'a'; bytes[278] = 0xffu;
    put(bytes,172+4,2); put(bytes,172+16,284); put(bytes,172+20,32);
    put(bytes,172+24,2); put(bytes,172+28,1); put(bytes,172+36,16);
    put(bytes,300,1); put(bytes,304,alternate ? 0x200u : 0x100u);
    bytes[312] = 0x10u;
    put(bytes,212+4,9); put(bytes,212+16,320); put(bytes,212+20,32);
    put(bytes,212+24,3); put(bytes,212+28,1); put(bytes,212+36,8);
    const std::array words{alternate ? 0x3c081234u : 0x3c080001u,
        alternate ? 0x2508abcdu : 0x25080002u,
        alternate ? 0x0c001234u : 0x0c000040u,
        alternate ? 0x1500fffeu : 0x15000003u,
        0x24020001u,0x03e00008u};
    for (std::size_t i = 0u; i < words.size(); ++i)
    {
        put(bytes,252u + i * 4u,words[i]);
    }
    // Deliberately unsorted record order; shape is word order, not stream order.
    constexpr std::array<unsigned,4> types{4u,5u,10u,6u};
    constexpr std::array<unsigned,4> offsets{8u,0u,12u,4u};
    for (std::size_t i = 0u; i < types.size(); ++i)
    {
        put(bytes,320u+i*8u,offsets[i]);
        put(bytes,324u+i*8u,256u+types[i]);
    }
    return bytes;
}

bool is_error(const std::expected<a::s_function_fingerprint,e>& value, e error)
{
    return !value && value.error() == error;
}

int main()
{
    const auto bytes = fixture(false);
    const auto other = fixture(true);
    const auto file = elf::c_file::open(bytes);
    const auto second = elf::c_file::open(other);
    if (!file || !second)
    {
        return 1;
    }
    const auto x = a::fingerprint_function_range(*file,1,0,24);
    const auto y = a::fingerprint_function_range(*second,1,0,24);
    if (!x || !y || x->raw_hash == y->raw_hash || x->shape_hash != y->shape_hash ||
        x->words[0].normalized != 0x3c080000u || x->words[1].normalized != 0x25080000u ||
        x->words[2].normalized != 0x0c000000u || x->words[3].normalized != 0x15000000u ||
        x->words[4].mask != 0u || !x->words[0].relocation ||
        x->words[0].relocation->symbol_name.size() != 2u ||
        x->words[0].relocation->symbol_name == y->words[0].relocation->symbol_name)
    {
        return 2;
    }
    const auto comparison = a::compare_function_fingerprints(*x,*y);
    if (comparison.same_raw_words || !comparison.same_relocation_shape)
    {
        return 3;
    }
    auto changed = *y;
    changed.words[4].raw ^= 1u;
    changed.words[4].normalized ^= 1u;
    // Equal hash values are deliberately left untouched.
    if (a::compare_function_fingerprints(*x,changed).same_relocation_shape)
    {
        return 4;
    }
    if (!is_error(a::fingerprint_function_range(*file,1,0,24,5),e::work_limit) ||
        !is_error(a::fingerprint_function_range(*file,1,0,24,6,3),e::work_limit) ||
        !is_error(a::fingerprint_function_range(*file,1,0,24,6,4,1),e::work_limit) ||
        !is_error(a::fingerprint_function_range(*file,1,1,4),e::invalid_range) ||
        !is_error(a::fingerprint_function_range(*file,1,0,0),e::invalid_range) ||
        !is_error(a::fingerprint_function_range(*file,2,0,4),e::invalid_range))
    {
        return 5;
    }
    const auto tail = a::fingerprint_function_range(*file,1,16,8);
    if (!tail || tail->words.size() != 2u || tail->words[0].relocation)
    {
        return 6;
    }
    for (unsigned k = 0u; k < 4u; ++k)
    {
        auto malformed = bytes;
        auto expected = e::malformed_relocation;
        switch (k)
        {
        case 0: put(malformed,320,0); expected = e::unsupported_relocation; break;
        case 1: put(malformed,324,258); expected = e::unsupported_relocation; break;
        case 2: put(malformed,328,8); put(malformed,332,260); expected = e::conflicting_relocation; break;
        case 3: put(malformed,320,9); break;
        }
        const auto f = elf::c_file::open(malformed);
        if (!f)
        {
            return 7;
        }
        const auto report = a::fingerprint_function_range(*f,1,0,24);
        if (report || report.error() != expected)
        {
            return 8;
        }
    }
    auto rela = bytes;
    put(rela,212+4,4); put(rela,212+20,12); put(rela,212+36,12);
    put(rela,320,8); put(rela,324,260); put(rela,328,0xfffffffcu);
    const auto rela_file = elf::c_file::open(rela);
    if (!rela_file)
    {
        return 9;
    }
    const auto r = a::fingerprint_function_range(*rela_file,1,0,24);
    if (!r || !r->words[2].relocation || r->words[2].relocation->record.explicit_addend != -4)
    {
        return 10;
    }
    auto executable = bytes;
    put(executable,16,2,2);
    const auto exec = elf::c_file::open(executable);
    if (!exec || !is_error(a::fingerprint_function_range(*exec,1,0,24),e::unsupported_file))
    {
        return 11;
    }
    auto unknown = bytes;
    put(unknown,324,258);
    const auto u = elf::c_file::open(unknown);
    if (!u || !is_error(a::fingerprint_function_range(*u,1,16,8),e::unsupported_relocation))
    {
        return 12;
    }
    const auto front = a::fingerprint_function_range(*u,1,0,8);
    if (!front || front->words.size() != 2u)
    {
        return 13;
    }
    for (const auto raw : {0x7842ffffu,0x7c42ffffu})
    {
        if (a::fingerprint_relocation_mask(6u,raw) != 0xffffu ||
            a::fingerprint_relocation_mask(5u,raw))
        {
            return 14;
        }
        auto quad=bytes;
        put(quad,256,raw);
        const auto q=elf::c_file::open(quad);
        if (!q)
        {
            return 15;
        }
        const auto report=a::fingerprint_function_range(*q,1,0,24);
        if (!report || report->words[1].raw!=raw ||
            report->words[1].normalized!=(raw&0xffff0000u))
        {
            return 16;
        }
    }
    return 0;
}
