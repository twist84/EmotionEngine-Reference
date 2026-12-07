#include <ee_reference/elf.hpp>
#include <ee_reference/mips_relocations.hpp>
#include <ee_reference/mips_gp_relocations.hpp>
#include <ee_reference/mips_field_relocations.hpp>
#include <ee_reference/mips_got_relocations.hpp>

#include <array>
#include <fstream>
#include <vector>

namespace elf = ee_reference::elf;
using t_bytes = std::vector<std::uint8_t>;

void put(t_bytes& bytes, std::size_t offset, std::uint32_t value, unsigned size = 4)
{
    for (unsigned i = 0; i < size; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

t_bytes header(std::uint16_t type = 2)
{
    t_bytes bytes(52);
    bytes[0] = 0x7f;
    bytes[1] = 'E'; bytes[2] = 'L'; bytes[3] = 'F';
    bytes[4] = 1; bytes[5] = 1; bytes[6] = 1;
    put(bytes, 16, type, 2);
    put(bytes, 18, 8, 2);
    put(bytes, 20, 1);
    put(bytes, 36, 0x00920000u);
    put(bytes, 40, 52, 2);
    return bytes;
}

t_bytes sections()
{
    auto bytes = header();
    bytes.resize(320);
    put(bytes, 32, 52);
    put(bytes, 46, 40, 2);
    put(bytes, 48, 5, 2);
    put(bytes, 50, 1, 2);
    // Section 1: string table, also used for symbol names.
    put(bytes, 92 + 4, 3);
    put(bytes, 92 + 16, 252);
    put(bytes, 92 + 20, 5);
    bytes[253] = 'f'; bytes[254] = 'o'; bytes[255] = 'o';
    // Section 2: symbol table, one symbol.
    put(bytes, 132 + 4, 2);
    put(bytes, 132 + 16, 260);
    put(bytes, 132 + 20, 16);
    put(bytes, 132 + 24, 1);
    put(bytes, 132 + 36, 16);
    put(bytes, 260, 1);
    put(bytes, 264, 0x1234);
    // Section 3: RELA, one signed addend.
    put(bytes, 172 + 4, 4);
    put(bytes, 172 + 16, 276);
    put(bytes, 172 + 20, 12);
    put(bytes, 172 + 24, 2);
    put(bytes, 172 + 28, 4);
    put(bytes, 172 + 36, 12);
    put(bytes, 276, 0x1000);
    put(bytes, 280, 250);
    put(bytes, 284, 0xfffffffeu);
    // Section 4: NOBITS, no file backing.
    put(bytes, 212 + 4, 8);
    put(bytes, 212 + 16, 0xfffffff0u);
    put(bytes, 212 + 20, 64);
    return bytes;
}

t_bytes irx_fixture(bool cyclic)
{
    auto bytes = header(0xff81);
    bytes.resize(248);
    // Three sections: null, executable text, and Sony REL entries.
    put(bytes, 32, 52);
    put(bytes, 46, 40, 2);
    put(bytes, 48, 3, 2);
    put(bytes, 92 + 4, 1);
    put(bytes, 92 + 8, 4);
    put(bytes, 92 + 12, 0x1000);
    put(bytes, 92 + 16, 172);
    put(bytes, 92 + 20, 60);
    put(bytes, 92 + 32, 4);
    put(bytes, 132 + 4, 9);
    put(bytes, 132 + 16, 232);
    put(bytes, 132 + 20, 16);
    put(bytes, 132 + 28, 1);
    put(bytes, 132 + 32, 4);
    put(bytes, 132 + 36, 8);
    // One import table, a two-link HI16 chain, and a REL pair.
    put(bytes, 172, 0x41e00000u);
    put(bytes, 180, 0x0102);
    bytes[184] = 's'; bytes[185] = 'y'; bytes[186] = 's';
    put(bytes, 192, 0x03e00008u);
    put(bytes, 196, 0x24000007u);
    put(bytes, 208, 0x3c010001u);
    put(bytes, 212, cyclic ? 0x3c02ffffu : 0x3c020000u);
    put(bytes, 232, 0x1024u);
    put(bytes, 236, 250);
    put(bytes, 240, 0xdeadbeefu);
    put(bytes, 244, 251);
    return bytes;
}

bool write_fixture(const char* path, const t_bytes& bytes)
{
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(output);
}

int main(int argc, char** argv)
{
    static_assert(elf::all_relocation_kinds().size() == 23);
    static_assert(elf::all_elf_values().size() == 13);
    static_assert(elf::all_elf_layouts().size() == 8);
    static_assert(elf::find_elf_value("sh_type", 0x7ffff420u)->name == "dvp_overlay_table");
    static_assert(elf::find_elf_value("p_type", 0x7ffff420u) == nullptr);
    static_assert(elf::find_elf_value("e_flags", 0x00920001u)->meaning == "R5900");
    static_assert(elf::find_elf_layout("eemod")->fixed_size == 42);
    static_assert(elf::elf_fields(*elf::find_elf_layout("elf32_ehdr")).size() == 14);
    static_assert(elf::find_relocation_kind(250)->name == "R_MIPSSCE_MHI16");
    static_assert(!elf::find_relocation_kind(251)->pinned_irx_loader_supported);
    auto bytes = header();
    auto file = elf::c_file::open(bytes);
    if (!file || !file->header().r5900_flag() || file->section(0) || file->program(0))
    {
        return 1;
    }
    for (std::size_t size = 0; size < 52; ++size)
    {
        if (elf::c_file::open(std::span<const std::uint8_t>(bytes).first(size)))
        {
            return 2;
        }
    }
    bytes[5] = 2;
    if (elf::c_file::open(bytes))
    {
        return 3;
    }
    bytes = header();
    put(bytes, 28, 0xfffffffcu);
    put(bytes, 42, 32, 2);
    put(bytes, 44, 2, 2);
    if (elf::c_file::open(bytes))
    {
        return 4;
    }
    bytes = sections();
    file = elf::c_file::open(bytes);
    if (!file || file->section_bytes(4) || file->symbol_count(2) != std::size_t{1})
    {
        return 5;
    }
    const auto symbol = file->symbol(2, 0);
    const auto relocation = file->relocation(3, 0);
    if (!symbol || symbol->name != "foo" || symbol->value != 0x1234u ||
        !relocation || relocation->explicit_addend != -2LL ||
        relocation->domain != elf::e_relocation_domain::ordinary_elf)
    {
        return 6;
    }
    bytes = sections();
    put(bytes, 16, 0xff91, 2);
    put(bytes, 172 + 24, 0);
    put(bytes, 280, 0xabcdefFAu);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 7;
    }
    const auto sony = file->relocation(3, 0);
    if (!sony || sony->symbol_field != 0xabcdefu || sony->type != 250u ||
        sony->domain != elf::e_relocation_domain::sony_module ||
        file->header().kind() != elf::e_file_kind::erx_v2)
    {
        return 8;
    }
    bytes = sections();
    put(bytes, 132 + 36, 0);
    file = elf::c_file::open(bytes);
    if (!file || file->symbol_count(2))
    {
        return 9;
    }
    bytes = sections();
    put(bytes, 260, 5);
    file = elf::c_file::open(bytes);
    if (!file || file->symbol(2, 0))
    {
        return 10;
    }
    t_bytes module(46);
    put(module, 8, 0x12345678);
    put(module, 24, 0x2000);
    put(module, 40, 0x102, 2);
    module[42] = 'E'; module[43] = 'E';
    const auto ee = elf::parse_module(module, true);
    if (!ee || ee->name != "EE" || ee->gp_value != 0x12345678u || ee->erx_lib_addr != 0x2000u)
    {
        return 11;
    }
    module[44] = 'x'; module[45] = 'x';
    if (elf::parse_module(module, true))
    {
        return 12;
    }
    const std::array<std::uint8_t, 24> reginfo{};
    if (!elf::parse_reginfo(reginfo) || elf::parse_reginfo(std::span(reginfo).first(23)))
    {
        return 13;
    }
    // Program table and PT_LOAD bounds/alignment.
    bytes = header();
    bytes.resize(100);
    put(bytes, 28, 52);
    put(bytes, 42, 32, 2);
    put(bytes, 44, 1, 2);
    put(bytes, 52, 1);
    put(bytes, 56, 84);
    put(bytes, 60, 0x1004);
    put(bytes, 68, 16);
    put(bytes, 72, 32);
    put(bytes, 80, 16);
    if (!elf::c_file::open(bytes))
    {
        return 14;
    }
    put(bytes, 72, 15);
    if (elf::c_file::open(bytes))
    {
        return 15;
    }
    bytes = sections();
    bytes[256] = 'x';
    if (elf::c_file::open(bytes))
    {
        return 16;
    }
    // Empty linked symbol/string tables are meaningful zero-count
    // observations, not an excuse to skip malformed table validation.
    for (const auto type : {elf::sht_symtab, elf::sht_dynsym})
    {
        bytes = sections();
        put(bytes, 50, 0, 2); // no section-name table
        put(bytes, 92 + 20, 0);
        put(bytes, 132 + 4, type);
        put(bytes, 132 + 20, 0);
        file = elf::c_file::open(bytes);
        if (!file || file->symbol_count(2) != std::size_t{0} ||
            file->symbol(2, 0) || file->relocation(3, 0))
        {
            return 19;
        }
        const auto empty = bytes;
        put(bytes, 132 + 20, 16); // nonempty symbols cannot name an empty table
        file = elf::c_file::open(bytes);
        if (!file || file->symbol_count(2))
        {
            return 20;
        }
        bytes = empty;
        put(bytes, 132 + 24, 4); // NOBITS is not a string table
        file = elf::c_file::open(bytes);
        if (!file || file->symbol_count(2))
        {
            return 21;
        }
        bytes = empty;
        put(bytes, 132 + 24, 5); // out-of-range link
        file = elf::c_file::open(bytes);
        if (!file || file->symbol_count(2))
        {
            return 22;
        }
        bytes = empty;
        put(bytes, 132 + 36, 0); // still require a valid stride
        file = elf::c_file::open(bytes);
        if (!file || file->symbol_count(2))
        {
            return 23;
        }
        bytes = empty;
        put(bytes, 92 + 20, 5);
        bytes[256] = 'x'; // nonempty malformed linked strings
        file = elf::c_file::open(bytes);
        if (!file || file->symbol_count(2))
        {
            return 24;
        }
        bytes = empty;
        put(bytes, 92 + 16, 321); // even zero-sized ranges must fit
        if (elf::c_file::open(bytes))
        {
            return 25;
        }
        bytes = empty;
        put(bytes, 50, 1, 2); // do not relax section-name validation
        if (elf::c_file::open(bytes))
        {
            return 26;
        }
    }
    {
        // All low halves and representative carry/wrap cases. Rebuild the
        // relocated address by sign-extending the projected low field.
        for (const auto high : {0u, 1u, 0x7fffu, 0x8000u, 0xffffu})
        {
            for (std::uint32_t low = 0; low < 65536u; ++low)
            {
                for (const auto symbol_term : {0u, 1u, 0x7fffu, 0x8000u, 0xffffffffu})
                {
                    const auto projection = elf::project_mips_halves(0x3c080000u | high,
                        0x25080000u | low, symbol_term);
                    const auto signed_low = static_cast<std::int64_t>(low) -
                        (low >= 32768u ? 65536 : 0);
                    const auto expected = static_cast<std::uint32_t>(
                        static_cast<std::int64_t>(high) * 65536 + signed_low + symbol_term);
                    const auto relocated_low = projection.lo_word & 0xffffu;
                    const auto reconstructed = static_cast<std::uint32_t>(
                        static_cast<std::int64_t>(projection.hi_word & 0xffffu) * 65536 +
                        relocated_low - (relocated_low >= 32768u ? 65536 : 0));
                    if (projection.value != expected || reconstructed != expected ||
                        (projection.hi_word & 0xffff0000u) != 0x3c080000u ||
                        (projection.lo_word & 0xffff0000u) != 0x25080000u)
                    {
                        return 27;
                    }
                }
            }
        }
        auto half_image = sections();
        half_image.resize(384);
        put(half_image, 16, 1, 2);
        put(half_image, 172 + 4, 9); put(half_image, 172 + 16, 320);
        put(half_image, 172 + 20, 40); put(half_image, 172 + 36, 8);
        put(half_image, 212 + 4, 1); put(half_image, 212 + 16, 288);
        put(half_image, 212 + 20, 20);
        put(half_image, 288, 0x3c080001u); put(half_image, 292, 0x2508ffffu);
        put(half_image, 296, 0x25088000u); put(half_image, 300, 0x3c090002u);
        put(half_image, 320, 0); put(half_image, 324, 5);
        put(half_image, 328, 4); put(half_image, 332, 6);
        put(half_image, 336, 8); put(half_image, 340, 6);
        put(half_image, 344, 12); put(half_image, 348, 5);
        put(half_image, 352, 21); put(half_image, 356, 6);
        const auto half_file = elf::c_file::open(half_image);
        const auto half_report = half_file ? elf::observe_mips_halves(*half_file) :
            std::expected<elf::s_mips_half_report, elf::e_half_error>{std::unexpected(elf::e_half_error::malformed)};
        using association = elf::e_half_association;
        if (!half_report || half_report->pairs != 1u || half_report->records.size() != 5u ||
            half_report->records[0].ahl != 0xffffu || half_report->records[1].ahl != 0xffffu ||
            half_report->records[0].partner_index != 1u || half_report->records[1].partner_index != 0u ||
            half_report->records[2].association != association::orphan_lo ||
            half_report->records[3].association != association::unmatched_hi ||
            half_report->records[4].association != association::invalid_site ||
            half_report->records[4].word || elf::observe_mips_halves(*half_file, 4u))
        {
            return 28;
        }
        // Repeated high run with differing high fields and an orphan low.
        put(half_image, 288, 0x3c080001u); put(half_image, 292, 0x3c090002u);
        put(half_image, 296, 0x2508ffffu); put(half_image, 300, 0x25088000u);
        put(half_image, 332, 5); put(half_image, 348, 6);
        const auto repeated_file = elf::c_file::open(half_image);
        const auto repeated = elf::observe_extended_mips_halves(*repeated_file);
        using extended_status = elf::e_extended_half_status;
        if (!repeated || repeated->repeated_runs != 1u || repeated->repeated_highs != 2u ||
            repeated->strict.pairs != 1u || repeated->extended[0].ahl != 0xffffu ||
            repeated->extended[1].ahl != 0x1ffffu || repeated->extended[2].ahl ||
            repeated->extended[2].high_indices != std::vector<std::size_t>{0u, 1u} ||
            repeated->extended[3].status != extended_status::orphan_ambiguous_high ||
            repeated->extended[3].ahl || repeated->extended[3].signed_low != -32768)
        {
            return 30;
        }
        put(half_image, 292, 0x3c090001u);
        const auto equal_file = elf::c_file::open(half_image);
        const auto equal_highs = elf::observe_extended_mips_halves(*equal_file);
        if (!equal_highs || equal_highs->extended[3].status != extended_status::orphan_prior_high ||
            equal_highs->extended[3].ahl != 0x8000u)
        {
            return 31;
        }
        put(half_image, 328, 0u);
        const auto duplicate_file = elf::c_file::open(half_image);
        const auto duplicate_highs = elf::observe_extended_mips_halves(*duplicate_file);
        if (!duplicate_highs || duplicate_highs->rejected_runs != 1u ||
            duplicate_highs->extended[0].status != extended_status::rejected_high_run)
        {
            return 32;
        }
        put(half_image, 328, 4u); put(half_image, 324, 6u);
        const auto initial_file = elf::c_file::open(half_image);
        const auto initial = elf::observe_extended_mips_halves(*initial_file);
        if (!initial || initial->extended[0].status != extended_status::orphan_initial_low ||
            initial->extended[0].ahl != 1u)
        {
            return 33;
        }
        for (std::uint32_t low = 0; low < 65536u; ++low)
        {
            const auto word = 0x25080000u | low;
            if (elf::project_mips_low(word, 0x12348001u) !=
                elf::project_mips_halves(0x3c08ffffu, word, 0x12348001u).lo_word)
            {
                return 34;
            }
        }
        put(half_image, 332, 0x106);
        const auto bad_half_file = elf::c_file::open(half_image);
        if (!bad_half_file || elf::observe_mips_halves(*bad_half_file))
        {
            return 29;
        }
    }
    {
        using model = elf::e_gprel16_model;
        for (std::uint32_t low = 0; low < 65536u; ++low)
        {
            const auto word = 0x27880000u | low;
            for (const auto gp : {0u, 0x8000u, 0x12345678u, 0xffffffffu})
            {
                const auto a = static_cast<std::int64_t>(low) - (low >= 32768u ? 65536 : 0);
                for (const auto kind : {model::local_section, model::external_subtract_gp, model::external_printed_abi})
                {
                    const auto expected = static_cast<std::uint32_t>(a + 0x12340000LL +
                        (kind == model::local_section ? 0x5678LL : 0LL) +
                        (kind == model::external_printed_abi ? static_cast<std::int64_t>(gp) : -static_cast<std::int64_t>(gp)));
                    const auto got = elf::project_mips_gprel16(word, 0x12340000u, gp, 0x5678u, kind);
                    const auto signed_value = static_cast<std::int64_t>(expected) -
                        (expected >= 0x80000000u ? 0x100000000LL : 0LL);
                    if (got.value != expected || got.word != (0x27880000u | (expected & 0xffffu)) ||
                        got.fits_signed16 != (signed_value >= -32768 && signed_value <= 32767))
                    {
                        return 35;
                    }
                }
                const auto disp = elf::project_mips_gp_disp(0x3c1c0001u, word, 0x1000u, 0x1004u, gp);
                const auto expected = static_cast<std::uint32_t>(65536LL + a + gp - 0x1000LL);
                if (!disp || disp->value != expected ||
                    elf::compose_mips_ahl(disp->hi_word, disp->lo_word) != expected)
                {
                    return 36;
                }
            }
        }
        if (elf::project_mips_gp_disp(0, 0, 0x1000u, 0x1008u, 0) ||
            elf::project_mips_gp_disp(0, 0, 0xfffffffcu, 0, 0) ||
            elf::project_mips_gp_disp(0, 0, 1, 5, 0) ||
            elf::project_mips_gprel32(0xffffffffu, 1u, 0x1000u, 0x2000u) != 0x1000u)
        {
            return 37;
        }
        auto gp_image = sections();
        gp_image.resize(384);
        put(gp_image, 16, 1, 2);
        put(gp_image, 92 + 20, 10);
        const std::string_view name = "_gp_disp";
        for (std::size_t i = 0; i < name.size(); ++i)
        {
            gp_image[253 + i] = static_cast<std::uint8_t>(name[i]);
        }
        gp_image[261] = 0;
        put(gp_image, 132 + 16, 272);
        put(gp_image, 272, 1);
        put(gp_image, 276, 0);
        put(gp_image, 280, 0);
        put(gp_image, 284, 0);
        put(gp_image, 172 + 4, 9); put(gp_image, 172 + 16, 320);
        put(gp_image, 172 + 20, 16); put(gp_image, 172 + 36, 8);
        put(gp_image, 212 + 4, 1); put(gp_image, 212 + 16, 288);
        put(gp_image, 212 + 20, 16);
        put(gp_image, 288, 0x3c1c0000u); put(gp_image, 292, 0x279cffffu);
        put(gp_image, 320, 0); put(gp_image, 324, 5);
        put(gp_image, 328, 4); put(gp_image, 332, 6);
        const auto gp_file = elf::c_file::open(gp_image);
        if (!gp_file)
        {
            return 38;
        }
        const auto gp_report = elf::observe_gp_disp(*gp_file, 4, 0x1000, 0x9001);
        if (!gp_report || gp_report->pairs.size() != 1u || !gp_report->unresolved.empty() ||
            gp_report->pairs[0].projection.value != 0x8000u ||
            gp_report->pairs[0].projection.hi_word != 0x3c1c0001u ||
            gp_report->pairs[0].projection.lo_word != 0x279c8000u ||
            elf::observe_gp_disp(*gp_file, 4, 0xfffffffcu, 0) ||
            elf::observe_gp_disp(*gp_file, 4, 0x1000, 0x9001, 1))
        {
            return 39;
        }
        put(gp_image, 328, 8);
        const auto separated_file = elf::c_file::open(gp_image);
        const auto separated = elf::observe_gp_disp(*separated_file, 4, 0x1000, 0x9001);
        if (!separated || !separated->pairs.empty() || separated->unresolved.size() != 2u)
        {
            return 40;
        }
    }
    {
        using field_model = elf::e_field_model;
        for (std::uint32_t low = 0; low < 65536u; ++low)
        {
            const auto a = static_cast<std::int64_t>(low) - (low >= 32768u ? 65536 : 0);
            for (const auto delta : {0u, 4u, 0x7ffcu, 0xfffffffcu})
            {
                const elf::s_field_terms terms{delta, 0, 0, delta, delta, field_model::external};
                const auto half = elf::project_mips_field(1, low, terms);
                const auto expected = static_cast<std::uint32_t>(a + delta);
                if (!half || half->projected != (expected & 0xffffu) || half->value != expected)
                {
                    return 41;
                }
                auto scaled_terms = terms;
                scaled_terms.model = field_model::pc16_scaled;
                const auto scaled = elf::project_mips_field(10, 0x10000000u | low, scaled_terms);
                const auto branch_bytes = static_cast<std::uint32_t>(a * 4 + delta);
                const auto signed_bytes = static_cast<std::int64_t>(branch_bytes) -
                    (branch_bytes >= 0x80000000u ? 0x100000000LL : 0LL);
                if (!scaled || scaled->value != branch_bytes ||
                    scaled->projected != (0x10000000u | ((branch_bytes >> 2u) & 0xffffu)) ||
                    scaled->fits_signed16 != (signed_bytes >= -131072 && signed_bytes <= 131068))
                {
                    return 42;
                }
                auto unscaled_terms = terms;
                unscaled_terms.model = field_model::pc16_unscaled;
                const auto unscaled = elf::project_mips_field(10, 0x10000000u | low, unscaled_terms);
                if (!unscaled || unscaled->value != expected ||
                    unscaled->projected != (0x10000000u | (expected & 0xffffu)))
                {
                    return 43;
                }
            }
        }
        constexpr elf::s_field_terms external{4, 0x0ffffffcu, 8, 0xffff8000u, 4, field_model::external};
        constexpr auto jump = elf::project_mips_field(4, 0x0bffffffu, external);
        static_assert(jump && jump->value == 0 && jump->projected == 0x08000000u &&
            jump->jump_region_matches == false && jump->decoded_jump_target == 0x10000000u);
        constexpr auto got_high = elf::project_mips_field(21, 0x3c080001u, external);
        static_assert(got_high && got_high->projected == 0x3c080001u);
        static_assert(elf::project_mips_field(3, 1, external)->value == 0xfffffffdu);
        static_assert(!elf::project_mips_field(1, 0x10000u, external));
        static_assert(!elf::project_mips_field(5, 0, external));
        static_assert(!elf::project_mips_field(9, 0,
            {0, 0, 0, 0, 0, field_model::local_section}));
    }
    {
        for (const auto high_page : {0u, 0x12340000u, 0xffff0000u})
        {
            for (std::uint32_t low = 0; low < 65536u; ++low)
            {
                const auto destination = high_page | low;
                const auto page = static_cast<std::uint32_t>(
                    (std::uint64_t{destination} + 32768u) & 0xffff0000ULL);
                const auto got_projection = elf::project_mips_local_got(
                    0x8f880001u, 0x2508ffffu, destination, 0x10000u, 0x8000u, page);
                if (got_projection.ahl != 0xffffu || got_projection.required_page != page ||
                    got_projection.got_word != 0x8f888000u ||
                    got_projection.lo_word != (0x25080000u | low) ||
                    page + elf::mips_signed_low(got_projection.lo_word) != destination ||
                    !got_projection.page_matches || !got_projection.slot_aligned ||
                    !got_projection.delta_fits_signed16)
                {
                    return 44;
                }
            }
        }
        constexpr auto invalid_got = elf::project_mips_local_got(0, 0, 0x8000u, 0, 0x8001u, 0);
        static_assert(!invalid_got.page_matches && !invalid_got.slot_aligned &&
            !invalid_got.delta_fits_signed16);
    }
    if (argc == 4)
    {
        if (!write_fixture(argv[1], sections()) ||
            !write_fixture(argv[2], irx_fixture(false)) ||
            !write_fixture(argv[3], irx_fixture(true)))
        {
            return 17;
        }
    }
    else if (argc != 1)
    {
        return 18;
    }
    return 0;
}
