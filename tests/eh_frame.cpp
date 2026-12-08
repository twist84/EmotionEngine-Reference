#include <ee_reference/eh_frame.hpp>

#include <initializer_list>

namespace elf = ee_reference::elf;

namespace
{
using t_bytes = std::vector<std::uint8_t>;
using e = elf::e_eh_frame_error;

void word(t_bytes& bytes, std::uint32_t value)
{
    for (unsigned i = 0u; i < 4u; ++i)
    {
        bytes.push_back(static_cast<std::uint8_t>(value >> (i * 8u)));
    }
}

std::size_t record(t_bytes& bytes, t_bytes body)
{
    const auto offset = bytes.size();
    for (; (body.size() % 4u) != 0u;)
    {
        body.push_back(0u);
    }
    word(bytes, static_cast<std::uint32_t>(body.size()));
    bytes.insert(bytes.end(), body.begin(), body.end());
    return offset;
}

std::size_t cie(t_bytes& bytes, std::uint8_t encoding, bool personality = false)
{
    t_bytes body{0u, 0u, 0u, 0u, 1u, 'z'};
    if (personality)
    {
        body.insert(body.end(), {'P', 'L'});
    }
    body.insert(body.end(), {'R', 0u, 1u, 0x7cu, 31u});
    if (personality)
    {
        body.insert(body.end(), {7u, 0x80u});
        word(body, 0x12345678u);
        body.push_back(0u);
    }
    else
    {
        body.push_back(1u);
    }
    body.push_back(encoding);
    return record(bytes, body);
}

std::size_t fde(t_bytes& bytes, std::size_t cie_offset, std::uint32_t location,
    std::uint32_t range, bool personality = false)
{
    t_bytes body;
    word(body, static_cast<std::uint32_t>(bytes.size() + 4u - cie_offset));
    word(body, location);
    word(body, range);
    body.push_back(personality ? std::uint8_t{4u} : std::uint8_t{0u});
    if (personality)
    {
        word(body, 0xabcdef01u);
    }
    return record(bytes, body);
}

bool rejected(const t_bytes& bytes, e expected)
{
    const auto report = elf::observe_eh_frame(bytes, 0x2000u, 0x100u);
    return !report && report.error().code == expected;
}
}

int main()
{
    t_bytes bytes;
    const auto first = cie(bytes, 0u);
    const auto first_fde = fde(bytes, first, 0x1000u, 16u);
    fde(bytes, first, 0x1000u, 16u);
    fde(bytes, first, 0x1004u, 16u);
    const auto second = cie(bytes, 0x1bu, true);
    const auto field = 0x2000u + static_cast<std::uint32_t>(bytes.size()) + 8u;
    const auto second_fde = fde(bytes, second, 0x1000u - field, 8u, true);
    const auto terminator = bytes.size();
    word(bytes, 0u);
    bytes.push_back(0x42u);
    const auto report = elf::observe_eh_frame(bytes, 0x2000u, 0x100u);
    if (!report || report->cies.size() != 2u || report->fdes.size() != 4u ||
        report->section_address != 0x2000u || report->section_file_offset != 0x100u ||
        report->section_size != bytes.size() || report->terminator_offset != terminator ||
        report->uninterpreted_trailing_bytes != 1u)
    {
        return 1;
    }
    const auto& a = report->fdes[0];
    const auto& b = report->fdes[3];
    if (a.record_offset != first_fde || a.location_offset != first_fde + 8u ||
        a.range_offset != first_fde + 12u || a.raw_cie_pointer != first_fde + 4u ||
        a.raw_location != 0x1000u || a.raw_range != 16u || a.start != 0x1000u ||
        a.end != 0x1010u || a.cie_offset != first || a.raw_lsda ||
        report->fdes[1].start != a.start || report->fdes[1].end != a.end ||
        report->fdes[2].start != 0x1004u || b.record_offset != second_fde ||
        b.cie_offset != second || b.start != 0x1000u || b.end != 0x1008u ||
        b.raw_lsda != 0xabcdef01u || report->cies[1].raw_personality != 0x12345678u ||
        report->cies[1].data_alignment != -4 || report->cies[1].return_register != 31u)
    {
        return 2;
    }
    for (const auto encoding : {std::uint8_t{0x03u}, std::uint8_t{0x0bu}})
    {
        t_bytes boundary;
        cie(boundary, encoding);
        fde(boundary, 0u, 0xfffffffcu, 4u);
        const auto observed = elf::observe_eh_frame(boundary, 0x2000u, 0u);
        if (!observed || observed->fdes[0].end != 0x100000000ULL)
        {
            return 3;
        }
    }
    t_bytes plain;
    record(plain, {0u, 0u, 0u, 0u, 1u, 0u, 1u, 0x7cu, 31u});
    t_bytes body;
    word(body, static_cast<std::uint32_t>(plain.size() + 4u));
    word(body, 0x1000u);
    word(body, 4u);
    record(plain, body);
    if (!elf::observe_eh_frame(plain, 0x2000u, 0u))
    {
        return 4;
    }
    if (!rejected({1u, 0u}, e::truncated) ||
        !rejected({0xffu, 0xffu, 0xffu, 0xffu}, e::unsupported_length) ||
        !rejected({4u, 0u, 0u, 0u}, e::truncated) ||
        !rejected({1u, 0u, 0u, 0u, 0u}, e::bad_record))
    {
        return 5;
    }
    t_bytes invalid;
    cie(invalid, 0x9bu);
    if (!rejected(invalid, e::unsupported_encoding))
    {
        return 6;
    }
    invalid.clear();
    cie(invalid, 0u);
    invalid[8] = 2u;
    if (!rejected(invalid, e::unsupported_version))
    {
        return 7;
    }
    invalid.clear();
    cie(invalid, 0u);
    invalid[10] = 'Q';
    if (!rejected(invalid, e::unsupported_augmentation))
    {
        return 8;
    }
    invalid.clear();
    record(invalid, {0u, 0u, 0u, 0u, 1u, 0u, 0x80u, 0x80u, 0x80u, 0x80u, 0x80u});
    if (!rejected(invalid, e::bad_leb))
    {
        return 9;
    }
    invalid.clear();
    cie(invalid, 0u);
    const auto at = fde(invalid, 0u, 0x1000u, 4u);
    invalid[at + 4u] = 1u;
    if (!rejected(invalid, e::bad_cie_reference))
    {
        return 10;
    }
    for (const auto location : {0u, 0x1001u, 0xfffffffcu})
    {
        invalid.clear();
        cie(invalid, 0u);
        fde(invalid, 0u, location, 8u);
        if (!rejected(invalid, e::bad_range))
        {
            return 11;
        }
    }
    for (const auto range : {0u, 3u, 0xfffffffcu})
    {
        invalid.clear();
        cie(invalid, 0x1bu);
        fde(invalid, 0u, 4u, range);
        if (!rejected(invalid, e::bad_range))
        {
            return 12;
        }
    }
    invalid.clear();
    cie(invalid, 0x1bu);
    fde(invalid, 0u, 0x80000000u, 4u);
    if (!rejected(invalid, e::bad_range))
    {
        return 13;
    }
    invalid.clear();
    cie(invalid, 0u);
    const auto fde_offset = fde(invalid, 0u, 0x1000u, 4u);
    invalid[fde_offset + 16u] = 1u;
    if (!rejected(invalid, e::unsupported_augmentation))
    {
        return 14;
    }
    const auto record_limit = elf::observe_eh_frame(bytes, 0x2000u, 0u, {bytes.size(), 1u});
    const auto byte_limit = elf::observe_eh_frame(bytes, 0x2000u, 0u, {bytes.size() - 1u, 100u});
    const auto coordinate = elf::observe_eh_frame(bytes, 0xfffffffcu, 0u);
    const auto file_offset = elf::observe_eh_frame(bytes, 0x2000u, UINT64_MAX);
    if (record_limit || record_limit.error().code != e::record_limit ||
        byte_limit || byte_limit.error().code != e::section_limit ||
        coordinate || coordinate.error().code != e::bad_coordinates ||
        file_offset || file_offset.error().code != e::bad_coordinates)
    {
        return 15;
    }
    return 0;
}
