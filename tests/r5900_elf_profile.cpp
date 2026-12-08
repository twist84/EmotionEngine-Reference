#include <ee_reference/r5900_elf_profile.hpp>

#include <array>

namespace elf = ee_reference::elf;
namespace analysis = ee_reference::analysis;

namespace
{
using t_image = std::array<std::uint8_t, 512>;

void put(t_image& image, std::size_t offset, std::uint32_t value, unsigned count = 4u)
{
    for (unsigned i = 0u; i < count; ++i)
    {
        image[offset + i] = static_cast<std::uint8_t>(value >> (i * 8u));
    }
}

void section(t_image& image, std::size_t index, std::uint32_t name,
    std::uint32_t type, std::uint32_t flags, std::uint32_t addr,
    std::uint32_t offset, std::uint32_t size)
{
    const auto start = 116u + 40u * index;
    put(image, start, name);
    put(image, start + 4u, type);
    put(image, start + 8u, flags);
    put(image, start + 12u, addr);
    put(image, start + 16u, offset);
    put(image, start + 20u, size);
    put(image, start + 32u, 4u);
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
    put(image, 32u, 116u);
    put(image, 36u, 0x20920021u);
    put(image, 40u, 52u, 2u);
    put(image, 42u, 32u, 2u);
    put(image, 44u, 2u, 2u);
    put(image, 46u, 40u, 2u);
    put(image, 48u, 5u, 2u);
    put(image, 50u, 1u, 2u);
    put(image, 52u, 1u);
    put(image, 56u, 320u);
    put(image, 60u, 0x1000u);
    put(image, 68u, 48u);
    put(image, 72u, 48u);
    put(image, 76u, 5u);
    put(image, 80u, 4u);
    constexpr char names[] = "\0.text\0.vutext\0mixed\0";
    for (std::size_t i = 0u; i < sizeof(names); ++i)
    {
        image[400u + i] = static_cast<std::uint8_t>(names[i]);
    }
    section(image, 1u, 0u, 3u, 0u, 0u, 400u, static_cast<std::uint32_t>(sizeof(names)));
    section(image, 2u, 1u, 1u, 6u, 0x1000u, 320u, 16u);
    section(image, 3u, 7u, 1u, 6u, 0x1010u, 336u, 16u);
    section(image, 4u, 15u, 1u, 7u, 0x1020u, 352u, 16u);
    return image;
}
}

int main()
{
    using p = elf::e_r5900_profile;
    using h = elf::e_r5900_section_hint;
    using m = elf::e_r5900_section_mapping;
    auto image = fixture();
    auto file = elf::c_file::open(image);
    if (!file)
    {
        return 1;
    }
    auto header = file->header();
    for (std::uint32_t link = 0u; link < 8u; ++link)
    {
        header.flags = 0x20924000u | link;
        const auto eabi = elf::observe_r5900_header(header);
        if (eabi.profile != p::eabi64_executable || eabi.abi2 ||
            eabi.abi_field != 0x4000u || eabi.link_flags != link || !eabi.r5900_machine)
        {
            return 2;
        }
        header.flags = 0x20920020u | link;
        const auto abi2 = elf::observe_r5900_header(header);
        if (abi2.profile != p::abi2_executable || !abi2.abi2 ||
            abi2.abi_field != 0u || abi2.raw_flags != header.flags ||
            abi2.remaining_flags != 0u)
        {
            return 3;
        }
    }
    for (const auto flags : {0x20924020u, 0x20920000u, 0x20921020u,
        0x20000020u, 0x30920020u, 0x22920020u, 0x20920120u})
    {
        header.flags = flags;
        if (elf::observe_r5900_header(header).profile != p::other)
        {
            return 4;
        }
    }
    header.flags = 0x20920020u;
    header.type = 1u;
    if (elf::observe_r5900_header(header).profile != p::other)
    {
        return 5;
    }
    header.type = 2u;
    header.machine = 3u;
    if (elf::observe_r5900_header(header).r5900_machine)
    {
        return 6;
    }

    {
        elf::c_name_lookup names;
        const auto ee = elf::observe_r5900_section(*file, 2u, names);
        const auto vu = elf::observe_r5900_section(*file, 3u, names);
        const auto mixed = elf::observe_r5900_section(*file, 4u, names);
        if (!ee || !vu || !mixed || ee->hint != h::ee_text_name ||
            vu->hint != h::vu_text_name || mixed->hint != h::unspecified ||
            ee->mapping != m::mapped || vu->mapping != m::mapped ||
            mixed->mapping != m::mapped || !mixed->writable ||
            ee->mapped_offset != 320u || vu->mapped_offset != 336u ||
            ee->program_index != 0u || ee->mapping_error)
        {
            return 7;
        }
        if (elf::observe_r5900_section(*file, 5u, names))
        {
            return 8;
        }
        elf::c_name_lookup no_names(0u);
        const auto denied = elf::observe_r5900_section(*file, 2u, no_names);
        if (denied || denied.error().code != elf::e_error::name_work_limit)
        {
            return 9;
        }
    }
    // Fresh immutable backing for each subsequent observation.
    const auto check = [](const t_image& input, m expected, h hint,
        std::optional<analysis::e_mapping_error> error = {})
    {
        const auto parsed = elf::c_file::open(input);
        if (!parsed)
        {
            return false;
        }
        elf::c_name_lookup names;
        const auto row = elf::observe_r5900_section(*parsed, 2u, names);
        return row && row->mapping == expected && row->hint == hint && row->mapping_error == error;
    };
    auto altered = fixture();
    put(altered, 116u + 80u + 16u, 324u);
    if (!check(altered, m::offset_mismatch, h::ee_text_name))
    {
        return 10;
    }
    altered = fixture();
    put(altered, 84u, 1u);
    put(altered, 92u, 0x100cu);
    put(altered, 104u, 4u);
    if (!check(altered, m::mapping_rejected, h::ee_text_name, analysis::e_mapping_error::ambiguous))
    {
        return 11;
    }
    altered = fixture();
    put(altered, 116u + 80u + 4u, elf::sht_dvp_overlay);
    if (!check(altered, m::not_examined, h::dvp_overlay))
    {
        return 12;
    }
    altered = fixture();
    put(altered, 116u + 80u + 8u, 0x806u);
    if (!check(altered, m::not_examined, h::ee_text_name))
    {
        return 13;
    }
    altered = fixture();
    put(altered, 116u + 80u + 12u, 0x1001u);
    if (!check(altered, m::mapping_rejected, h::ee_text_name, analysis::e_mapping_error::invalid_range))
    {
        return 14;
    }
    altered = fixture();
    put(altered, 116u + 80u + 4u, elf::sht_nobits);
    if (!check(altered, m::not_examined, h::ee_text_name))
    {
        return 15;
    }
    return 0;
}
