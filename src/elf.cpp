#include "cli_output.hpp"

#include <ee_reference/sony_json.hpp>
#include <ee_reference/debug_json.hpp>
#include <ee_reference/jump_table_json.hpp>
#include <ee_reference/irx.hpp>
#include <ee_reference/discovery.hpp>
#include <ee_reference/ee_flow.hpp>
#include <ee_reference/entry_patterns.hpp>
#include <ee_reference/pointer_entries.hpp>
#include <ee_reference/entry_audit.hpp>
#include <ee_reference/entry_relationships.hpp>
#include <ee_reference/loaded_transfers.hpp>
#include <ee_reference/object_dispatch.hpp>
#include <ee_reference/vtable_candidates.hpp>
#include <ee_reference/vtable_families.hpp>
#include <ee_reference/pointer_assignments.hpp>
#include <ee_reference/indirect_target_audit.hpp>
#include <ee_reference/gp.hpp>
#include <ee_reference/disassembly.hpp>
#include <ee_reference/vu_flow_json.hpp>
#include <ee_reference/version.hpp>
#include <ee_reference/dvp.hpp>
#include <ee_reference/mdebug.hpp>
#include <ee_reference/sony_relocations.hpp>
#include <ee_reference/mips_relocations.hpp>
#include <ee_reference/mips_gp_relocations.hpp>
#include <ee_reference/mips_field_relocations.hpp>
#include <ee_reference/mips_got_relocations.hpp>
#include <ee_reference/erx_provider_policy.hpp>
#include <ee_reference/elf_json.hpp>
#include <ee_reference/linked_eh_frame_json.hpp>

#include <charconv>
#include <fstream>
#include <system_error>
#include <iostream>
#include <limits>
#include <string>
#include <sstream>
#include <locale>
#include <vector>

namespace elf = ee_reference::elf;

namespace
{
constexpr std::uint64_t max_file_bytes = 256ULL * 1024ULL * 1024ULL;
constexpr std::size_t max_entries = elf::detail::inspection_max_entries;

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

bool consume_inspection_name(std::size_t& remaining, std::string_view name)
{
    if (!elf::detail::consume_inspection_budget(remaining, name.size()))
    {
        std::cerr << "error: inspection name budget exceeded\n";
        return false;
    }
    return true;
}

bool metadata(std::uint32_t type, bool program, std::span<const std::uint8_t> bytes,
    std::size_t& remaining_names)
{
    if (type == elf::sony_iop_module || type == elf::sony_ee_module)
    {
        const auto module = elf::parse_module(bytes, type == elf::sony_ee_module);
        if (!module)
        {
            return report_error(module.error());
        }
        if (!consume_inspection_name(remaining_names, module->name))
        {
            return false;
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

// Scan only explicitly selected executable ranges. Successful matches are
// candidates, not proof that the runtime accepts or resolves their entries.
bool scan_irx_range(std::span<const std::uint8_t> bytes, std::uint32_t file_offset,
                    std::size_t& candidates, std::uint64_t& scan_budget,
                    bool json, bool program, unsigned range_index,
                    std::size_t& accepted, std::size_t& remaining_entries)
{
    if (bytes.size() > scan_budget)
    {
        std::cerr << "error: IRX scan range budget exceeded\n";
        return false;
    }
    scan_budget -= bytes.size();
    for (std::size_t offset = (4u - file_offset % 4u) % 4u;
         offset <= bytes.size() && bytes.size() - offset >= 4;)
    {
        const auto magic = elf::detail::u32(bytes, offset);
        if (magic != elf::irx_import_magic && magic != elf::irx_export_magic)
        {
            offset += 4;
            continue;
        }
        if (candidates == 4096)
        {
            std::cerr << "error: IRX candidate limit exceeded\n";
            return false;
        }
        ++candidates;
        const auto library = elf::parse_irx_library(bytes.subspan(offset));
        if (!library)
        {
            if (json)
            {
                elf::write_irx_rejected_json(std::cout, library.error(), program, range_index,
                    file_offset + static_cast<std::uint32_t>(offset), magic);
                if (!std::cout)
                {
                    return false;
                }
            }
            offset += 4;
            continue;
        }
        if (!elf::detail::consume_inspection_budget(remaining_entries, library->entry_count))
        {
            std::cerr << "error: IRX aggregate entry limit exceeded\n";
            return false;
        }
        ++accepted;
        if (json)
        {
            elf::write_irx_candidate_json(std::cout, *library, program, range_index,
                file_offset + static_cast<std::uint32_t>(offset));
            if (!std::cout)
            {
                return false;
            }
            offset += library->byte_size;
            continue;
        }
        const bool import = library->kind == elf::e_irx_library_kind::import;
        std::cout << "IRX_" << (import ? "IMPORT" : "EXPORT") << "_CANDIDATE offset="
                  << hex32(file_offset + static_cast<std::uint32_t>(offset))
                  << " name=" << quoted(library->name)
                  << " version=" << hex32(library->version)
                  << " mode=" << hex32(library->mode)
                  << " next_raw=" << hex32(library->next_raw)
                  << " entries=" << library->entry_count << '\n';
        for (std::size_t i = 0; i < library->entry_count; ++i)
        {
            if (import)
            {
                const auto stub = *library->import_stub(i);
                std::cout << "  ordinal=" << stub.ordinal << " jump=" << hex32(stub.jump)
                          << " delay=" << hex32(stub.delay_word) << '\n';
            }
            else
            {
                std::cout << "  ordinal=" << i << " address_raw="
                          << hex32(*library->export_address(i)) << '\n';
            }
        }
        offset += library->byte_size;
    }
    return true;
}

bool scan_irx(const elf::c_file& file, bool json = false)
{
    const auto& header = file.header();
    if (header.kind() != elf::e_file_kind::irx && header.kind() != elf::e_file_kind::irx_v2)
    {
        std::cerr << "error: IRX library scan requires an IRX classification\n";
        return false;
    }
    std::size_t candidates = 0;
    std::size_t accepted = 0;
    std::size_t remaining_entries = max_entries;
    std::uint64_t scan_budget = max_file_bytes;
    bool used_sections = false;
    for (unsigned i = 0; i < header.shnum; ++i)
    {
        const auto section = *file.section(i);
        const auto bytes = file.section_bytes(i);
        if ((section.flags & 4u) != 0 && bytes && !bytes->empty())
        {
            used_sections = true;
            if (!scan_irx_range(*bytes, section.offset, candidates, scan_budget, json, false, i, accepted, remaining_entries))
            {
                return false;
            }
        }
    }
    if (!used_sections)
    {
        for (unsigned i = 0; i < header.phnum; ++i)
        {
            const auto program = *file.program(i);
            if (program.type == elf::pt_load && (program.flags & 1u) != 0 &&
                !scan_irx_range(*file.program_bytes(i), program.offset, candidates, scan_budget, json, true, i, accepted, remaining_entries))
            {
                return false;
            }
        }
    }
    if (json)
    {
        elf::write_irx_summary_json(std::cout, candidates, accepted, max_entries - remaining_entries);
        return static_cast<bool>(std::cout);
    }
    return true;
}

bool inspect_chain(const elf::c_file& file, const elf::s_section& section,
                   unsigned section_index, std::size_t index, const elf::s_relocation& relocation,
                   std::size_t& remaining, bool json = false)
{
    const auto second = file.relocation(section_index, index + 1);
    if (!second)
    {
        return report_error(second.error());
    }
    const auto pair = elf::mhi16_pair(relocation, *second);
    if (!pair)
    {
        std::cerr << "error: " << elf::chain_error_name(pair.error()) << '\n';
        return false;
    }
    const auto target = file.section(section.info);
    const auto bytes = file.section_bytes(section.info);
    if (section.info == 0 || !target || !bytes)
    {
        std::cerr << "error: MHI16 requires explicit file-backed sh_info target\n";
        return false;
    }
    const std::size_t cap = remaining < 4096 ? remaining : 4096;
    const auto chain = elf::inspect_mhi16_chain(*pair, target->addr, *bytes, cap);
    if (!chain)
    {
        std::cerr << "error: " << elf::chain_error_name(chain.error()) << '\n';
        return false;
    }
    remaining -= chain->links.size();
    if (json)
    {
        elf::write_mhi16_chain_json(std::cout, *chain, section_index, index, section.info, *target);
        return static_cast<bool>(std::cout);
    }
    std::cout << "  MHI16_CHAIN addend_raw=" << hex32(pair->addend_raw)
              << " links=" << chain->links.size() << '\n';
    for (const auto& link : chain->links)
    {
        std::cout << "    address=" << hex32(link.address) << " word=" << hex32(link.word)
                  << " step_words=" << link.step_words << '\n';
    }
    return true;
}

bool inspect_chains_json(const elf::c_file& file)
{
    std::size_t remaining = max_entries;
    std::size_t remaining_links = max_entries;
    std::size_t chains = 0;
    if (elf::sony_module(file.header().kind()))
    {
        for (unsigned i = 0; i < file.header().shnum; ++i)
        {
            const auto section = *file.section(i);
            if (section.type != elf::sht_rel && section.type != elf::sht_rela)
            {
                continue;
            }
            const auto count = file.relocation_count(i);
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
            for (std::size_t j = 0; j < *count; ++j)
            {
                const auto rel = file.relocation(i, j);
                if (!rel)
                {
                    return report_error(rel.error());
                }
                if (rel->type == elf::sony_mhi16)
                {
                    if (!inspect_chain(file, section, i, j, *rel, remaining_links, true))
                    {
                        return false;
                    }
                    ++chains;
                }
            }
        }
    }
    elf::write_chain_summary_json(std::cout, chains, max_entries - remaining_links);
    return static_cast<bool>(std::cout);
}

bool inspect_mdebug(const elf::c_file& file, std::span<const std::uint8_t> bytes, bool json = false)
{
    std::size_t remaining = max_entries;
    std::size_t sections = 0, procedures = 0, locals = 0, externals = 0;
    elf::c_name_lookup names;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto name = file.section_name_with_lookup(i, names);
        if (!name)
        {
            return report_error(name.error());
        }
        if (*name != ".mdebug")
        {
            continue;
        }
        const auto section = *file.section(i);
        if (!file.section_bytes(i))
        {
            return report_error({elf::e_error::bad_section, i});
        }
        const auto debug = elf::c_mdebug::open(bytes, section.offset, section.size);
        if (!debug)
        {
            return report_error(debug.error());
        }
        if (json)
        {
            const auto& tables = debug->header().tables;
            const auto p = tables[static_cast<unsigned>(elf::e_mdebug_table::procedures)].count;
            const auto l = tables[static_cast<unsigned>(elf::e_mdebug_table::locals)].count;
            const auto e = tables[static_cast<unsigned>(elf::e_mdebug_table::externals)].count;
            const auto work = std::uint64_t{p} + l + e;
            if (work > remaining)
            {
                std::cerr << "error: debug record limit exceeded\n";
                return false;
            }
            remaining -= static_cast<std::size_t>(work);
            ++sections;
            procedures += p;
            locals += l;
            externals += e;
            elf::write_mdebug_header_json(std::cout, debug->header(), i, section);
            for (unsigned j = 0; j < p && std::cout; ++j)
            {
                elf::write_mdebug_procedure_json(std::cout, *debug, i, j);
            }
            for (unsigned j = 0; j < l && std::cout; ++j)
            {
                elf::write_mdebug_symbol_json(std::cout, *debug, i, false, j);
            }
            for (unsigned j = 0; j < e && std::cout; ++j)
            {
                elf::write_mdebug_symbol_json(std::cout, *debug, i, true, j);
            }
            if (!std::cout)
            {
                return false;
            }
            continue;
        }
        std::cout << "MDEBUG section=" << i << " version_stamp="
                  << hex32(debug->header().version_stamp) << '\n';
        for (const auto& table : debug->header().tables)
        {
            std::cout << "  table=" << table.name << " count=" << table.count
                      << " file_offset=" << hex32(table.offset) << " bytes=" << table.bytes << '\n';
        }
        const auto count = debug->header().tables[static_cast<unsigned>(elf::e_mdebug_table::procedures)].count;
        if (count > remaining)
        {
            std::cerr << "error: debug procedure limit exceeded\n";
            return false;
        }
        remaining -= count;
        for (unsigned j = 0; j < count; ++j)
        {
            const auto p = *debug->procedure(j);
            std::cout << "  PDR[" << j << "] address_raw=" << hex32(p.address)
                      << " symbol_index_raw=" << p.symbol_index
                      << " frame_size_raw=" << hex32(p.frame_size_raw)
                      << " frame_register_raw=" << p.frame_register_raw
                      << " return_register_raw=" << p.return_register_raw << '\n';
        }
    }
    if (json)
    {
        elf::write_mdebug_summary_json(std::cout, sections, procedures, locals, externals);
        return static_cast<bool>(std::cout);
    }
    return true;
}

bool inspect_dvp(const elf::c_file& file, bool json = false)
{
    std::optional<std::size_t> strings_index;
    bool ambiguous_strings = false;
    elf::c_name_lookup names;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto name = file.section_name_with_lookup(i, names);
        if (!name)
        {
            return report_error(name.error());
        }
        if (*name == elf::dvp_overlay_strings_name)
        {
            if (strings_index)
            {
                if (!json)
                {
                    std::cerr << "error: ambiguous DVP string table\n";
                    return false;
                }
                ambiguous_strings = true;
            }
            else
            {
                strings_index = i;
            }
        }
    }
    if (ambiguous_strings)
    {
        strings_index.reset();
    }
    std::size_t remaining = max_entries;
    std::size_t tables = 0, mapped = 0;
    std::size_t name_budget = elf::detail::inspection_max_name_bytes;
    std::uint64_t mapping_budget = 1000000;
    for (unsigned i = 0; i < file.header().shnum; ++i)
    {
        const auto section = *file.section(i);
        if (section.type != elf::sht_dvp_overlay_table)
        {
            continue;
        }
        const auto bytes = file.section_bytes(i);
        if (!bytes)
        {
            std::cerr << "error: DVP table has no file bytes\n";
            return false;
        }
        const auto count = elf::dvp_overlay_count(*bytes);
        if (!count)
        {
            return report_error(count.error());
        }
        if (*count > remaining)
        {
            std::cerr << "error: DVP record limit exceeded\n";
            return false;
        }
        remaining -= *count;
        ++tables;
        if (json)
        {
            elf::write_dvp_table_json(std::cout, i, section, *count);
        }
        else
        {
            std::cout << "DVP_TABLE section=" << i << " records=" << *count << '\n';
        }
        for (std::size_t index = 0; index < *count; ++index)
        {
            const auto record = *elf::read_dvp_overlay(*bytes, index);
            std::optional<std::string_view> name;
            std::optional<elf::s_dvp_payload> payload;
            std::string_view status = "not_linked_executable";
            if (file.header().kind() == elf::e_file_kind::executable)
            {
                status = ambiguous_strings ? "ambiguous_strings" : "missing_strings";
                if (strings_index)
                {
                    status = "invalid_strings";
                    const auto strings = file.section_bytes(*strings_index);
                    if (!strings)
                    {
                        if (!json)
                        {
                            std::cerr << "error: DVP string table has no file bytes\n";
                            return false;
                        }
                    }
                    else
                    {
                        const auto resolved = elf::resolve_dvp_name_with_lookup(record,
                            file.section(*strings_index)->addr, *strings, names);
                        if (!resolved && resolved.error().code == elf::e_error::name_work_limit)
                        {
                            return report_error(resolved.error());
                        }
                        if (resolved)
                        {
                            name = *resolved;
                            if (!elf::detail::consume_inspection_budget(name_budget, name->size()))
                            {
                                std::cerr << "error: DVP name budget exceeded\n";
                                return false;
                            }
                            const auto work = std::uint64_t{file.header().shnum} + file.header().phnum;
                            if (work > mapping_budget)
                            {
                                std::cerr << "error: DVP mapping work limit exceeded\n";
                                return false;
                            }
                            mapping_budget -= work;
                            const auto result = elf::map_dvp_payload_with_lookup(file, record, *name, names);
                            if (!result && result.error() == elf::e_dvp_mapping_error::name_work_limit)
                            {
                                return report_error({elf::e_error::name_work_limit, index});
                            }
                            if (result)
                            {
                                payload = *result;
                                status = "mapped";
                                ++mapped;
                            }
                            else
                            {
                                status = elf::dvp_mapping_error_name(result.error());
                            }
                        }
                    }
                }
            }
            if (json)
            {
                elf::write_dvp_overlay_json(std::cout, record, i, index, section, strings_index,
                    name, status, payload);
                if (!std::cout)
                {
                    return false;
                }
                continue;
            }
            std::cout << "  DVP[" << index << "] name_reference=" << hex32(record.name_reference)
                      << " lma_raw=" << hex32(record.lma) << " vma_raw=" << hex32(record.vma);
            if (name)
            {
                std::cout << " name=" << quoted(*name);
                if (payload)
                {
                    std::cout << " candidate_file_offset=0x" << std::hex << payload->file_offset
                              << std::dec << " candidate_size=" << payload->bytes.size()
                              << " shadow_section=" << payload->shadow_index
                              << " load_segment=" << payload->program_index;
                }
                else
                {
                    std::cout << " payload_unresolved=" << status;
                }
            }
            else
            {
                std::cout << " name=unresolved";
            }
            std::cout << '\n';
        }
    }
    if (json)
    {
        elf::write_dvp_summary_json(std::cout, tables, max_entries - remaining, mapped);
        return static_cast<bool>(std::cout);
    }
    return true;
}

bool parse_number(std::string_view value, std::uint32_t& number)
{
    int base = 10;
    if (value.starts_with("0x") || value.starts_with("0X"))
    {
        value.remove_prefix(2);
        base = 16;
    }
    if (value.empty())
    {
        return false;
    }
    const auto result = std::from_chars(value.data(), value.data() + value.size(), number, base);
    return result.ec == std::errc{} && result.ptr == value.data() + value.size();
}

bool inspect_dvp_vu(const elf::c_file& file, std::uint32_t table, std::uint32_t index,
    ee_reference::e_vu_unit unit, std::uint32_t base, std::optional<std::uint32_t> entry)
{
    namespace ee = ee_reference;
    const auto selected = elf::select_dvp_payload(file, table, index);
    if (!selected)
    {
        std::cerr << "error: DVP selection: " << elf::dvp_mapping_error_name(selected.error()) << '\n';
        return false;
    }
    const auto& payload = selected->payload;
    const auto shadow = *file.section(payload.shadow_index);
    const auto size = ee::analysis::vu_memory_size(unit);
    if ((shadow.flags & 4u) == 0 || base >= size || base % 8u != 0 ||
        payload.bytes.size() % 8u != 0 || payload.bytes.size() > size - base)
    {
        std::cerr << "error: expected executable shadow and aligned bounded VU byte range\n";
        return false;
    }
    std::optional<ee::analysis::s_vu_flow> graph;
    if (entry)
    {
        if (*entry < base || *entry - base >= payload.bytes.size())
        {
            std::cerr << "error: entry is outside selected payload\n";
            return false;
        }
        auto result = ee::analysis::inspect_vu_bytes(payload.bytes, unit, base, *entry);
        if (!result)
        {
            std::cerr << "error: invalid VU entry or graph limit\n";
            return false;
        }
        graph = std::move(*result);
    }
    std::cout << "{\"kind\":\"dvp_vu_candidate\",\"interchange_version\":" << ee::interchange_version
              << ",\"table_section\":" << table << ",\"record_index\":" << index
              << ",\"name_hex\":\"";
    for (const char ch : selected->name)
    {
        const auto byte = static_cast<unsigned char>(ch);
        std::cout << "0123456789abcdef"[byte >> 4u] << "0123456789abcdef"[byte & 15u];
    }
    std::cout << "\",\"name_reference_raw\":" << selected->record.name_reference
              << ",\"lma_raw\":" << selected->record.lma
              << ",\"vma_raw\":" << selected->record.vma
              << ",\"shadow_section\":" << payload.shadow_index
              << ",\"load_segment\":" << payload.program_index
              << ",\"file_offset\":" << payload.file_offset
              << ",\"size\":" << payload.bytes.size()
              << ",\"unit\":\"" << (unit == ee::e_vu_unit::vu0 ? "vu0" : "vu1")
              << "\",\"base\":" << base << ",\"placement\":\"caller_supplied_byte_base\"";
    if (graph)
    {
        std::cout << ",\"flow\":";
        ee::analysis::write_vu_flow_json(std::cout, *graph);
    }
    else
    {
        std::cout << ",\"pairs\":[";
        for (std::size_t offset = 0; offset < payload.bytes.size(); offset += 8)
        {
            if (offset != 0)
            {
                std::cout << ',';
            }
            const auto pair = ee::decode_vu_pair(elf::detail::u32(payload.bytes, offset),
                elf::detail::u32(payload.bytes, offset + 4));
            std::cout << ee::vu_pair_json(pair, {base + static_cast<std::uint32_t>(offset), unit});
        }
        std::cout << ']';
    }
    std::cout << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_gp_json(const elf::c_file& file)
{
    namespace a = ee_reference::analysis;
    const auto result = a::discover_gp(file);
    if (!result)
    {
        std::cerr << "error: GP inspection failed (unsupported ELF, malformed metadata or work limit)\n";
        return false;
    }
    std::cout << "{\"kind\":\"ee_gp_candidates\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"conflicting_values\":"
              << (result->conflicting_values ? "true" : "false")
              << ",\"symbols_examined\":" << result->symbols_examined << ",\"candidates\":[";
    bool comma = false;
    for (const auto& item : result->entries)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"source\":\"" << a::gp_source_name(item.source)
                  << "\",\"value\":" << item.value << ",\"table_index\":" << item.table_index;
        if (item.symbol_index)
        {
            std::cout << ",\"symbol_index\":" << *item.symbol_index
                      << ",\"name\":" << ee_reference::quote_json(item.name);
        }
        std::cout << '}';
    }
    std::cout << "]}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_ee_flow_json(const elf::c_file& file, std::uint32_t entry, std::optional<std::uint32_t> gp,
                          bool intraprocedural)
{
    namespace a = ee_reference::analysis;
    const auto policy = intraprocedural ? a::e_ee_flow_policy::intraprocedural_candidates : a::e_ee_flow_policy::direct_edges;
    const auto graph = a::inspect_ee_elf_flow(file, entry, gp, 65536, 16000000, policy);
    if (!graph)
    {
        std::cerr << "error: EE flow inspection failed (entry, mapping or node limit)\n";
        return false;
    }
    const auto number = [](std::optional<std::uint32_t> value)
    {
        if (value)
        {
            std::cout << *value;
        }
        else
        {
            std::cout << "null";
        }
    };
    std::cout << "{\"kind\":\"" << (intraprocedural ? "ee_intraprocedural_candidates" : "ee_flow_candidates")
              << "\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"entry\":" << entry << ",\"gp_seed\":";
    number(gp);
    std::cout << ",\"nodes\":[";
    bool comma = false;
    for (const auto& node : graph->nodes)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"pc\":" << node.pc << ",\"word\":";
        number(node.word);
        constexpr std::string_view boundaries[]{"linear", "transfer", "indirect", "stop",
            "missing", "missing_delay", "complex_delay"};
        constexpr std::string_view transfers[]{"linear", "jump", "call", "conditional", "indirect", "stop"};
        constexpr std::string_view edges[]{"linear", "taken", "not_taken", "call_target", "call_return_candidate"};
        std::cout << ",\"boundary\":\"" << boundaries[static_cast<unsigned>(node.boundary)]
                  << "\",\"transfer\":\"" << transfers[static_cast<unsigned>(node.transfer.kind)]
                  << "\",\"likely\":" << (node.transfer.likely ? "true" : "false")
                  << ",\"link\":" << (node.transfer.link ? "true" : "false") << ",\"delay_pc\":";
        number(node.delay_pc);
        std::cout << ",\"delay_word\":";
        number(node.delay_word);
        std::cout << ",\"direct_target\":";
        number(node.transfer.target);
        std::cout << ",\"source_register\":";
        number(node.transfer.source_register);
        std::cout << ",\"indirect_low_word_candidate\":";
        number(node.indirect_candidate);
        std::cout << ",\"defining_pc\":";
        number(node.defining_pc);
        std::cout << ",\"indirect_executable_mapping\":";
        if (node.indirect_executable_mapping)
        {
            std::cout << (*node.indirect_executable_mapping ? "true" : "false");
        }
        else
        {
            std::cout << "null";
        }
        std::cout << ",\"successors\":[";
        bool separator = false;
        for (const auto& edge : node.successors)
        {
            if (separator)
            {
                std::cout << ',';
            }
            separator = true;
            std::cout << "{\"target\":" << edge.target << ",\"kind\":\""
                      << edges[static_cast<unsigned>(edge.kind)] << "\",\"executes_delay\":"
                      << (edge.executes_delay ? "true" : "false");
            if (intraprocedural)
            {
                std::cout << ",\"traversed\":"
                          << (a::traversed_ee_edge(edge.kind, policy) ? "true" : "false");
            }
            std::cout << '}';
        }
        std::cout << "]}";
    }
    std::cout << "]}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_entries(const elf::c_file& file, bool calls, bool patterns)
{
    namespace analysis = ee_reference::analysis;
    const auto result = patterns ? analysis::discover_entry_patterns(file) : analysis::discover_entries(file, calls);
    if (!result)
    {
        std::cerr << "error: discovery failed (unsupported ELF, malformed symbols or work limit)\n";
        return false;
    }
    std::cout << "{\"kind\":\"" << (patterns ? "ee_entry_pattern_hints" : "elf_function_hints")
              << "\",\"interchange_version\":"
              << ee_reference::interchange_version
              << ",\"association\":\"embedded_elf\",\"hints\":[";
    bool comma = false;
    for (const auto& entry : result->entries)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"evidence\":\"" << analysis::entry_evidence_name(entry.evidence)
                  << "\",\"address\":" << entry.address << ",\"size\":";
        if (entry.size)
        {
            std::cout << *entry.size;
        }
        else
        {
            std::cout << "null";
        }
        std::cout << ",\"program_header\":" << entry.program_index
                  << ",\"file_offset\":" << entry.file_offset << ",\"name_hex\":\"";
        for (char ch : entry.name)
        {
            const auto byte = static_cast<unsigned char>(ch);
            std::cout << "0123456789abcdef"[byte >> 4u] << "0123456789abcdef"[byte & 15u];
        }
        std::cout << '"';
        if (entry.symbol_table)
        {
            std::cout << ",\"symbol_table\":" << *entry.symbol_table
                      << ",\"symbol_index\":" << *entry.symbol_index;
        }
        if (entry.source_pc)
        {
            std::cout << ",\"source_pc\":" << *entry.source_pc
                      << ",\"source_word\":" << *entry.source_word;
        }
        std::cout << '}';
    }
    std::cout << "],\"rejected_entries\":" << result->rejected_entries
              << ",\"rejected_calls\":" << result->rejected_calls
              << ",\"symbols_examined\":" << result->symbols_examined
              << ",\"words_examined\":" << result->words_examined << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_pointer_entries(const elf::c_file& file, bool mixed)
{
    namespace analysis = ee_reference::analysis;
    const auto result = analysis::discover_pointer_entries(file, {}, mixed ?
        analysis::e_pointer_scan_policy::include_mixed_wax : analysis::e_pointer_scan_policy::data_sections);
    if (!result)
    {
        std::cerr << "error: pointer discovery unsupported or work limit exceeded\n";
        return false;
    }
    std::cout << "{\"kind\":\"" << (mixed ? "ee_mixed_pointer_entry_hints" : "ee_pointer_entry_hints")
              << "\",\"interchange_version\":" << ee_reference::interchange_version << ",\"hints\":[";
    bool comma = false;
    for (const auto& entry : result->entries)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"evidence\":\"raw_pointer\",\"address\":" << entry.target
                  << ",\"program_header\":" << entry.target_program
                  << ",\"file_offset\":" << entry.target_file_offset
                  << ",\"target_word\":" << entry.target_word
                  << ",\"source_section\":" << entry.source_section
                  << ",\"source_program\":" << entry.source_program
                  << ",\"source_address\":" << entry.source_address
                  << ",\"source_file_offset\":" << entry.source_file_offset;
        if (mixed)
        {
            std::cout << ",\"source_flags\":" << entry.source_flags;
        }
        if (entry.run_address)
        {
            std::cout << ",\"run_address\":" << *entry.run_address
                      << ",\"run_words\":" << entry.run_words;
        }
        std::cout << '}';
    }
    std::cout << "],\"families\":[";
    comma = false;
    for (const auto& family : result->families)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"evidence\":\"fixed_stride_pointer_family\",\"source_section\":" << family.source_section
                  << ",\"source_program\":" << family.source_program
                  << ",\"first_slot\":" << family.first_slot
                  << ",\"first_file_offset\":" << family.first_file_offset
                  << ",\"stride_bytes\":" << family.stride_bytes
                  << ",\"rows\":" << family.rows << '}';
    }
    std::cout << "],\"sections_examined\":" << result->sections_examined
              << ",\"sections_rejected\":" << result->sections_rejected
              << ",\"words_examined\":" << result->words_examined
              << ",\"mapping_rejected\":" << result->mapping_rejected
              << ",\"selector_rejected\":" << result->selector_rejected
              << ",\"pointer_runs\":" << result->pointer_runs << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_entry_audit(const elf::c_file& file, bool mixed)
{
    namespace analysis = ee_reference::analysis;
    const auto result = analysis::audit_entry_candidates(file, {}, mixed ?
        analysis::e_pointer_scan_policy::include_mixed_wax : analysis::e_pointer_scan_policy::data_sections);
    if (!result)
    {
        std::cerr << "error: entry audit unsupported, malformed symbols or work limit exceeded\n";
        return false;
    }
    std::cout << "{\"kind\":\"" << (mixed ? "ee_mixed_entry_audit" : "ee_entry_audit")
              << "\",\"interchange_version\":" << ee_reference::interchange_version << ",\"records\":[";
    bool comma = false;
    for (const auto& item : result->records)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"address\":" << item.address
                  << ",\"elf_entries\":" << item.elf_entries << ",\"symbols\":" << item.symbols
                  << ",\"calls\":" << item.calls << ",\"frames\":" << item.frames
                  << ",\"leaves\":" << item.leaves << ",\"tail_stubs\":" << item.tail_stubs
                  << ",\"pointers\":" << item.pointers
                  << ",\"array_slots\":" << item.array_slots << ",\"family_memberships\":" << item.family_memberships
                  << ",\"executable_sections\":" << item.executable_sections
                  << ",\"data_sections\":" << item.data_sections << ",\"section_conflicts\":" << item.section_conflicts
                  << ",\"disposition\":\"" << analysis::entry_disposition_name(item.disposition) << '"';
        if (mixed)
        {
            std::cout << ",\"mixed_pointers\":" << item.mixed_pointers
                      << ",\"pointer_only\":" << (item.pointer_only ? "true" : "false")
                      << ",\"pointer_flow\":\"" << analysis::pointer_flow_evidence_name(item.pointer_flow) << '"'
                      << ",\"pointer_flow_nodes\":" << item.pointer_flow_nodes;
            const auto& boundaries = item.pointer_boundaries;
            std::cout << ",\"pointer_boundaries\":{\"returns\":" << boundaries.returns
                      << ",\"unresolved\":" << boundaries.unresolved
                      << ",\"unknown_selector\":" << boundaries.unknown_selector
                      << ",\"recognized_stop\":" << boundaries.recognized_stop
                      << ",\"selector_unknown\":" << boundaries.selector_unknown
                      << ",\"selector_outside_support\":" << boundaries.selector_outside_support
                      << ",\"selector_literal\":" << boundaries.selector_literal
                      << ",\"stop_transfer_fields\":" << boundaries.stop_transfer_fields
                      << ",\"stop_exception_effect\":" << boundaries.stop_exception_effect
                      << ",\"stop_system_context\":" << boundaries.stop_system_context
                      << ",\"stop_other\":" << boundaries.stop_other
                      << ",\"missing\":" << boundaries.missing
                      << ",\"missing_delay\":" << boundaries.missing_delay
                      << ",\"complex_delay\":" << boundaries.complex_delay
                      << ",\"undefined_link\":" << boundaries.undefined_link;
            if (boundaries.first_incomplete_pc)
            {
                std::cout << ",\"first_incomplete_pc\":" << *boundaries.first_incomplete_pc;
                if (boundaries.first_incomplete_word)
                {
                    std::cout << ",\"first_incomplete_word\":" << *boundaries.first_incomplete_word;
                }
            }
            std::cout << '}';
        }
        if (item.program)
        {
            std::cout << ",\"program_header\":" << *item.program << ",\"file_offset\":" << *item.file_offset
                      << ",\"first_word\":" << *item.first_word;
        }
        if (item.path_bytes)
        {
            std::cout << ",\"path_bytes\":" << *item.path_bytes;
        }
        if (item.text_bytes)
        {
            std::cout << ",\"text_bytes\":" << *item.text_bytes;
        }
        if (item.identifier_bytes)
        {
            std::cout << ",\"identifier_bytes\":" << *item.identifier_bytes;
        }
        if (item.small_scalar_words)
        {
            std::cout << ",\"small_scalar_words\":" << *item.small_scalar_words;
        }
        std::cout << '}';
    }
    std::cout << "],\"retained\":" << result->retained << ",\"withheld\":" << result->withheld
              << ",\"conflicts\":" << result->conflicts;
    if (mixed)
    {
        std::cout << ",\"pointer_returns\":" << result->pointer_returns
                  << ",\"pointer_unresolved\":" << result->pointer_unresolved
                  << ",\"pointer_incomplete\":" << result->pointer_incomplete
                  << ",\"pointer_node_limited\":" << result->pointer_node_limited
                  << ",\"pointer_no_return\":" << result->pointer_no_return;
    }
    std::cout << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_entry_relationships(const elf::c_file& file)
{
    namespace analysis = ee_reference::analysis;
    const auto audit = analysis::audit_entry_candidates(file, {}, analysis::e_pointer_scan_policy::include_mixed_wax);
    if (!audit)
    {
        std::cerr << "error: entry audit failed\n";
        return false;
    }
    const auto result = analysis::inspect_entry_relationships(file, *audit);
    if (!result)
    {
        std::cerr << "error: entry relationship inspection failed or exceeded work limit\n";
        return false;
    }
    std::cout << "{\"kind\":\"ee_entry_relationships\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"walks\":[";
    bool comma = false;
    for (const auto& walk : result->walks)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"entry\":" << walk.entry << ",\"node_limited\":" << (walk.node_limited ? "true" : "false")
                  << ",\"ordinary\":" << walk.ordinary << ",\"delays\":" << walk.delays
                  << ",\"shared_ordinary\":" << walk.shared_ordinary << ",\"shared_delays\":" << walk.shared_delays;
        if (walk.thunk_transfer)
        {
            std::cout << ",\"thunk_transfer\":" << *walk.thunk_transfer
                      << ",\"thunk_indirect\":" << (walk.thunk_indirect ? "true" : "false");
            if (walk.thunk_target)
            {
                std::cout << ",\"thunk_target\":" << *walk.thunk_target;
            }
            if (walk.thunk_slot)
            {
                std::cout << ",\"thunk_slot\":" << *walk.thunk_slot
                          << ",\"thunk_linked_raw\":" << *walk.thunk_linked_raw;
                if (walk.thunk_linked_target)
                {
                    std::cout << ",\"thunk_linked_target\":" << *walk.thunk_linked_target;
                }
            }
        }
        std::cout << '}';
    }
    std::cout << "],\"relations\":[";
    comma = false;
    for (const auto& relation : result->relations)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"from\":" << relation.from << ",\"to\":" << relation.to
                  << ",\"kind\":\"" << (relation.kind == analysis::e_entry_relation::ordinary_entry ?
                      "ordinary_entry" : "delay_entry") << "\"}";
    }
    std::cout << "],\"ordinary_pcs\":" << result->ordinary_pcs << ",\"delay_pcs\":" << result->delay_pcs
              << ",\"combined_pcs\":" << result->combined_pcs
              << ",\"shared_ordinary_pcs\":" << result->shared_ordinary_pcs
              << ",\"shared_delay_pcs\":" << result->shared_delay_pcs
              << ",\"node_limited\":" << result->node_limited << "}\n";
    return static_cast<bool>(std::cout);
}

// Versioned whitespace-token request, bounded before parsing. Names are
// byte-hex, provider IDs are uint64, and no address is dereferenced.
bool inspect_erx_policy(std::span<const std::uint8_t> bytes)
{
    constexpr std::size_t provider_limit = 4096u;
    constexpr std::size_t word_limit = 1000000u;
    std::istringstream input(std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
    input.imbue(std::locale::classic());
    std::string token;
    const auto number = [&](std::uint32_t& value)
    {
        return static_cast<bool>(input >> token) && parse_number(token, value);
    };
    const auto identity = [&](std::uint64_t& value)
    {
        if (!(input >> token))
        {
            return false;
        }
        std::string_view digits = token;
        int radix = 10;
        if (digits.starts_with("0x") || digits.starts_with("0X"))
        {
            digits.remove_prefix(2);
            radix = 16;
        }
        if (digits.empty())
        {
            return false;
        }
        const auto parsed = std::from_chars(digits.data(), digits.data() + digits.size(), value, radix);
        return parsed.ec == std::errc{} && parsed.ptr == digits.data() + digits.size();
    };
    const auto name = [&](std::string& value)
    {
        if (!(input >> token) || token.empty() || token.size() > 512u || token.size() % 2u != 0)
        {
            return false;
        }
        value.clear();
        for (std::size_t i = 0; i < token.size(); i += 2u)
        {
            unsigned byte = 0;
            const auto parsed = std::from_chars(token.data() + i, token.data() + i + 2u, byte, 16);
            if (parsed.ec != std::errc{} || parsed.ptr != token.data() + i + 2u || byte == 0)
            {
                return false;
            }
            value.push_back(static_cast<char>(byte));
        }
        return true;
    };
    using policy_type = elf::e_erx_version_policy;
    using stop_type = elf::e_erx_library_stop;
    if (!(input >> token) || token != "ERX_POLICY_V1" || !(input >> token))
    {
        return false;
    }
    policy_type policy;
    const auto policy_name = token;
    if (token == "ignore")
    {
        policy = policy_type::ignore;
    }
    else if (token == "exact_low16")
    {
        policy = policy_type::exact_low16;
    }
    else if (token == "exact_raw")
    {
        policy = policy_type::exact_raw;
    }
    else
    {
        return false;
    }
    std::array<std::uint8_t, 32> header_bytes{};
    for (std::size_t i = 0; i < 8u; ++i)
    {
        std::uint32_t word = 0;
        if (!number(word))
        {
            return false;
        }
        for (unsigned j = 0; j < 4u; ++j)
        {
            header_bytes[i * 4u + j] = static_cast<std::uint8_t>(word >> (8u * j));
        }
    }
    const auto header = elf::observe_erx_record_header(header_bytes);
    std::string import_name;
    std::uint32_t slot_address = 0, first = 0, second = 0, active_count = 0, provider_count = 0;
    if (!header || header->kind != elf::e_erx_record_kind::stub ||
        !name(import_name) || !number(slot_address) || !number(first) || !number(second) ||
        !number(active_count) || active_count > provider_limit)
    {
        return false;
    }
    std::vector<std::uint64_t> active(active_count);
    for (auto& id : active)
    {
        if (!identity(id))
        {
            return false;
        }
    }
    if (!number(provider_count) || provider_count > provider_limit)
    {
        return false;
    }
    // Size all backing arrays before taking views; never invalidate
    // name/word spans by growing the owning vectors.
    std::vector<std::string> names(provider_count);
    std::vector<std::vector<std::uint32_t>> words(provider_count);
    std::vector<elf::s_erx_export_view> providers;
    providers.reserve(provider_count);
    std::size_t total_words = 0;
    for (std::size_t i = 0; i < provider_count; ++i)
    {
        std::uint64_t id = 0;
        std::uint32_t address = 0, version = 0, count = 0;
        if (!identity(id) || !number(address) || !name(names[i]) ||
            !number(version) || !(input >> token))
        {
            return false;
        }
        stop_type stop;
        if (token == "sentinel")
        {
            stop = stop_type::sentinel;
        }
        else if (token == "next_marker")
        {
            stop = stop_type::next_marker;
        }
        else if (token == "range_end")
        {
            stop = stop_type::range_end;
        }
        else if (token == "truncated")
        {
            stop = stop_type::truncated;
        }
        else if (token == "word_limit")
        {
            stop = stop_type::word_limit;
        }
        else
        {
            return false;
        }
        if (!number(count) || count > word_limit - total_words)
        {
            return false;
        }
        total_words += count;
        words[i].resize(count);
        for (auto& word : words[i])
        {
            if (!number(word))
            {
                return false;
            }
        }
        providers.push_back({id, address, names[i], version, words[i], stop});
    }
    if (input >> token)
    {
        return false;
    }
    const elf::s_erx_addressed_slot slot{slot_address, elf::observe_erx_stub_slot(first, second)};
    const auto observation = elf::observe_erx_provider_policy(*header, import_name, slot,
        providers, active, policy);
    if (!observation)
    {
        return false;
    }
    const auto status_name = [](elf::e_erx_policy_status status)
    {
        using status_type = elf::e_erx_policy_status;
        switch (status)
        {
        case status_type::no_matching_record: return "no_matching_record";
        case status_type::ambiguous_records: return "ambiguous_records";
        case status_type::incomplete_record: return "incomplete_record";
        case status_type::missing_ordinal: return "missing_ordinal";
        case status_type::zero_word: return "zero_word";
        case status_type::unique_nonzero_word: return "unique_nonzero_word";
        }
        return "unknown";
    };
    const auto binding_name = [](elf::e_erx_binding_status status)
    {
        using status_type = elf::e_erx_binding_status;
        switch (status)
        {
        case status_type::observed_word: return "observed_word";
        case status_type::ordinal_outside_record: return "ordinal_outside_record";
        case status_type::incomplete_record: return "incomplete_record";
        }
        return "unknown";
    };
    const auto boolean = [](bool flag) { return flag ? "true" : "false"; };
    std::cout << "{\"kind\":\"erx_provider_policy_observations\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"policy_source\":\"caller_supplied_unverified\""
              << ",\"version_policy\":\"" << policy_name << "\",\"name_hex\":";
    elf::json_detail::name_hex(std::cout, import_name);
    std::cout << ",\"stub_header_words\":[";
    for (std::size_t i = 0; i < header->raw.size(); ++i)
    {
        if (i != 0)
        {
            std::cout << ',';
        }
        std::cout << header->raw[i];
    }
    std::cout << "],\"slot_address\":" << slot_address << ",\"slot_words\":[" << first << ',' << second
              << "],\"ordinal\":" << observation->binding.ordinal
              << ",\"import_version_raw\":" << observation->binding.import_version_raw
              << ",\"active_providers\":[";
    for (std::size_t i = 0; i < active.size(); ++i)
    {
        if (i != 0)
        {
            std::cout << ',';
        }
        std::cout << '"' << active[i] << '"';
    }
    std::cout << "],\"provider_count\":" << providers.size()
              << ",\"status\":\"" << status_name(observation->status)
              << "\",\"matching_records\":" << observation->matching_records
              << ",\"unique_candidate\":";
    if (observation->unique_candidate)
    {
        std::cout << *observation->unique_candidate;
    }
    else
    {
        std::cout << "null";
    }
    std::cout << ",\"candidates\":[";
    for (std::size_t i = 0; i < observation->binding.candidates.size(); ++i)
    {
        if (i != 0)
        {
            std::cout << ',';
        }
        const auto& candidate = observation->binding.candidates[i];
        const auto& flags = observation->policy_candidates[i];
        std::cout << "{\"provider_index\":" << candidate.provider_index
                  << ",\"provider\":\"" << candidate.provider << '"'
                  << ",\"record_address\":" << candidate.record_address
                  << ",\"version_raw\":" << candidate.version_raw
                  << ",\"low_version_equal\":" << boolean(candidate.low_version_equal)
                  << ",\"active\":" << boolean(flags.active)
                  << ",\"version_matches\":" << boolean(flags.version_matches)
                  << ",\"status\":\"" << binding_name(candidate.status) << "\",\"raw_word\":";
        if (candidate.raw_word)
        {
            std::cout << *candidate.raw_word;
        }
        else
        {
            std::cout << "null";
        }
        std::cout << '}';
    }
    std::cout << "]}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_local_got(const elf::c_file& file, char** argv)
{
    std::uint32_t section = 0, index = 0, destination = 0, gp = 0, address = 0, value = 0;
    if (!parse_number(argv[3], section) || !parse_number(argv[4], index) ||
        !parse_number(argv[5], destination) || !parse_number(argv[6], gp) ||
        !parse_number(argv[7], address) || !parse_number(argv[8], value))
    {
        return false;
    }
    const auto pair = elf::observe_local_got_pair(file, section, index, destination, gp, address, value);
    if (!pair)
    {
        std::cerr << "error: unsupported or invalid local GOT pair\n";
        return false;
    }
    const auto& projection = pair->projection;
    const auto boolean = [](bool flag) { return flag ? "true" : "false"; };
    std::cout << "{\"kind\":\"mips_local_got_projection\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"terms_source\":\"caller_supplied\""
              << ",\"relocation_section\":" << pair->relocation_section
              << ",\"got_index\":" << pair->got_index << ",\"lo_index\":" << pair->lo_index
              << ",\"target_section\":" << pair->target_section
              << ",\"symbol_table\":" << pair->symbol_table << ",\"symbol_index\":" << pair->symbol_index
              << ",\"symbol_section\":" << pair->symbol_section
              << ",\"got_offset\":" << pair->got_offset << ",\"lo_offset\":" << pair->lo_offset
              << ",\"got_word\":" << pair->got_word << ",\"lo_word\":" << pair->lo_word
              << ",\"ahl\":" << projection.ahl << ",\"destination\":" << destination
              << ",\"gp\":" << gp << ",\"slot_address\":" << address << ",\"slot_value\":" << value
              << ",\"required_page\":" << projection.required_page << ",\"got_delta\":" << projection.got_delta
              << ",\"projected_got\":" << projection.got_word << ",\"projected_lo\":" << projection.lo_word
              << ",\"slot_aligned\":" << boolean(projection.slot_aligned)
              << ",\"delta_fits_signed16\":" << boolean(projection.delta_fits_signed16)
              << ",\"page_matches\":" << boolean(projection.page_matches) << "}\n";
    return static_cast<bool>(std::cout);
}

int inspect_mips_field(char** argv)
{
    std::uint32_t type = 0, raw = 0;
    elf::s_field_terms terms{};
    if (!parse_number(argv[2], type) || !parse_number(argv[3], raw) ||
        !parse_number(argv[4], terms.symbol) || !parse_number(argv[5], terms.place) ||
        !parse_number(argv[6], terms.effective_address) || !parse_number(argv[7], terms.got_offset) ||
        !parse_number(argv[8], terms.literal_delta))
    {
        return 2;
    }
    const std::string_view model = argv[9];
    if (model == "local")
    {
        terms.model = elf::e_field_model::local_section;
    }
    else if (model == "external")
    {
        terms.model = elf::e_field_model::external;
    }
    else if (model == "pc16-scaled")
    {
        terms.model = elf::e_field_model::pc16_scaled;
    }
    else if (model == "pc16-unscaled")
    {
        terms.model = elf::e_field_model::pc16_unscaled;
    }
    else
    {
        return 2;
    }
    const auto result = elf::project_mips_field(type, raw, terms);
    if (!result)
    {
        std::cerr << "error: unsupported relocation field/model or invalid input\n";
        return 1;
    }
    const auto boolean = [](bool value) { return value ? "true" : "false"; };
    std::cout << "{\"kind\":\"mips_field_projection\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"type\":" << type
              << ",\"raw\":" << raw << ",\"model\":\"" << model
              << "\",\"terms_source\":\"caller_supplied\",\"symbol\":" << terms.symbol
              << ",\"place\":" << terms.place << ",\"effective_address\":" << terms.effective_address
              << ",\"got_offset\":" << terms.got_offset << ",\"literal_delta\":" << terms.literal_delta
              << ",\"value\":" << result->value << ",\"projected\":" << result->projected
              << ",\"mask\":" << result->mask << ",\"aligned\":" << boolean(result->aligned)
              << ",\"fits_signed16\":" << boolean(result->fits_signed16)
              << ",\"fits_unsigned16\":" << boolean(result->fits_unsigned16)
              << ",\"jump_region_matches\":";
    if (result->jump_region_matches)
    {
        std::cout << boolean(*result->jump_region_matches);
    }
    else
    {
        std::cout << "null";
    }
    std::cout << ",\"decoded_jump_target\":";
    if (result->decoded_jump_target)
    {
        std::cout << *result->decoded_jump_target;
    }
    else
    {
        std::cout << "null";
    }
    std::cout << "}\n";
    return std::cout ? 0 : 1;
}

bool inspect_gp_disp(const elf::c_file& file, std::uint32_t section,
    std::uint32_t base, std::uint32_t gp)
{
    const auto result = elf::observe_gp_disp(file, section, base, gp);
    if (!result)
    {
        std::cerr << "error: GP displacement observation failed (invalid ELF, placement or work limit)\n";
        return false;
    }
    std::cout << "{\"kind\":\"mips_gp_disp_observations\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"target_section\":" << section
              << ",\"placement_base\":" << base << ",\"gp\":" << gp
              << ",\"placement_source\":\"caller_supplied\",\"pairs\":[";
    bool comma = false;
    for (const auto& pair : result->pairs)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"relocation_section\":" << pair.relocation_section
                  << ",\"hi_index\":" << pair.hi_index << ",\"lo_index\":" << pair.lo_index
                  << ",\"symbol_table\":" << pair.symbol_table << ",\"symbol_index\":" << pair.symbol_index
                  << ",\"hi_offset\":" << pair.hi_offset << ",\"lo_offset\":" << pair.lo_offset
                  << ",\"hi_place\":" << pair.hi_place << ",\"lo_place\":" << pair.lo_place
                  << ",\"hi_word\":" << pair.hi_word << ",\"lo_word\":" << pair.lo_word
                  << ",\"ahl\":" << pair.projection.ahl << ",\"value\":" << pair.projection.value
                  << ",\"projected_hi\":" << pair.projection.hi_word
                  << ",\"projected_lo\":" << pair.projection.lo_word << '}';
    }
    std::cout << "],\"unresolved\":[";
    comma = false;
    for (const auto& row : result->unresolved)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"relocation_section\":" << row.relocation_section
                  << ",\"relocation_index\":" << row.relocation_index
                  << ",\"symbol_table\":" << row.symbol_table
                  << ",\"symbol_index\":" << row.relocation.symbol_field
                  << ",\"offset\":" << row.relocation.offset
                  << ",\"info\":" << row.relocation.info << ",\"word\":";
        if (row.word)
        {
            std::cout << *row.word;
        }
        else
        {
            std::cout << "null";
        }
        std::cout << '}';
    }
    std::cout << "],\"examined\":" << result->examined << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_mips_halves(const elf::c_file& file, bool extended)
{
    const auto result = [&]() -> std::expected<elf::s_extended_half_report, elf::e_half_error>
    {
        if (extended)
        {
            return elf::observe_extended_mips_halves(file);
        }
        auto strict = elf::observe_mips_halves(file);
        if (!strict)
        {
            return std::unexpected(strict.error());
        }
        return elf::s_extended_half_report{std::move(*strict), {}, 0, 0, 0};
    }();
    if (!result)
    {
        std::cerr << "error: ordinary REL halfword observation failed (unsupported ELF, malformed table or work limit)\n";
        return false;
    }
    const auto optional_number = [](const auto& value)
    {
        if (value)
        {
            std::cout << *value;
        }
        else
        {
            std::cout << "null";
        }
    };
    std::cout << "{\"kind\":\"" << (extended ? "mips_rel_extended_half_observations" : "mips_rel_half_observations")
              << "\",\"interchange_version\":" << ee_reference::interchange_version
              << ",\"address_space\":\"elf_section_relative_byte\",\"records\":[";
    bool comma = false;
    for (const auto& row : result->strict.records)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"relocation_section\":" << row.relocation_section
                  << ",\"relocation_index\":" << row.relocation_index
                  << ",\"target_section\":" << row.target_section
                  << ",\"symbol_table\":" << row.symbol_table
                  << ",\"symbol_index\":" << row.relocation.symbol_field
                  << ",\"offset\":" << row.relocation.offset << ",\"info\":" << row.relocation.info
                  << ",\"type\":" << static_cast<unsigned>(row.relocation.type)
                  << ",\"association\":\"" << elf::half_association_name(row.association)
                  << "\",\"file_offset\":";
        optional_number(row.file_offset);
        std::cout << ",\"word\":";
        optional_number(row.word);
        std::cout << ",\"partner_index\":";
        optional_number(row.partner_index);
        std::cout << ",\"ahl\":";
        optional_number(row.ahl);
        if (extended)
        {
            const auto& observation = result->extended[static_cast<std::size_t>(&row - result->strict.records.data())];
            std::cout << ",\"extended\":{\"status\":\"" << elf::extended_half_name(observation.status)
                      << "\",\"high_indices\":[";
            bool separator = false;
            for (const auto index : observation.high_indices)
            {
                if (separator)
                {
                    std::cout << ',';
                }
                separator = true;
                std::cout << index;
            }
            std::cout << "],\"low_index\":";
            optional_number(observation.low_index);
            std::cout << ",\"ahl\":";
            optional_number(observation.ahl);
            std::cout << ",\"signed_low\":";
            optional_number(observation.signed_low);
            std::cout << '}';
        }
        std::cout << '}';
    }
    std::cout << "],\"examined\":" << result->strict.examined << ",\"rela_skipped\":" << result->strict.rela_skipped
              << ",\"pairs\":" << result->strict.pairs;
    if (extended)
    {
        std::cout << ",\"repeated_runs\":" << result->repeated_runs
                  << ",\"repeated_highs\":" << result->repeated_highs
                  << ",\"rejected_runs\":" << result->rejected_runs;
    }
    std::cout << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_pointer_assignments(const elf::c_file& file)
{
    const auto result = ee_reference::analysis::scan_pointer_assignments(file);
    if (!result)
    {
        std::cerr << "error: pointer assignment scan failed or exceeded work limit\n";
        return false;
    }
    const auto numbers = [](const auto& values)
    {
        std::cout << '[';
        bool comma = false;
        for (const auto value : values)
        {
            if (comma)
            {
                std::cout << ',';
            }
            comma = true;
            std::cout << value;
        }
        std::cout << ']';
    };
    const auto number = [](const auto& value)
    {
        if (value)
        {
            std::cout << *value;
        }
        else
        {
            std::cout << "null";
        }
    };
    const auto constant = [&](const auto& value)
    {
        std::cout << "{\"value\":" << value.value << ",\"definition_pcs\":";
        numbers(value.definition_pcs);
        std::cout << '}';
    };
    std::cout << "{\"kind\":\"ee_pointer_assignments\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"slots\":[";
    bool comma = false;
    for (const auto& slot : result->slots)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"address\":" << slot.address << ",\"program\":" << slot.mapping.program
                  << ",\"file_offset\":";
        number(slot.mapping.file_offset);
        std::cout << ",\"linked_raw\":";
        number(slot.mapping.linked_raw);
        std::cout << ",\"runtime_value\":null,\"jump_pcs\":";
        numbers(slot.jump_pcs);
        std::cout << ",\"consumers\":[";
        bool consumer_comma = false;
        for (const auto& consumer : slot.consumers)
        {
            if (consumer_comma)
            {
                std::cout << ',';
            }
            consumer_comma = true;
            std::cout << "{\"jump_pc\":" << consumer.jump_pc << ",\"jump_word\":" << consumer.jump_word
                      << ",\"load_pc\":" << consumer.load_pc << ",\"load_word\":" << consumer.load_word
                      << ",\"source_register\":" << consumer.source_register
                      << ",\"legacy\":" << (consumer.legacy ? "true" : "false")
                      << ",\"base\":";
            constant(consumer.base);
            std::cout << ",\"copy_pcs\":";
            numbers(consumer.copy_pcs);
            std::cout << '}';
        }
        std::cout << "],\"distinct_values\":";
        numbers(slot.distinct_values);
        std::cout << ",\"conflicting_values\":" << (slot.distinct_values.size() > 1 ? "true" : "false")
                  << ",\"unknown_values\":" << slot.unknown_values << ",\"stores\":[";
        bool separator = false;
        for (const auto& store : slot.stores)
        {
            if (separator)
            {
                std::cout << ',';
            }
            separator = true;
            std::cout << "{\"pc\":" << store.pc << ",\"word\":" << store.word << ",\"base\":";
            constant(store.base);
            std::cout << ",\"value\":";
            if (store.value)
            {
                constant(*store.value);
            }
            else
            {
                std::cout << "null";
            }
            std::cout << ",\"executable_candidate\":" << (store.executable_candidate ? "true" : "false")
                      << ",\"target_word\":";
            number(store.target_word);
            std::cout << '}';
        }
        std::cout << "]}";
    }
    std::cout << "],\"words_examined\":" << result->words_examined
              << ",\"sections_rejected\":" << result->sections_rejected
              << ",\"known_bases\":" << result->known_bases << ",\"stores\":" << result->stores
              << ",\"indirect_slots\":" << result->indirect_slots
              << ",\"legacy_indirect_slots\":" << result->legacy_indirect_slots
              << ",\"bounded_consumers\":" << result->bounded_consumers
              << ",\"additional_consumers\":" << result->additional_consumers
              << ",\"nonwritable_indirect_slots\":" << result->nonwritable_indirect_slots << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_vtable_families(const elf::c_file& file)
{
    const auto result = ee_reference::analysis::scan_vtable_families(file);
    if (!result)
    {
        std::cerr << "error: vtable family scan failed or exceeded work limit\n";
        return false;
    }
    const auto numbers = [](const auto& items)
    {
        std::cout << '[';
        bool comma = false;
        for (const auto value : items)
        {
            if (comma)
            {
                std::cout << ',';
            }
            comma = true;
            std::cout << value;
        }
        std::cout << ']';
    };
    std::cout << "{\"kind\":\"ee_vtable_families\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"layouts\":[";
    bool comma = false;
    for (const auto& layout : result->layouts)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"base\":" << layout.base << ",\"run_address\":" << layout.run_address
                  << ",\"section\":" << layout.section << ",\"store_indices\":";
        numbers(layout.stores);
        std::cout << ",\"receiver_offsets\":";
        numbers(layout.receiver_offsets);
        std::cout << ",\"methods\":[";
        bool separator = false;
        for (const auto& method : layout.methods)
        {
            if (separator)
            {
                std::cout << ',';
            }
            separator = true;
            std::cout << "{\"offset\":" << method.offset << ",\"linked_target\":" << method.target << '}';
        }
        std::cout << "]}";
    }
    std::cout << "],\"relations\":[";
    comma = false;
    for (const auto& relation : result->relations)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"first\":" << relation.first << ",\"second\":" << relation.second
                  << ",\"shared\":" << relation.shared << ",\"distinct_shared\":" << relation.distinct_shared
                  << ",\"different\":" << relation.different << ",\"shared_offsets\":";
        numbers(relation.shared_offsets);
        std::cout << ",\"different_offsets\":";
        numbers(relation.different_offsets);
        std::cout << '}';
    }
    std::cout << "],\"comparisons\":" << result->comparisons << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_vtable_evidence(const elf::c_file& file)
{
    const auto result = ee_reference::analysis::scan_vtable_evidence(file);
    if (!result)
    {
        std::cerr << "error: vtable evidence scan failed or exceeded work limit\n";
        return false;
    }
    std::cout << "{\"kind\":\"ee_vtable_evidence\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"stores\":[";
    bool comma = false;
    for (const auto& record : result->stores)
    {
        if (comma) 
        {
            std::cout << ',';
        }
        comma = true;
        const auto& store = record.installation;
        std::cout << "{\"start\":" << store.start << ",\"store_pc\":" << store.store_pc
                  << ",\"receiver_register\":" << store.receiver_register
                  << ",\"receiver_offset\":" << store.receiver_offset
                  << ",\"table_address\":" << store.table_address
                  << ",\"source_section\":" << record.source_section
                  << ",\"source_file_offset\":" << record.source_file_offset
                  << ",\"table_section\":" << record.table_section
                  << ",\"table_program\":" << record.table_program
                  << ",\"table_file_offset\":" << record.table_file_offset
                  << ",\"table_section_flags\":" << record.table_section_flags
                  << ",\"table_program_flags\":" << record.table_program_flags
                  << ",\"run_address\":" << record.run_address << ",\"run_words\":" << record.run_words
                  << ",\"prefix_words\":[";
        for (std::size_t i = 0; i < record.prefix_words.size(); ++i)
        {
            if (i != 0)
            {
                std::cout << ',';
            }
            std::cout << record.prefix_words[i];
        }
        std::cout << "],\"words\":[";
        for (std::size_t i = 0; i < store.words.size(); ++i)
        {
            if (i != 0) 
        {
            std::cout << ',';
        }
            std::cout << store.words[i];
        }
        std::cout << "]}";
    }
    std::cout << "],\"shapes\":[";
    comma = false;
    for (const auto& shape : result->shapes)
    {
        if (comma) 
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"receiver_offset\":" << shape.receiver_offset
                  << ",\"table_offset\":" << shape.table_offset << ",\"jump_pcs\":[";
        for (std::size_t i = 0; i < shape.jump_pcs.size(); ++i)
        {
            if (i != 0) 
        {
            std::cout << ',';
        }
            std::cout << shape.jump_pcs[i];
        }
        std::cout << "]}";
    }
    std::cout << "],\"slots\":[";
    comma = false;
    for (const auto& slot : result->slots)
    {
        if (comma) 
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"store_index\":" << slot.store_index << ",\"shape_index\":" << slot.shape_index
                  << ",\"slot_address\":" << slot.slot_address
                  << ",\"slot_file_offset\":" << slot.slot_file_offset
                  << ",\"linked_target\":" << slot.linked_target << ",\"runtime_target\":null}";
    }
    std::cout << "],\"words_examined\":" << result->words_examined
              << ",\"sections_rejected\":" << result->sections_rejected
              << ",\"ambiguous_bases\":" << result->ambiguous_bases
              << ",\"pointer_runs\":" << result->pointer_runs
              << ",\"pointer_families\":" << result->pointer_families << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_object_dispatch(const elf::c_file& file)
{
    const auto result = ee_reference::analysis::scan_object_dispatch(file);
    if (!result)
    {
        std::cerr << "error: object dispatch scan failed or exceeded work limit\n";
        return false;
    }
    std::cout << "{\"kind\":\"ee_object_dispatch\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"sites\":[";
    bool comma = false;
    for (const auto& site : result->sites)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"jump_pc\":" << site.jump_pc << ",\"jump_word\":" << site.jump_word
                  << ",\"source_register\":" << site.source_register
                  << ",\"root_register\":" << site.root_register
                  << ",\"link\":" << (site.link ? "true" : "false")
                  << ",\"target\":null,\"dependencies\":[";
        bool separator = false;
        for (const auto& dependency : site.dependencies)
        {
            if (separator)
            {
                std::cout << ',';
            }
            separator = true;
            std::cout << "{\"pc\":" << dependency.pc << ",\"word\":" << dependency.word
                      << ",\"base_register\":" << dependency.base_register
                      << ",\"result_register\":" << dependency.result_register
                      << ",\"offset\":" << dependency.offset
                      << ",\"kind\":\"" << (dependency.load ? "load32" : "copy") << "\"}";
        }
        std::cout << "]}";
    }
    std::cout << "],\"words_examined\":" << result->words_examined
              << ",\"sections_rejected\":" << result->sections_rejected << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_indirect_evidence(const elf::c_file& file)
{
    namespace analysis = ee_reference::analysis;
    const auto result = analysis::scan_indirect_evidence(file);
    if (!result)
    {
        std::cerr << "error: indirect evidence scan failed or exceeded work limit\n";
        return false;
    }
    const auto slot = [](const analysis::s_table_target& item)
    {
        std::cout << "{\"slot_address\":" << item.slot_address
                  << ",\"slot_file_offset\":" << item.slot_file_offset
                  << ",\"raw\":" << item.raw << ",\"status\":\""
                  << analysis::table_target_status_name(item.status) << '"';
        if (item.target)
        {
            std::cout << ",\"target\":" << *item.target;
        }
        if (item.target_program)
        {
            std::cout << ",\"target_program\":" << *item.target_program
                      << ",\"target_file_offset\":" << *item.target_file_offset
                      << ",\"target_word\":" << *item.target_word
                      << ",\"recognized_selector\":"
                      << (item.target_selector == ee_reference::e_selector_status::recognized ? "true" : "false");
        }
        std::cout << '}';
    };
    std::cout << "{\"kind\":\"ee_indirect_evidence\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"loads\":[";
    bool comma = false;
    for (const auto& load : result->loads)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"start\":" << load.start << ",\"load_pc\":" << load.load_pc
                  << ",\"jump_pc\":" << load.jump_pc << ",\"link\":" << (load.link ? "true" : "false")
                  << ",\"source_program\":" << load.source_program
                  << ",\"source_file_offset\":" << load.source_file_offset
                  << ",\"table_program\":" << load.slot.table_program
                  << ",\"table_program_flags\":" << load.slot.table_program_flags << ",\"slot\":";
        slot(load.slot.entries.front());
        std::cout << '}';
    }
    std::cout << "],\"switches\":[";
    comma = false;
    for (const auto& site : result->switches.sites)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"start\":" << site.start << ",\"jump_pc\":" << site.jump_pc
                  << ",\"fallback\":" << site.fallback << ",\"table_address\":" << site.table.address
                  << ",\"encoding\":\"" << (site.table.relative_base ? "relative" : "absolute") << "\""
                  << ",\"table_program\":" << site.table.table_program
                  << ",\"table_program_flags\":" << site.table.table_program_flags;
        if (site.table.relative_base)
        {
            std::cout << ",\"relative_base\":" << *site.table.relative_base;
        }
        std::cout << ",\"slots\":[";
        bool separator = false;
        for (const auto& item : site.table.entries)
        {
            if (separator)
            {
                std::cout << ',';
            }
            separator = true;
            slot(item);
        }
        std::cout << "]}";
    }
    std::cout << "],\"words_examined\":" << result->words_examined
              << ",\"sections_rejected\":" << result->sections_rejected
              << ",\"switch_words_examined\":" << result->switches.words_examined << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect_indirect_target_audit(const elf::c_file& file)
{
    namespace analysis = ee_reference::analysis;
    const auto indirect = analysis::scan_indirect_evidence(file);
    const auto pointers = analysis::discover_pointer_entries(file, {}, analysis::e_pointer_scan_policy::include_mixed_wax);
    const auto entries = analysis::audit_entry_candidates(file, {}, analysis::e_pointer_scan_policy::include_mixed_wax);
    if (!indirect || !pointers || !entries)
    {
        std::cerr << "error: indirect target source scan failed\n";
        return false;
    }
    const auto result = analysis::audit_indirect_targets(*indirect, *pointers, *entries);
    if (!result)
    {
        std::cerr << "error: indirect target correlation exceeded work limit\n";
        return false;
    }
    std::cout << "{\"kind\":\"ee_indirect_target_audit\",\"interchange_version\":"
              << ee_reference::interchange_version << ",\"records\":[";
    bool comma = false;
    for (const auto& item : result->records)
    {
        if (comma)
        {
            std::cout << ',';
        }
        comma = true;
        std::cout << "{\"address\":" << item.address << ",\"loaded_slots\":" << item.loaded_slots
                  << ",\"switch_slots\":" << item.switch_slots << ",\"relative_slots\":" << item.relative_slots
                  << ",\"raw_pointer_slots\":" << item.raw_pointer_slots
                  << ",\"array_slots\":" << item.array_slots << ",\"family_slots\":" << item.family_slots
                  << ",\"first_word\":" << item.first_word << ",\"recognized_selector\":"
                  << (item.selector == ee_reference::e_selector_status::recognized ? "true" : "false");
        if (item.entry_disposition)
        {
            std::cout << ",\"entry_disposition\":\"" << analysis::entry_disposition_name(*item.entry_disposition) << '"';
        }
        std::cout << '}';
    }
    std::cout << "],\"mapped_slots\":" << result->mapped_slots << ",\"invalid_slots\":" << result->invalid_slots
              << ",\"existing_entries\":" << result->existing_entries << ",\"retained_entries\":" << result->retained_entries
              << ",\"additional_targets\":" << result->additional_targets << "}\n";
    return static_cast<bool>(std::cout);
}

bool inspect(const elf::c_file& file, bool chains)
{
    const auto& header = file.header();
    std::size_t remaining_names = elf::detail::inspection_max_name_bytes;
    elf::c_name_lookup names;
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
        if (const auto* kind = elf::find_elf_value("p_type", p.type))
        {
            std::cout << "  type_name=" << kind->name << '\n';
        }
        if (!metadata(p.type, true, *file.program_bytes(i), remaining_names))
        {
            return false;
        }
    }
    std::size_t remaining = max_entries;
    std::size_t remaining_chain_links = max_entries;
    for (unsigned i = 0; i < header.shnum; ++i)
    {
        const auto s = *file.section(i);
        const auto name = file.section_name_with_lookup(i, names);
        if (!name)
        {
            return report_error(name.error());
        }
        if (!consume_inspection_name(remaining_names, *name))
        {
            return false;
        }
        std::cout << "SH[" << i << "] name=" << quoted(*name)
                  << " type=" << hex32(s.type) << " offset=" << hex32(s.offset)
                  << " addr=" << hex32(s.addr) << " size=" << s.size
                  << " flags=" << hex32(s.flags) << " link=" << s.link
                  << " info=" << s.info << " entsize=" << s.entsize << '\n';
        if (const auto* kind = elf::find_elf_value("sh_type", s.type))
        {
            std::cout << "  type_name=" << kind->name << '\n';
        }
        if (const auto bytes = file.section_bytes(i); bytes && !metadata(s.type, false, *bytes, remaining_names))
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
        if (!elf::detail::consume_inspection_budget(remaining, *count))
        {
            std::cerr << "error: inspection entry limit exceeded\n";
            return false;
        }
        for (std::size_t index = 0; index < *count; ++index)
        {
            if (symbols)
            {
                const auto symbol = file.symbol_with_lookup(i, index, names);
                if (!symbol)
                {
                    return report_error(symbol.error());
                }
                if (!consume_inspection_name(remaining_names, symbol->name))
                {
                    return false;
                }
                std::cout << "  SYM[" << index << "] name=" << quoted(symbol->name)
                          << " value=" << hex32(symbol->value) << " size=" << symbol->size
                          << " info=" << static_cast<unsigned>(symbol->info)
                          << " other=" << static_cast<unsigned>(symbol->other)
                          << " shndx=" << symbol->shndx;
                if (const auto* dvp = elf::find_dvp_symbol_other(symbol->other))
                {
                    std::cout << " historical_dvp_other=" << dvp->name;
                }
                std::cout << '\n';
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
                std::cout << "  REL[" << index << "]"
                          << (sony && relocation->type == elf::sony_addend ? " addend_raw=" : " offset=")
                          << hex32(relocation->offset)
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
                if (chains && sony && relocation->type == elf::sony_mhi16 &&
                    !inspect_chain(file, s, i, index, *relocation, remaining_chain_links))
                {
                    return false;
                }
            }
        }
    }
    return true;
}
}

static int run_cli(int argc, char** argv)
{
    if (argc == 10 && std::string_view(argv[1]) == "--mips-field-json")
    {
        return inspect_mips_field(argv);
    }
    const bool erx_policy = argc == 3 && std::string_view(argv[1]) == "--erx-provider-policy-json";
    const bool local_got = argc == 9 && std::string_view(argv[1]) == "--mips-local-got-json";
    const bool gp_disp = argc == 6 && std::string_view(argv[1]) == "--mips-gp-disp-json";
    const bool extended_halves = argc == 3 && std::string_view(argv[1]) == "--mips-rel-extended-halves-json";
    const bool mips_halves = extended_halves || (argc == 3 && std::string_view(argv[1]) == "--mips-rel-halves-json");
    const bool erx = argc == 5 && std::string_view(argv[1]) == "--erx-ranges-json";
    const bool scan = argc == 3 && std::string_view(argv[1]) == "--irx-libraries";
    const bool chains = argc == 3 && std::string_view(argv[1]) == "--sony-chains";
    const bool dvp = argc == 3 && std::string_view(argv[1]) == "--dvp";
    const bool mdebug = argc == 3 && std::string_view(argv[1]) == "--mdebug";
    const bool entries = argc == 3 && std::string_view(argv[1]) == "--entries-json";
    const bool calls = argc == 3 && std::string_view(argv[1]) == "--calls-json";
    const bool patterns = argc == 3 && std::string_view(argv[1]) == "--entry-patterns-json";
    const bool mixed_pointers = argc == 3 && std::string_view(argv[1]) == "--mixed-pointer-entries-json";
    const bool indirect_target_audit = argc == 3 && std::string_view(argv[1]) == "--indirect-target-audit-json";
    const bool pointer_assignments = argc == 3 && std::string_view(argv[1]) == "--pointer-assignments-json";
    const bool vtable_families = argc == 3 && std::string_view(argv[1]) == "--vtable-families-json";
    const bool vtable_evidence = argc == 3 && std::string_view(argv[1]) == "--vtable-evidence-json";
    const bool object_dispatch = argc == 3 && std::string_view(argv[1]) == "--object-dispatch-json";
    const bool indirect_evidence = argc == 3 && std::string_view(argv[1]) == "--indirect-evidence-json";
    const bool relationships = argc == 3 && std::string_view(argv[1]) == "--entry-relationships-json";
    const bool mixed_audit = argc == 3 && std::string_view(argv[1]) == "--mixed-entry-audit-json";
    const bool pointers = mixed_pointers || (argc == 3 && std::string_view(argv[1]) == "--pointer-entries-json");
    const bool audit = mixed_audit || (argc == 3 && std::string_view(argv[1]) == "--entry-audit-json");
    const bool dvp_vu = argc == 7 && std::string_view(argv[1]) == "--dvp-vu-json";
    const bool dvp_flow = argc == 8 && std::string_view(argv[1]) == "--dvp-flow-json";
    const bool intra_flow = (argc == 4 || argc == 5) && std::string_view(argv[1]) == "--ee-intraprocedural-json";
    const bool ee_flow = intra_flow || ((argc == 4 || argc == 5) && std::string_view(argv[1]) == "--ee-flow-json");
    const bool scan_switches = (argc == 3 || argc == 4) && std::string_view(argv[1]) == "--scan-switches-jsonl";
    const bool indexed_switch = (argc == 4 || argc == 5) && std::string_view(argv[1]) == "--indexed-switch-json";
    const bool jump_table = (argc == 6 || argc == 7) && std::string_view(argv[1]) == "--jump-table-json";
    const bool mdebug_json = argc == 3 && std::string_view(argv[1]) == "--mdebug-jsonl";
    const bool dvp_json = argc == 3 && std::string_view(argv[1]) == "--dvp-jsonl";
    const bool irx_json = argc == 3 && std::string_view(argv[1]) == "--irx-libraries-jsonl";
    const bool chains_json = argc == 3 && std::string_view(argv[1]) == "--sony-chains-jsonl";
    const bool inspection_json = argc == 3 && std::string_view(argv[1]) == "--jsonl";
    const bool eh_frame_json = argc == 3 && std::string_view(argv[1]) == "--eh-frame-json";
    const bool gp_json = argc == 3 && std::string_view(argv[1]) == "--gp-json";
    if (argc != 2 && !eh_frame_json && !erx_policy && !local_got && !gp_disp && !mips_halves && !erx && !scan && !chains && !dvp && !mdebug && !entries && !calls && !patterns && !pointers && !audit && !relationships && !pointer_assignments && !vtable_families && !vtable_evidence && !object_dispatch && !indirect_evidence && !indirect_target_audit && !dvp_vu && !dvp_flow && !ee_flow && !gp_json && !inspection_json && !irx_json && !chains_json && !mdebug_json && !dvp_json && !jump_table && !indexed_switch && !scan_switches)
    {
        std::cerr << "Usage: ee-elf [--mips-rel-halves-json|--mips-rel-extended-halves-json|--jsonl|--mdebug-jsonl|--dvp-jsonl|--irx-libraries-jsonl|--sony-chains-jsonl|--irx-libraries|--sony-chains|--dvp|--mdebug|--entries-json|--calls-json|--entry-patterns-json|--pointer-entries-json|--mixed-pointer-entries-json|--entry-audit-json|--mixed-entry-audit-json|--entry-relationships-json|--pointer-assignments-json|--vtable-families-json|--vtable-evidence-json|--object-dispatch-json|--indirect-evidence-json|--indirect-target-audit-json|--gp-json|--eh-frame-json] FILE\n";
        std::cerr << "       ee-elf --erx-provider-policy-json REQUEST\n"
                  << "       ee-elf --mips-local-got-json FILE REL_SECTION INDEX DEST GP SLOT SLOT_VALUE\n"
                  << "       ee-elf --mips-field-json TYPE RAW S P EA G L local|external|pc16-scaled|pc16-unscaled\n"
                  << "       ee-elf --mips-gp-disp-json FILE SECTION BASE GP\n"
                  << "       ee-elf --dvp-vu-json FILE TABLE RECORD vu0|vu1 BASE\n"
                  << "       ee-elf --dvp-flow-json FILE TABLE RECORD vu0|vu1 BASE ENTRY\n"
                  << "       ee-elf --ee-flow-json FILE ENTRY [GP]\n"
                  << "       ee-elf --ee-intraprocedural-json FILE ENTRY [GP]\n"
                  << "       ee-elf --jump-table-json FILE ADDRESS COUNT absolute|relative [BASE]\n"
                  << "       ee-elf --indexed-switch-json FILE ADDRESS [GP]\n"
                  << "       ee-elf --scan-switches-jsonl FILE [GP]\n"
                  << "       ee-elf --erx-ranges-json FILE section|program INDEX\n";
        return 2;
    }
    std::ifstream stream(argv[eh_frame_json || erx_policy || local_got || gp_disp || mips_halves || erx || scan || chains || dvp || mdebug || entries || calls || patterns || pointers || audit || relationships || pointer_assignments || vtable_families || vtable_evidence || object_dispatch || indirect_evidence || indirect_target_audit || dvp_vu || dvp_flow || ee_flow || gp_json || inspection_json || irx_json || chains_json || mdebug_json || dvp_json || jump_table || indexed_switch || scan_switches ? 2 : 1], std::ios::binary | std::ios::ate);
    if (!stream)
    {
        std::cerr << "error: cannot open file\n";
        return 1;
    }
    const auto end = stream.tellg();
    if (end < std::streampos{0} || static_cast<std::uint64_t>(static_cast<std::streamoff>(end)) > (erx_policy ? 16u * 1024u * 1024u : max_file_bytes))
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
    if (erx_policy)
    {
        if (bytes.empty() || !inspect_erx_policy(bytes))
        {
            std::cerr << "error: invalid ERX provider policy request\n";
            return 1;
        }
        return 0;
    }
    const auto file = elf::c_file::open(bytes);
    if (!file)
    {
        report_error(file.error());
        return 1;
    }
    if (eh_frame_json)
    {
        const auto report = elf::observe_linked_eh_frame(*file);
        if (!report)
        {
            elf::write_linked_eh_frame_diagnostic(std::cerr, report.error());
            return 1;
        }
        return elf::write_linked_eh_frame_json(std::cout, *report) ? 0 : 1;
    }
    if (local_got)
    {
        return inspect_local_got(*file, argv) ? 0 : 1;
    }
    if (gp_disp)
    {
        std::uint32_t section = 0, base = 0, gp = 0;
        if (!parse_number(argv[3], section) || !parse_number(argv[4], base) || !parse_number(argv[5], gp))
        {
            return 2;
        }
        return inspect_gp_disp(*file, section, base, gp) ? 0 : 1;
    }
    if (mips_halves)
    {
        return inspect_mips_halves(*file, extended_halves) ? 0 : 1;
    }
    if (erx)
    {
        const std::string_view scope = argv[3];
        std::uint32_t index = 0;
        if ((scope != "section" && scope != "program") || !parse_number(argv[4], index))
        {
            return 2;
        }
        const auto result = elf::inspect_erx_ranges(*file, scope == "program", index);
        if (!result)
        {
            report_error(result.error());
            return 1;
        }
        elf::write_erx_ranges_json(std::cout, *result, scope == "program", index);
        return std::cout ? 0 : 1;
    }
    if (scan_switches)
    {
        namespace analysis = ee_reference::analysis;
        std::uint32_t gp = 0;
        if (argc == 4 && !parse_number(argv[3], gp))
        {
            return 2;
        }
        const auto result = analysis::scan_indexed_switches(*file,
            argc == 4 ? std::optional<std::uint32_t>{gp} : std::nullopt);
        if (!result)
        {
            std::cerr << "error: switch scan unsupported or work limit exceeded\n";
            return 1;
        }
        for (const auto& site : result->sites)
        {
            analysis::write_jump_table_json(std::cout, site.table, &site);
        }
        std::cout << "{\"kind\":\"ee_switch_scan_summary\",\"interchange_version\":"
            << ee_reference::interchange_version << ",\"sections_examined\":" << result->sections_examined
            << ",\"sections_rejected\":" << result->sections_rejected
            << ",\"words_examined\":" << result->words_examined
            << ",\"sites\":" << result->sites.size() << ",\"entries\":" << result->entries
            << ",\"complete\":true}\n";
        return std::cout ? 0 : 1;
    }
    if (indexed_switch)
    {
        namespace analysis = ee_reference::analysis;
        std::uint32_t address = 0, gp = 0;
        if (!parse_number(argv[3], address) || (argc == 5 && !parse_number(argv[4], gp)))
        {
            return 2;
        }
        const auto result = analysis::inspect_indexed_switch(*file, address,
            argc == 5 ? std::optional<std::uint32_t>{gp} : std::nullopt);
        if (!result)
        {
            std::cerr << "error: indexed guard pattern or mapping not accepted\n";
            return 1;
        }
        const auto relocations = analysis::observe_table_relocations(*file, result->table);
        const auto sections = analysis::observe_table_sections(*file, result->table);
        const auto data = analysis::observe_table_data(*file, result->table);
        analysis::write_jump_table_json(std::cout, result->table, &*result, &relocations, &sections, &data);
        return std::cout ? 0 : 1;
    }
    if (jump_table)
    {
        namespace analysis = ee_reference::analysis;
        std::uint32_t address = 0, count = 0, base = 0;
        const std::string_view encoding = argv[5];
        if (!parse_number(argv[3], address) || !parse_number(argv[4], count) ||
            (encoding != "absolute" && encoding != "relative") ||
            (encoding == "relative" && (argc != 7 || !parse_number(argv[6], base))) ||
            (encoding == "absolute" && argc != 6))
        {
            return 2;
        }
        const auto result = analysis::inspect_jump_table(*file, address, count,
            encoding == "absolute" ? analysis::e_table_encoding::absolute32 : analysis::e_table_encoding::signed_relative32,
            argc == 7 ? std::optional<std::uint32_t>{base} : std::nullopt);
        if (!result)
        {
            std::cerr << "error: jump table inspection failed";
            if (result.error().mapping_error)
            {
                std::cerr << ": " << analysis::table_mapping_error_name(*result.error().mapping_error);
            }
            std::cerr << '\n';
            return 1;
        }
        const auto relocations = analysis::observe_table_relocations(*file, *result);
        const auto sections = analysis::observe_table_sections(*file, *result);
        const auto data = analysis::observe_table_data(*file, *result);
        analysis::write_jump_table_json(std::cout, *result, nullptr, &relocations, &sections, &data);
        return std::cout ? 0 : 1;
    }
    if (mdebug_json)
    {
        return inspect_mdebug(*file, bytes, true) ? 0 : 1;
    }
    if (dvp_json)
    {
        return inspect_dvp(*file, true) ? 0 : 1;
    }
    if (irx_json)
    {
        return scan_irx(*file, true) ? 0 : 1;
    }
    if (chains_json)
    {
        return inspect_chains_json(*file) ? 0 : 1;
    }
    if (inspection_json)
    {
        const auto result = elf::write_elf_inspection_jsonl(std::cout, *file);
        if (!result)
        {
            if (result.error().parser_error)
            {
                report_error(*result.error().parser_error);
            }
            else
            {
                switch (result.error().code)
                {
                case elf::e_inspection_json_error::entry_limit:
                    std::cerr << "error: inspection entry limit exceeded\n";
                    break;
                case elf::e_inspection_json_error::name_limit:
                    std::cerr << "error: inspection name budget exceeded\n";
                    break;
                default:
                    std::cerr << "error: JSON output failed\n";
                    break;
                }
            }
            return 1;
        }
        return 0;
    }
    if (gp_json)
    {
        return inspect_gp_json(*file) ? 0 : 1;
    }
    if (ee_flow)
    {
        std::uint32_t entry = 0, gp = 0;
        if (!parse_number(argv[3], entry) || (argc == 5 && !parse_number(argv[4], gp)))
        {
            return 2;
        }
        return inspect_ee_flow_json(*file, entry,
            argc == 5 ? std::optional<std::uint32_t>{gp} : std::nullopt, intra_flow) ? 0 : 1;
    }
    if (dvp_vu || dvp_flow)
    {
        std::uint32_t table = 0, index = 0, base = 0, entry = 0;
        const std::string_view unit = argv[5];
        if (!parse_number(argv[3], table) || !parse_number(argv[4], index) ||
            (unit != "vu0" && unit != "vu1") || !parse_number(argv[6], base) ||
            (dvp_flow && !parse_number(argv[7], entry)))
        {
            std::cerr << "error: invalid DVP selection or VU byte address\n";
            return 2;
        }
        return inspect_dvp_vu(*file, table, index,
            unit == "vu0" ? ee_reference::e_vu_unit::vu0 : ee_reference::e_vu_unit::vu1,
            base, dvp_flow ? std::optional<std::uint32_t>{entry} : std::nullopt) ? 0 : 1;
    }
    if (indirect_target_audit)
    {
        return inspect_indirect_target_audit(*file) ? 0 : 1;
    }
    if (pointer_assignments)
    {
        return inspect_pointer_assignments(*file) ? 0 : 1;
    }
    if (vtable_families)
    {
        return inspect_vtable_families(*file) ? 0 : 1;
    }
    if (vtable_evidence)
    {
        return inspect_vtable_evidence(*file) ? 0 : 1;
    }
    if (object_dispatch)
    {
        return inspect_object_dispatch(*file) ? 0 : 1;
    }
    if (indirect_evidence)
    {
        return inspect_indirect_evidence(*file) ? 0 : 1;
    }
    if (relationships)
    {
        return inspect_entry_relationships(*file) ? 0 : 1;
    }
    if (audit)
    {
        return inspect_entry_audit(*file, mixed_audit) ? 0 : 1;
    }
    if (pointers)
    {
        return inspect_pointer_entries(*file, mixed_pointers) ? 0 : 1;
    }
    if (entries || calls || patterns)
    {
        return inspect_entries(*file, calls, patterns) ? 0 : 1;
    }
    return inspect(*file, chains) && (!scan || scan_irx(*file)) && (!dvp || inspect_dvp(*file)) && (!mdebug || inspect_mdebug(*file, bytes)) ? 0 : 1;
}

int main(int argc, char** argv)
{
    return ee_reference::cli::complete_stdout(run_cli(argc, argv));
}
