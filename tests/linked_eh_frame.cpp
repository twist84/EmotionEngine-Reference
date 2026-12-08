#include <ee_reference/linked_eh_frame.hpp>

#include <array>

namespace elf = ee_reference::elf;
namespace analysis = ee_reference::analysis;

namespace
{
using t_image = std::array<std::uint8_t, 768>;
using e = elf::e_linked_eh_frame_error;
using s = elf::e_frame_section_scope;

void put(t_image& image, std::size_t offset, std::uint32_t value, unsigned count = 4u)
{
    for (unsigned i = 0u; i < count; ++i)
    {
        image[offset + i] = static_cast<std::uint8_t>(value >> (i * 8u));
    }
}

constexpr std::size_t section_offset(std::size_t index)
{
    return 148u + index * 40u;
}

void section(t_image& image, std::size_t index, std::uint32_t name,
    std::uint32_t type, std::uint32_t flags, std::uint32_t addr,
    std::uint32_t offset, std::uint32_t size)
{
    const auto at = section_offset(index);
    put(image, at, name);
    put(image, at + 4u, type);
    put(image, at + 8u, flags);
    put(image, at + 12u, addr);
    put(image, at + 16u, offset);
    put(image, at + 20u, size);
    put(image, at + 32u, 4u);
}

void segment(t_image& image, std::size_t index, std::uint32_t addr,
    std::uint32_t offset, std::uint32_t file_size, std::uint32_t mem_size, std::uint32_t flags)
{
    const auto at = 52u + index * 32u;
    put(image, at, 1u);
    put(image, at + 4u, offset);
    put(image, at + 8u, addr);
    put(image, at + 16u, file_size);
    put(image, at + 20u, mem_size);
    put(image, at + 24u, flags);
    put(image, at + 28u, 4u);
}

t_image fixture()
{
    t_image image{};
    image[0] = 0x7fu; image[1] = 'E'; image[2] = 'L'; image[3] = 'F';
    image[4] = 1u; image[5] = 1u; image[6] = 1u;
    put(image, 16u, 2u, 2u);
    put(image, 18u, 8u, 2u);
    put(image, 20u, 1u);
    put(image, 24u, 0x1000u);
    put(image, 28u, 52u);
    put(image, 32u, 148u);
    put(image, 36u, 0x20920021u);
    put(image, 40u, 52u, 2u);
    put(image, 42u, 32u, 2u);
    put(image, 44u, 3u, 2u);
    put(image, 46u, 40u, 2u);
    put(image, 48u, 6u, 2u);
    put(image, 50u, 1u, 2u);
    segment(image, 0u, 0x1000u, 400u, 64u, 64u, 5u);
    segment(image, 1u, 0x2000u, 480u, 124u, 124u, 4u);
    constexpr char names[] = "\0.eh_frame\0.text\0.vutext\0mixed\0";
    for (std::size_t i = 0u; i < sizeof(names); ++i)
    {
        image[640u + i] = static_cast<std::uint8_t>(names[i]);
    }
    section(image, 1u, 0u, 3u, 0u, 0u, 640u, static_cast<std::uint32_t>(sizeof(names)));
    section(image, 2u, 1u, 1u, 2u, 0x2000u, 480u, 124u);
    section(image, 3u, 11u, 1u, 6u, 0x1000u, 400u, 16u);
    section(image, 4u, 17u, 1u, 6u, 0x1010u, 416u, 16u);
    section(image, 5u, 25u, 1u, 7u, 0x1020u, 432u, 16u);
    // Version-1 CIE, zR absolute pointer, padded 16-byte body.
    put(image, 480u, 16u);
    constexpr std::array<std::uint8_t, 12> cie{1u, 'z', 'R', 0u,
        1u, 0x7cu, 31u, 1u, 0u, 0u, 0u, 0u};
    for (std::size_t i = 0u; i < cie.size(); ++i)
    {
        image[488u + i] = cie[i];
    }
    constexpr std::array<std::uint32_t, 5> starts{0x1000u, 0x1010u, 0x100cu, 0x1020u, 0x3000u};
    for (std::size_t i = 0u; i < starts.size(); ++i)
    {
        const auto at = 500u + i * 20u;
        put(image, at, 16u);
        put(image, at + 4u, static_cast<std::uint32_t>(at + 4u - 480u));
        put(image, at + 8u, starts[i]);
        put(image, at + 12u, 8u);
    }
    // Zero terminator at 600.
    return image;
}

bool rejected(const t_image& image, e expected)
{
    const auto file = elf::c_file::open(image);
    if (!file)
    {
        return false;
    }
    const auto report = elf::observe_linked_eh_frame(*file);
    return !report && report.error().code == expected;
}
}

int main()
{
    const auto image = fixture();
    const auto file = elf::c_file::open(image);
    if (!file)
    {
        return 1;
    }
    const auto report = elf::observe_linked_eh_frame(*file);
    if (!report || report->state != elf::e_linked_eh_frame_state::observed ||
        report->section_index != 2u || report->program_index != 1u || !report->frame ||
        report->frame->fdes.size() != 5u || report->mappings.size() != 5u ||
        report->frame->section_file_offset != 480u)
    {
        return 2;
    }
    const auto& rows = report->mappings;
    if (rows[0].section_scope != s::ee_text_hint || rows[0].file_offset != 400u ||
        rows[0].section_index != 3u || rows[0].program_index != 0u ||
        rows[1].section_scope != s::vu_text_hint || rows[1].file_offset != 416u ||
        rows[2].section_scope != s::multiple_overlaps || rows[2].section_index ||
        rows[3].section_scope != s::other_executable_section ||
        rows[4].mapping_error != analysis::e_mapping_error::not_executable ||
        rows[4].section_scope != s::no_overlap || rows[4].file_offset)
    {
        return 3;
    }
    auto altered = fixture();
    put(altered, 36u, 0x20924000u);
    if (!rejected(altered, e::frame_parse))
    {
        return 18;
    }
    altered[496u] = 3u; // Explicit four-byte encoding, independent of native pointer width.
    {
        const auto parsed = elf::c_file::open(altered);
        const auto value = elf::observe_linked_eh_frame(*parsed);
        if (!value || value->profile.profile != elf::e_r5900_profile::eabi64_executable)
        {
            return 4;
        }
    }
    altered = fixture();
    put(altered, 36u, 0x20924000u);
    // Extend the existing string table with an explicit compiler marker.
    constexpr char marker[] = ".gcc_compiled_long32";
    for (std::size_t i = 0u; i < sizeof(marker); ++i)
    {
        altered[680u + i] = static_cast<std::uint8_t>(marker[i]);
    }
    put(altered, section_offset(1u) + 20u, 40u + static_cast<std::uint32_t>(sizeof(marker)));
    put(altered, section_offset(5u), 40u);
    {
        const auto parsed = elf::c_file::open(altered);
        if (!parsed || !elf::observe_linked_eh_frame(*parsed))
        {
            return 19;
        }
    }
    altered[698u] = '6';
    altered[699u] = '4';
    if (!rejected(altered, e::frame_parse))
    {
        return 20;
    }
    altered = fixture();
    put(altered, section_offset(2u), 0u);
    {
        const auto parsed = elf::c_file::open(altered);
        const auto value = elf::observe_linked_eh_frame(*parsed);
        if (!value || value->state != elf::e_linked_eh_frame_state::missing_section || value->frame)
        {
            return 5;
        }
    }
    altered = fixture();
    put(altered, 50u, 0u, 2u);
    {
        const auto parsed = elf::c_file::open(altered);
        const auto value = elf::observe_linked_eh_frame(*parsed);
        if (!value || value->state != elf::e_linked_eh_frame_state::unavailable_names)
        {
            return 6;
        }
    }
    altered = fixture();
    put(altered, section_offset(5u), 1u);
    if (!rejected(altered, e::duplicate_section))
    {
        return 7;
    }
    altered = fixture();
    put(altered, section_offset(2u) + 8u, 0x802u);
    if (!rejected(altered, e::invalid_section))
    {
        return 8;
    }
    altered = fixture();
    put(altered, section_offset(2u) + 16u, 484u);
    if (!rejected(altered, e::offset_mismatch))
    {
        return 9;
    }
    altered = fixture();
    segment(altered, 2u, 0x200cu, 0u, 0u, 4u, 4u);
    if (!rejected(altered, e::section_mapping))
    {
        return 10;
    }
    altered = fixture();
    put(altered, section_offset(5u) + 4u, elf::sht_rel);
    put(altered, section_offset(5u) + 28u, 2u);
    if (!rejected(altered, e::targeted_relocation))
    {
        return 11;
    }
    altered = fixture();
    altered[488u] = 2u;
    if (!rejected(altered, e::frame_parse))
    {
        return 12;
    }
    altered = fixture();
    put(altered, 36u, 0x20920000u);
    if (!rejected(altered, e::unsupported_profile))
    {
        return 13;
    }
    altered = fixture();
    segment(altered, 2u, 0x1004u, 0u, 0u, 4u, 4u);
    {
        const auto parsed = elf::c_file::open(altered);
        const auto value = elf::observe_linked_eh_frame(*parsed);
        if (!value || value->mappings[0].mapping_error != analysis::e_mapping_error::ambiguous ||
            value->mappings[0].section_scope != s::unverified_section ||
            value->frame->fdes.size() != 5u)
        {
            return 14;
        }
    }
    elf::s_linked_eh_frame_limits limits{};
    limits.work = report->work_consumed - 1u;
    const auto work = elf::observe_linked_eh_frame(*file, limits);
    if (work || work.error().code != e::work_limit)
    {
        return 15;
    }
    limits.work = report->work_consumed;
    if (!elf::observe_linked_eh_frame(*file, limits))
    {
        return 16;
    }
    limits.name_work = 0u;
    const auto names = elf::observe_linked_eh_frame(*file, limits);
    if (names || names.error().code != e::section_name || !names.error().name_error)
    {
        return 17;
    }
    return 0;
}
