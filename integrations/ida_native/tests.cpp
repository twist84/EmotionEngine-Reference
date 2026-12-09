#include "function_preview.hpp"
#include "indirect_browser.hpp"
#include "instruction_browser.hpp"
#include "reference_browser.hpp"
#include "comparison_browser.hpp"
#include "action_dialog.hpp"
#include "boundary_browser.hpp"
#include "replacement_planner.hpp"
#include "chunk_inventory.hpp"
#include "owner_metadata.hpp"
#include "reconstruction_snapshot.hpp"
#include "reconstruction_review.hpp"
#include "reconstruction_application.hpp"
#include "reconstruction_preservation.hpp"
#include "overlap_browser.hpp"
#include "overlap_shape.hpp"
#include "chunk_partition.hpp"
#include "chunk_review.hpp"
#include "chunk_evidence.hpp"
#include "data_gap_evidence.hpp"
#include "data_gap_snapshot.hpp"
#include "data_gap_preservation.hpp"
#include "frame_inventory.hpp"
#include "frame_review.hpp"
#include "stack_observation.hpp"
#include "multichunk_plan.hpp"
#include "multichunk_application.hpp"
#include "analysis_trace.hpp"

#include <array>
#include <iostream>

namespace
{
void put(std::span<std::uint8_t> data, std::size_t offset, std::uint32_t value, unsigned width = 4)
{
    for (unsigned i = 0; i < width; ++i)
    {
        data[offset + i] = static_cast<std::uint8_t>(value >> (i * 8u));
    }
}

std::array<std::uint8_t, 320> fixture()
{
    std::array<std::uint8_t, 320> data{};
    data[0] = 0x7f; data[1] = 'E'; data[2] = 'L'; data[3] = 'F';
    data[4] = 1; data[5] = 1; data[6] = 1;
    put(data, 16, 2, 2); put(data, 18, 8, 2); put(data, 20, 1);
    put(data, 24, 0x1000); put(data, 28, 52); put(data, 32, 84);
    put(data, 36, 0x00920000); put(data, 40, 52, 2);
    put(data, 42, 32, 2); put(data, 44, 1, 2);
    put(data, 46, 40, 2); put(data, 48, 2, 2);
    put(data, 52, 1); put(data, 56, 256); put(data, 60, 0x1000);
    put(data, 68, 16); put(data, 72, 16); put(data, 76, 5); put(data, 80, 4);
    put(data, 128, 1); put(data, 132, 6); put(data, 136, 0x1000);
    put(data, 140, 256); put(data, 144, 16);
    put(data, 256, 0x0c000402); // JAL 0x1008
    put(data, 264, 0x03e00008); // JR RA
    return data;
}
}

int main()
{
    using trace_event = ee_ida::e_analysis_event;
    ee_ida::c_analysis_trace trace, independent_trace;
    trace.record(trace_event::attached);
    trace.record(trace_event::new_file);
    for (std::size_t i = 0; i < ee_ida::c_analysis_trace::capacity; ++i)
    {
        trace.record(trace_event::may_be_func);
    }
    trace.record(trace_event::auto_empty_finally);
    trace.record(trace_event::count);
    if (trace.size() != ee_ida::c_analysis_trace::capacity || trace.omitted() != 3 ||
        trace.events()[0] != trace_event::attached || trace.events()[1] != trace_event::new_file ||
        trace.counts()[static_cast<std::size_t>(trace_event::may_be_func)] != ee_ida::c_analysis_trace::capacity ||
        trace.counts()[static_cast<std::size_t>(trace_event::auto_empty_finally)] != 1 ||
        independent_trace.size() != 0 || independent_trace.omitted() != 0)
    {
        return 159;
    }
    const auto bytes = fixture();
    const auto scan = ee_ida::scan(bytes);
    if (!scan || scan->rows.empty() || scan->retained == 0 ||
        scan->rows.front().evidence.address != 0x1000 ||
        scan->rows.front().evidence.first_word != 0x0c000402 ||
        scan->rows.front().instruction.empty())
    {
        return 1;
    }
    if (ee_ida::scan(std::span<const std::uint8_t>{}) ||
        ee_ida::scan(std::span<const std::uint8_t>(bytes).first(10)))
    {
        return 2;
    }
    const auto& row = scan->rows.front();
    const auto to_ea = [](std::uint64_t offset) -> std::optional<std::uint64_t>
    {
        return offset + 0x8000;
    };
    const auto to_offset = [](std::uint64_t ea) -> std::optional<std::uint64_t>
    {
        return ea - 0x8000;
    };
    const auto read = [&](std::uint64_t ea) -> std::optional<std::uint8_t>
    {
        if (ea < 0x8000 || ea - 0x8000 >= bytes.size())
        {
            return std::nullopt;
        }
        return bytes[static_cast<std::size_t>(ea - 0x8000)];
    };
    if (ee_ida::mapped_word(row, to_ea, to_offset, read) != 0x8100)
    {
        return 3;
    }
    const auto patched = [&](std::uint64_t ea) -> std::optional<std::uint8_t>
    {
        return ea == 0x8101 ? std::optional<std::uint8_t>(0xff) : read(ea);
    };
    const auto unloaded = [&](std::uint64_t ea) -> std::optional<std::uint8_t>
    {
        return ea == 0x8102 ? std::nullopt : read(ea);
    };
    const auto alias = [](std::uint64_t ea) -> std::optional<std::uint64_t>
    {
        return ea - 0x8000 + 4;
    };
    if (ee_ida::mapped_word(row, to_ea, to_offset, patched) ||
        ee_ida::mapped_word(row, to_ea, to_offset, unloaded) ||
        ee_ida::mapped_word(row, to_ea, alias, read))
    {
        return 4;
    }
    auto missing = row;
    missing.evidence.file_offset.reset();
    if (ee_ida::mapped_word(missing, to_ea, to_offset, read))
    {
        return 5;
    }
    std::cout << "Native entry audit and mapped-word refusal controls passed\n";
    const auto hex_digest = [](std::span<const std::uint8_t> data)
    {
        constexpr char digits[] = "0123456789abcdef";
        std::string result;
        for (const auto byte : ee_ida::sha256(data))
        {
            result += digits[byte >> 4];
            result += digits[byte & 15];
        }
        return result;
    };
    const std::array<std::uint8_t, 3> abc{'a', 'b', 'c'};
    const std::array<std::uint8_t, 56> zeros{};
    std::vector<std::uint8_t> million(1000000, 'a');
    if (hex_digest({}) != "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855" ||
        hex_digest(abc) != "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" ||
        hex_digest(zeros) != "d4817aa5497628e7c77e6b606107042bbba3130888c5f47a375e6179be789fbb" ||
        hex_digest(million) != "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0")
    {
        return 6;
    }
    const auto digest = ee_ida::sha256(bytes);
    auto changed = bytes;
    changed.back() ^= 1u;
    using ee_ida::e_identity;
    if (ee_ida::verify_identity(bytes, bytes.size(), digest) != e_identity::match ||
        ee_ida::verify_identity(changed, bytes.size(), digest) != e_identity::digest_mismatch ||
        ee_ida::verify_identity(bytes, bytes.size() - 1, digest) != e_identity::size_mismatch ||
        ee_ida::verify_identity(bytes, bytes.size(), std::nullopt) != e_identity::unavailable ||
        ee_ida::verify_identity(bytes, bytes.size(), ee_ida::t_digest{}) != e_identity::unavailable)
    {
        return 7;
    }
    using ee_ida::e_database_item;
    using ee_ida::e_database_relation;
    if (ee_ida::observe_database(0x8100, 0x8100, 0x8100, e_database_item::code).relation !=
            e_database_relation::existing_entry ||
        ee_ida::observe_database(0x8100, 0x8000, 0x8100, e_database_item::code).relation !=
            e_database_relation::within_function ||
        ee_ida::observe_database(0x8100, std::nullopt, 0x8100, e_database_item::tail).relation !=
            e_database_relation::chunk_only ||
        ee_ida::observe_database(0x8100, std::nullopt, std::nullopt, e_database_item::data).relation !=
            e_database_relation::unowned ||
        ee_ida::observe_database(std::nullopt, 0x8000, 0x8100, e_database_item::code).relation !=
            e_database_relation::unmapped)
    {
        return 8;
    }
    std::cout << "SHA-256 known-answer, ELF identity and database relationship controls passed\n";
    const auto file = ee_ida::ee::elf::c_file::open(bytes);
    if (!file)
    {
        return 9;
    }
    const auto flow = ee_ida::inspect_candidate(*file, 0x1000, *scan, true);
    if (!flow || flow->ordinary != 2 || flow->delays != 2 || flow->rows.size() != 4 ||
        !flow->relationship || flow->relationship_error ||
        flow->relationship->ordinary != 2 || flow->relationship->delays != 2 ||
        flow->rows.front().edges.find("call target") == std::string::npos ||
        flow->rows.front().edges.find("[not walked]") == std::string::npos ||
        flow->rows.front().edges.find("possible return") == std::string::npos ||
        !flow->rows[1].accepted_delay || flow->rows[1].parent != 0x1000 ||
        flow->rows[1].candidate.evidence.file_offset != 260)
    {
        return 10;
    }
    const auto limited = ee_ida::inspect_candidate(*file, 0x1000, *scan, false, 1);
    const auto budget = ee_ida::inspect_candidate(*file, 0x1000, *scan, false, 256, 1);
    if (limited || limited.error() != ee_ida::analysis::e_ee_flow_error::node_limit ||
        budget || budget.error() != ee_ida::analysis::e_ee_flow_error::mapping_limit ||
        ee_ida::inspect_candidate(*file, 0x1010, *scan, false))
    {
        return 11;
    }
    auto thunk_bytes = bytes;
    put(thunk_bytes, 256, 0x08000402); // J 0x1008
    const auto thunk_file = ee_ida::ee::elf::c_file::open(thunk_bytes);
    const auto thunk_scan = ee_ida::scan(thunk_bytes);
    if (!thunk_file || !thunk_scan)
    {
        return 12;
    }
    const auto thunk = ee_ida::inspect_candidate(*thunk_file, 0x1000, *thunk_scan, true);
    if (!thunk || !thunk->relationship || thunk->relationship->thunk_transfer != 0x1000 ||
        thunk->relationship->thunk_target != 0x1008 || thunk->relationship->thunk_indirect)
    {
        return 13;
    }
    auto complex_bytes = bytes;
    put(complex_bytes, 260, 0x08000402);
    const auto complex_file = ee_ida::ee::elf::c_file::open(complex_bytes);
    if (!complex_file)
    {
        return 14;
    }
    const auto complex = ee_ida::inspect_candidate(*complex_file, 0x1000, *scan, false);
    if (!complex || complex->rows.size() != 2 || complex->delays != 0 ||
        complex->rows[1].accepted_delay || complex->rows[1].membership != "delay observation")
    {
        return 15;
    }
    std::cout << "Bounded flow, call/return, delay, thunk and refusal controls passed\n";
    // A separate simple body, with one ELF-entry seed and an exact return.
    auto simple_bytes = bytes;
    put(simple_bytes, 256, 0x27bdfff0);
    put(simple_bytes, 260, 0x27bd0010);
    const auto simple_file = ee_ida::ee::elf::c_file::open(simple_bytes);
    const auto simple_scan = ee_ida::scan(simple_bytes);
    if (!simple_file || !simple_scan || simple_scan->rows.empty())
    {
        return 16;
    }
    // Use a deliberately single-entry audit fixture for the positive policy
    // test. The real scanner can also find an interior leaf and refuse it.
    ee_ida::s_scan one{};
    one.rows.push_back(simple_scan->rows.front());
    const auto simple = ee_ida::inspect_candidate(*simple_file, 0x1000, one, true);
    if (!simple)
    {
        return 17;
    }
    const auto plan = ee_ida::preview_function(one.rows.front(), one, *simple);
    if (!plan || plan->entry != 0x1000 || plan->end != 0x1010 || plan->words.size() != 4)
    {
        return 18;
    }
    const auto observe = [](const ee_ida::s_candidate& word)
    {
        return ee_ida::s_word_state{std::uint64_t{word.evidence.address} + 0x8000, false, true, 0x9000};
    };
    const auto range = ee_ida::verify_preview(*plan, observe);
    if (!range || range->begin != 0x9000 || range->end != 0x9010)
    {
        return 19;
    }
    const auto occupied = [&](const ee_ida::s_candidate& word)
    {
        auto state = observe(word);
        state.occupied = word.evidence.address == 0x1004;
        return state;
    };
    const auto data_item = [&](const ee_ida::s_candidate& word)
    {
        auto state = observe(word);
        state.code_word = word.evidence.address != 0x100c;
        return state;
    };
    const auto changed_word = [&](const ee_ida::s_candidate& word)
    {
        auto state = observe(word);
        if (word.evidence.address == 0x1008)
        {
            state.ea.reset();
        }
        return state;
    };
    const auto split_segment = [&](const ee_ida::s_candidate& word)
    {
        auto state = observe(word);
        if (word.evidence.address == 0x100c)
        {
            state.executable_segment = 0x900c;
        }
        return state;
    };
    using ee_ida::e_preview_error;
    const auto occupied_result = ee_ida::verify_preview(*plan, occupied);
    const auto data_result = ee_ida::verify_preview(*plan, data_item);
    const auto changed_result = ee_ida::verify_preview(*plan, changed_word);
    const auto split_result = ee_ida::verify_preview(*plan, split_segment);
    if (occupied_result || occupied_result.error() != e_preview_error::existing_function_or_chunk ||
        data_result || data_result.error() != e_preview_error::not_code ||
        changed_result || changed_result.error() != e_preview_error::unmapped_or_changed ||
        split_result || split_result.error() != e_preview_error::different_segment)
    {
        return 20;
    }
    auto shared_report = *simple;
    shared_report.relationship->shared_ordinary = 1;
    auto incomplete_report = *simple;
    incomplete_report.rows.front().boundary_kind = ee_ida::analysis::e_ee_boundary::stop;
    auto no_relationship = *simple;
    no_relationship.relationship.reset();
    auto omitted_relationship = *simple;
    omitted_relationship.relationship_unobserved = 1;
    const auto omitted_refusal = ee_ida::preview_function(one.rows.front(), one, omitted_relationship);
    if (omitted_refusal || omitted_refusal.error() != ee_ida::e_preview_error::relationship_unavailable)
    {
        return 41;
    }
    auto another_entry = one;
    auto interior = one.rows.front();
    interior.evidence.address = 0x1004;
    another_entry.rows.push_back(interior);
    const auto shared_refusal = ee_ida::preview_function(one.rows.front(), one, shared_report);
    const auto incomplete_refusal = ee_ida::preview_function(one.rows.front(), one, incomplete_report);
    const auto no_relationship_refusal = ee_ida::preview_function(one.rows.front(), one, no_relationship);
    const auto interior_refusal = ee_ida::preview_function(one.rows.front(), another_entry, *simple);
    if (shared_refusal || shared_refusal.error() != e_preview_error::shared_or_thunk ||
        incomplete_refusal || incomplete_refusal.error() != e_preview_error::incomplete_flow ||
        no_relationship_refusal || no_relationship_refusal.error() != e_preview_error::relationship_unavailable ||
        interior_refusal || interior_refusal.error() != e_preview_error::other_entry)
    {
        return 21;
    }
    std::cout << "Selective function preview and database refusal controls passed\n";
    auto indirect_bytes = bytes;
    put(indirect_bytes, 68, 32);
    put(indirect_bytes, 72, 32);
    put(indirect_bytes, 132, 7); // WAX
    put(indirect_bytes, 144, 32);
    put(indirect_bytes, 256, 0x3c080000); // LUI T0,0
    put(indirect_bytes, 260, 0x8d081018); // LW T0,0x1018(T0)
    put(indirect_bytes, 264, 0x01000008); // JR T0
    put(indirect_bytes, 268, 0);
    put(indirect_bytes, 272, 0x03e00008);
    put(indirect_bytes, 276, 0);
    put(indirect_bytes, 280, 0x1010);
    put(indirect_bytes, 284, 0xffffffff);
    const auto indirect_file = ee_ida::ee::elf::c_file::open(indirect_bytes);
    const auto indirect_scan = ee_ida::scan(indirect_bytes);
    if (!indirect_file || !indirect_scan)
    {
        return 22;
    }
    const auto indirect = ee_ida::inspect_indirect(*indirect_file, *indirect_scan);
    if (!indirect || indirect->linked_loads != 1 || indirect->rows.size() != 1 ||
        indirect->targets.mapped_slots != 1 || indirect->targets.invalid_slots != 0)
    {
        return 23;
    }
    const auto& slot = indirect->rows.front();
    if (slot.jump_pc != 0x1008 || slot.slot.slot_address != 0x1018 ||
        slot.slot.raw != 0x1010 || slot.slot_word.evidence.file_offset != 280 ||
        slot.target_word.evidence.file_offset != 272 || !slot.target_index ||
        indirect->targets.records.at(*slot.target_index).loaded_slots != 1 ||
        indirect->targets.records.at(*slot.target_index).raw_pointer_slots != 1)
    {
        return 24;
    }
    ee_ida::analysis::s_indirect_evidence projected{};
    const auto absolute = ee_ida::analysis::inspect_jump_table(*indirect_file, 0x1018, 2,
        ee_ida::analysis::e_table_encoding::absolute32);
    const auto relative = ee_ida::analysis::inspect_jump_table(*indirect_file, 0x101c, 1,
        ee_ida::analysis::e_table_encoding::signed_relative32, 0x1011);
    if (!absolute || !relative)
    {
        return 25;
    }
    projected.switches.sites.push_back({0x1000, 0x1010, 0x1008, 256, 0, {}, {}, *absolute});
    projected.switches.sites.push_back({0x1000, 0x1010, 0x1008, 256, 0, {}, {}, *relative});
    const auto mixed = ee_ida::project_indirect(*indirect_file, projected, {}, *indirect_scan);
    if (!mixed || mixed->absolute_switches != 1 || mixed->relative_switches != 1 ||
        mixed->rows.size() != 3 || mixed->targets.mapped_slots != 2 ||
        mixed->targets.invalid_slots != 1 || mixed->rows[1].slot.raw != 0xffffffff ||
        mixed->rows[1].target_index || mixed->rows[1].target_word.evidence.file_offset ||
        mixed->rows[2].slot.target != 0x1010 || mixed->rows[2].slot.displacement != -1 ||
        mixed->rows[2].relative_base != 0x1011 || mixed->targets.records.size() != 1 ||
        mixed->targets.records.front().relative_slots != 1 ||
        ee_ida::project_indirect(*indirect_file, projected, {}, *indirect_scan, 2))
    {
        return 26;
    }
    std::cout << "Linked indirect scan, absolute/relative slot projection and refusal controls passed\n";
    std::array<std::uint8_t, 16> instruction_bytes{};
    put(instruction_bytes, 0, 0x4a000000); // COP2 macro
    put(instruction_bytes, 4, 0x00210008); // JR with outside-support bits
    put(instruction_bytes, 8, 0xffffffff);
    put(instruction_bytes, 12, 0x80000000); // I bit: lower is literal
    const auto instruction_read = [&](std::uint64_t ea) -> std::optional<std::uint8_t>
    {
        if (ea < 0x2000 || ea - 0x2000 >= instruction_bytes.size())
        {
            return {};
        }
        return instruction_bytes[static_cast<std::size_t>(ea - 0x2000)];
    };
    using ee_ida::e_instruction_mode;
    using ee_ida::e_instruction_error;
    const auto scalar = ee_ida::inspect_instructions(e_instruction_mode::ee, 0x2000, 2, 0x1000, instruction_read);
    if (!scalar || scalar->rows.size() != 2 ||
        scalar->rows[0].disassembly.decoded.instruction == nullptr ||
        scalar->rows[0].disassembly.decoded.instruction->domain != ee_ida::ee::e_domain::cop2_macro ||
        scalar->rows[1].disassembly.decoded.status != ee_ida::ee::e_selector_status::outside_observed_support ||
        scalar->rows[1].pc != 0x1004 ||
        ee_ida::instruction_operands_text(scalar->rows[0].disassembly.decoded).empty())
    {
        return 27;
    }
    const auto vu = ee_ida::inspect_instructions(e_instruction_mode::vu0, 0x2008, 1, 0xff8, instruction_read);
    if (!vu || vu->rows.size() != 2 || vu->rows[0].ea != 0x200c ||
        vu->rows[1].ea != 0x2008 || vu->rows[1].pc != 0xff8 ||
        vu->rows[1].pair_controls != 16 ||
        vu->rows[1].disassembly.decoded.status != ee_ida::ee::e_selector_status::literal ||
        !ee_ida::instruction_snapshot_matches(vu->rows[1], instruction_read))
    {
        return 28;
    }
    const auto vu1 = ee_ida::inspect_instructions(e_instruction_mode::vu1, 0x2008, 1, 0x3ff8, instruction_read);
    const auto out_of_range = ee_ida::inspect_instructions(e_instruction_mode::vu0, 0x2008, 1, 0x1000, instruction_read);
    const auto truncated = ee_ida::inspect_instructions(e_instruction_mode::vu1, 0x200c, 1, 0, instruction_read);
    const auto overflow = ee_ida::inspect_instructions(e_instruction_mode::ee, 0x2000, 2, 0xfffffffcu, instruction_read);
    const auto over_budget = ee_ida::inspect_instructions(e_instruction_mode::ee, 0x2000, 4097, 0, instruction_read);
    if (!vu1 || out_of_range || out_of_range.error() != e_instruction_error::invalid_pc ||
        truncated || truncated.error() != e_instruction_error::unavailable_byte ||
        overflow || overflow.error() != e_instruction_error::invalid_pc ||
        over_budget || over_budget.error() != e_instruction_error::work_limit)
    {
        return 29;
    }
    instruction_bytes[15] = 0;
    if (ee_ida::instruction_snapshot_matches(vu->rows[1], instruction_read))
    {
        return 30;
    }
    std::cout << "EE/COP2 and VU instruction inspection, literal, extent and snapshot controls passed\n";
    const auto hardware = ee_ida::hardware_reference();
    const auto find_row = [](const auto& rows, std::string_view category, std::string_view name)
    {
        return std::find_if(rows.begin(), rows.end(), [&](const auto& row)
        {
            return row.category == category && row.name == name;
        });
    };
    const auto mmio = find_row(hardware, "EE MMIO", "D_STAT");
    const auto primary = find_row(hardware, "EE MMIO", "dmac.STAT");
    const auto layout = find_row(hardware, "Field layout", "dmac_tag");
    if (mmio == hardware.end() || mmio->location != "0x1000e010" ||
        primary == hardware.end() || primary->evidence.find("primary EE-HW") == std::string::npos ||
        layout == hardware.end() || !layout->layout || layout->layout->width != 128)
    {
        return 31;
    }
    const auto raw_layout = ee_ida::read_layout_value(*layout->layout, 0x2000, instruction_read);
    const auto missing_layout = ee_ida::read_layout_value(*layout->layout, 0x2004, instruction_read);
    if (!raw_layout || missing_layout ||
        raw_layout->low != 0x002100084a000000ULL || raw_layout->high != 0xffffffffULL)
    {
        return 32;
    }
    const auto fields = ee_ida::field_reference(*layout->layout, raw_layout);
    if (fields.size() != ee_ida::ee::register_fields(*layout->layout).size() ||
        fields.empty() || fields.front().details == "not supplied / unavailable")
    {
        return 33;
    }
    const auto abi = ee_ida::abi_reference();
    const auto pointer = find_row(abi, "Ghidra EE", "pointer");
    const auto eabi64 = find_row(abi, "Generic EABI64", "pointer");
    const auto dbx = find_row(abi, "CCC DBX", "38");
    const auto unsupported_dbx = find_row(abi, "CCC DBX", "32");
    if (pointer == abi.end() || pointer->location != "4 bytes" ||
        eabi64 == abi.end() || eabi64->location != "8 bytes" ||
        dbx == abi.end() || dbx->location != "f0" ||
        unsupported_dbx == abi.end() || unsupported_dbx->location != "unsupported")
    {
        return 34;
    }
    std::cout << "Hardware evidence, field decoding and scoped ABI/DBX controls passed\n";
    const auto inventory = ee_ida::comparison_inventory(*file, *scan);
    if (!inventory || inventory->eligible == 0 ||
        ee_ida::comparison_inventory(*file, *scan, 0) ||
        ee_ida::comparison_inventory(*file, *scan, 16000000, 0))
    {
        return 35;
    }
    ee_ida::s_comparison_inventory left{}, right{};
    left.groups[{1, 2, 3}].push_back({0x1000, {1, 2, 3, 4}, false, true});
    right.groups[{1, 2, 3}].push_back({0x2000, {1, 2, 3, 4}, false, true});
    auto matches = ee_ida::compare_inventories(left, right);
    if (matches.matches.size() != 1 || !matches.matches.front().exact ||
        !matches.matches.front().rename_candidate)
    {
        return 36;
    }
    right.groups.begin()->second.front().raw[0] = 5;
    matches = ee_ida::compare_inventories(left, right);
    if (matches.matches.size() != 1 || matches.matches.front().exact ||
        matches.matches.front().rename_candidate)
    {
        return 37;
    }
    right.groups.begin()->second.push_back({0x3000, {1, 2, 3, 4}, false, true});
    matches = ee_ida::compare_inventories(left, right);
    if (!matches.matches.empty() || matches.ambiguous_groups != 1)
    {
        return 38;
    }
    ee_ida::s_donor_names donor_symbols{};
    donor_symbols.by_entry[0x2000].insert("donor_name");
    donor_symbols.by_name["donor_name"].insert(0x2000);
    if (ee_ida::unique_donor_name(donor_symbols, 0x2000) != "donor_name" ||
        ee_ida::simple_symbol("bad name") || ee_ida::simple_symbol("1bad") ||
        !ee_ida::simple_symbol("_valid_23"))
    {
        return 39;
    }
    donor_symbols.by_name["donor_name"].insert(0x3000);
    if (ee_ida::unique_donor_name(donor_symbols, 0x2000))
    {
        return 40;
    }
    std::cout << "Cross-build walk serialization, one-to-one matching and name refusal controls passed\n";
    for (const auto& dialog : ee_ida::action_dialogs)
    {
        const auto form = ee_ida::action_form(dialog);
        if (form.find(std::string(dialog.title) + "\n\n\n") == std::string::npos ||
            form.find(dialog.prompt) == std::string::npos ||
            form.find("<" + std::string(dialog.first) + ":R>\n<" +
                std::string(dialog.second) + ":R>>\n") == std::string::npos ||
            form.find("BUTTON YES") != std::string::npos ||
            form.find("BUTTON NO") != std::string::npos ||
            (form.find("BUTTON CANCEL* Cancel") != std::string::npos) != dialog.cancel_default)
        {
            return 42;
        }
    }
    using ee_ida::e_action_result;
    if (ee_ida::action_result(1, 0) != e_action_result::first ||
        ee_ida::action_result(1, 1) != e_action_result::second ||
        ee_ida::action_result(1, 2) != e_action_result::cancelled ||
        ee_ida::action_result(0, 0) != e_action_result::cancelled ||
        ee_ida::action_result(-1, 1) != e_action_result::cancelled)
    {
        return 43;
    }
    std::cout << "All action forms preserve full labels and cancellation semantics\n";
    ee_ida::s_scan boundary_scan{};
    for (unsigned i = 0; i < 7; ++i)
    {
        auto candidate = scan->rows.front();
        candidate.evidence.address = 0x1000u + i * 4u;
        candidate.evidence.disposition = ee_ida::analysis::e_entry_disposition::retain_candidate;
        candidate.evidence.elf_entries = i == 1 ? 1u : 0u;
        candidate.evidence.symbols = 0;
        candidate.evidence.calls = 0;
        candidate.evidence.frames = 0;
        boundary_scan.rows.push_back(candidate);
    }
    const auto fake_observe = [](const ee_ida::s_candidate& candidate)
    {
        using ee_ida::e_database_item;
        const auto pc = candidate.evidence.address;
        const auto ea = std::uint64_t{pc} + 0x8000;
        if (pc == 0x1018)
        {
            return ee_ida::s_database_observation{};
        }
        if (pc == 0x1014)
        {
            return ee_ida::observe_database(ea, {}, 0x9014, e_database_item::data);
        }
        if (pc == 0x1010)
        {
            return ee_ida::observe_database(ea, {}, {}, e_database_item::unknown);
        }
        const std::uint64_t owner = pc == 0x100c ? 0x8f00 : 0x9000;
        return ee_ida::observe_database(ea, owner, owner, e_database_item::code);
    };
    const auto inventory_result = ee_ida::inspect_boundaries(boundary_scan, fake_observe);
    if (!inventory_result || inventory_result->retained != 7 ||
        inventory_result->owned != 4 || inventory_result->interior != 3 ||
        inventory_result->unverified != 1 || inventory_result->chunk_only != 1 ||
        inventory_result->unowned != 1 || inventory_result->groups.size() != 2 ||
        inventory_result->groups.front().owner != 0x9000 ||
        inventory_result->groups.front().entry != 1 ||
        inventory_result->groups.front().interior != 2 ||
        inventory_result->groups.front().corroborated_interior != 1 ||
        ee_ida::inspect_boundaries(boundary_scan, fake_observe, 6))
    {
        return 44;
    }
    ee_ida::s_flow_report ownership_flow{};
    for (const auto& candidate : boundary_scan.rows)
    {
        ee_ida::s_flow_row member{};
        member.candidate = candidate;
        ownership_flow.rows.push_back(member);
    }
    ownership_flow.rows.push_back(ownership_flow.rows.front());
    auto rejected = ownership_flow.rows.front();
    rejected.parent = 0x1000;
    rejected.accepted_delay = false;
    ownership_flow.rows.push_back(rejected);
    const auto ownership = ee_ida::inspect_walk_ownership(ownership_flow, 0x9000, fake_observe);
    if (ownership.same_owner != 3 || ownership.other_owner != 1 ||
        ownership.unowned != 1 || ownership.chunk_only != 1 ||
        ownership.unverified != 1 || ownership.non_code != 2 ||
        ownership.delay_observations != 1)
    {
        return 45;
    }
    std::cout << "Boundary grouping, rebased ownership, deduplication and limit controls passed\n";
    const auto plan_walk = [&](std::uint32_t pc)
        -> std::expected<ee_ida::s_flow_report, ee_ida::analysis::e_ee_flow_error>
    {
        ee_ida::s_flow_report report{};
        for (const auto& candidate : boundary_scan.rows)
        {
            if (candidate.evidence.address < pc || candidate.evidence.address > 0x1008)
            {
                continue;
            }
            ee_ida::s_flow_row member{};
            member.candidate = candidate;
            member.candidate.evidence.first_word = 0u;
            member.candidate.evidence.file_offset = 0u;
            member.boundary_kind = ee_ida::analysis::e_ee_boundary::linear;
            report.rows.push_back(member);
        }
        return report;
    };
    const auto& plan_group = inventory_result->groups.front();
    const auto replacement_plan = ee_ida::plan_replacements(boundary_scan, plan_group,
        {0x9000, 0x9010}, plan_walk, fake_observe);
    if (!replacement_plan || replacement_plan->candidates.size() != 3 || replacement_plan->observed_rows != 6 ||
        replacement_plan->covered_bytes != 12 || replacement_plan->code_bytes != 12 ||
        replacement_plan->uncovered_bytes != 4 || replacement_plan->overlapping_words != 2 ||
        replacement_plan->candidates.front().linked_ranges != std::vector<ee_ida::s_idb_range>{{0x1000, 0x100c}} ||
        replacement_plan->candidates.front().overlap != 2 ||
        ee_ida::provisional_contiguous(replacement_plan->candidates.front()) ||
        ee_ida::plan_replacements(boundary_scan, plan_group,
            {0x9000, 0x9010}, plan_walk, fake_observe, 2) ||
        ee_ida::plan_replacements(boundary_scan, plan_group,
            {0x9000, 0x9010}, plan_walk, fake_observe, 3, 5))
    {
        return 46;
    }
    if (replacement_plan->candidates.front().mapped_ranges !=
            std::vector<ee_ida::s_idb_range>{{0x9000, 0x900c}} ||
        replacement_plan->candidates.front().observed_chunks != std::set<std::uint64_t>{0x9000} ||
        replacement_plan->uncovered_ranges != std::vector<ee_ida::s_idb_range>{{0x900c, 0x9010}})
    {
        return 47;
    }
    const auto classify = [](std::uint64_t ea) -> std::optional<ee_ida::e_database_item>
    {
        return ea == 0x900c ? std::optional{ee_ida::e_database_item::data} : std::nullopt;
    };
    const auto gaps = ee_ida::classify_gaps(*replacement_plan, classify);
    const auto limited_gaps = ee_ida::classify_gaps(*replacement_plan, classify, 0);
    if (gaps.data != 1 || gaps.unexamined != 0 ||
        limited_gaps.data != 0 || limited_gaps.unexamined != 1)
    {
        return 48;
    }
    std::cout << "Replacement planner union coverage, overlaps, mapped ranges, gaps and work limits passed\n";
    auto chunk_plan = *replacement_plan;
    chunk_plan.candidates.front().mapped_ranges.push_back({0x9020, 0x9028});
    chunk_plan.candidates.back().mapped_ranges.push_back({0x9024, 0x9030});
    const std::vector<ee_ida::s_observed_chunk> observed_chunks{
        {{0x9020, 0x902c}, false, {0x9100, 0x9000}, 0x9100},
        {{0x9000, 0x9010}, true, {0x9000}, 0x9000},
        {{0x9040, 0x9048}, false, {0x9000}, 0x9000}
    };
    const auto chunk_coverage = ee_ida::inspect_owner_coverage(chunk_plan, observed_chunks);
    if (!chunk_coverage || chunk_coverage->bytes != 36 || chunk_coverage->covered != 24 ||
        chunk_coverage->shared_chunks != 1 || chunk_coverage->shared_bytes != 12 ||
        chunk_coverage->shared_covered != 12 ||
        chunk_coverage->chunks.back().gaps != std::vector<ee_ida::s_idb_range>{{0x9040, 0x9048}})
    {
        return 49;
    }
    auto invalid_chunks = observed_chunks;
    invalid_chunks.front().owners = {0x9100};
    if (ee_ida::inspect_owner_coverage(chunk_plan, invalid_chunks).error() !=
        ee_ida::e_chunk_error::invalid_owners)
    {
        return 50;
    }
    invalid_chunks = observed_chunks;
    invalid_chunks.back().range = {0x900c, 0x9014};
    const auto overlapping_chunks = ee_ida::inspect_owner_coverage(chunk_plan, invalid_chunks);
    if (overlapping_chunks || overlapping_chunks.error() != ee_ida::e_chunk_error::overlapping_chunks)
    {
        return 51;
    }
    std::cout << "All-chunk union coverage and shared-tail owner controls passed\n";
    const std::array<std::uint64_t, 2> shared_parents{0x9000, 0x9100};
    const auto shared_observe = [&](const ee_ida::s_candidate& candidate)
    {
        auto db = ee_ida::boundary_observation(fake_observe(candidate));
        if (candidate.evidence.address == 0x1004)
        {
            db.function = 0x9100;
            db.chunk = 0x9004;
            db.parents = shared_parents;
        }
        if (candidate.evidence.address == 0x1008)
        {
            db.complete = false;
        }
        return db;
    };
    const auto shared_inventory = ee_ida::inspect_boundaries(boundary_scan, shared_observe);
    if (!shared_inventory || shared_inventory->shared_entries != 1 ||
        shared_inventory->unknown_owners != 1 || shared_inventory->owned != 3 ||
        shared_inventory->memberships != 4 || shared_inventory->interior != 3)
    {
        return 52;
    }
    const auto secondary = std::find_if(shared_inventory->groups.begin(),
        shared_inventory->groups.end(), [](const auto& group) { return group.owner == 0x9000; });
    if (secondary == shared_inventory->groups.end() || secondary->members.size() != 2)
    {
        return 53;
    }
    const auto shared_plan = ee_ida::plan_replacements(boundary_scan, *secondary,
        {0x9000, 0x9010}, plan_walk, shared_observe);
    if (!shared_plan || shared_plan->candidates.size() != 2 ||
        shared_plan->candidates.front().shared_words != 1 ||
        shared_plan->candidates.front().unknown_owners != 1 ||
        shared_plan->candidates.front().other_entries != 2 ||
        shared_plan->candidates.front().corroborated_other_entries != 1 ||
        shared_plan->candidates.back().changed_owner ||
        ee_ida::provisional_contiguous(shared_plan->candidates.back()))
    {
        return 54;
    }
    std::cout << "Non-primary membership, unknown owners and competing entry controls passed\n";
    const auto metadata_word = [](std::uint64_t ea)
    {
        return ee_ida::s_word_metadata{true, ea != 0x900c, true,
            ea == 0x9000, ea == 0x9020, ea == 0x9040};
    };
    const auto metadata_xrefs = [](std::uint64_t ea, bool incoming, const auto& visit)
    {
        if (incoming && ea == 0x9000)
        {
            return visit(ee_ida::s_metadata_xref{0x8000, ea, true, false, 0});
        }
        if (!incoming && ea == 0x9000)
        {
            return visit(ee_ida::s_metadata_xref{ea, 0x9020, true, true, 0});
        }
        if (incoming && ea == 0x9020)
        {
            return visit(ee_ida::s_metadata_xref{0x9000, ea, true, true, 0});
        }
        if (!incoming && ea == 0x9040)
        {
            return visit(ee_ida::s_metadata_xref{ea, 0x9030, false, false, 0});
        }
        return true;
    };
    const auto metadata = ee_ida::inspect_owner_metadata(*chunk_coverage, true,
        metadata_word, metadata_xrefs);
    const auto limited_metadata = ee_ida::inspect_owner_metadata(*chunk_coverage, false,
        metadata_word, metadata_xrefs, 2, 1);
    if (metadata.examined != 9 || metadata.unexamined != 0 || metadata.non_code != 1 ||
        metadata.names != 1 || metadata.types != 1 || metadata.comments != 1 ||
        metadata.incoming != 2 || metadata.outgoing != 2 || metadata.external_incoming != 1 ||
        metadata.external_outgoing != 1 || metadata.outgoing_data != 1 ||
        metadata.user_xrefs != 2 || !metadata.xrefs_complete || !metadata.analysis_idle ||
        limited_metadata.examined != 2 || limited_metadata.unexamined != 7 ||
        limited_metadata.xrefs_complete || limited_metadata.xref_visits != 1 ||
        limited_metadata.analysis_idle)
    {
        return 55;
    }
    std::cout << "Owner metadata, cross-reference direction and limit controls passed\n";
    ee_ida::s_reconstruction_snapshot snapshot_seed{};
    snapshot_seed.owner = 0x9000;
    snapshot_seed.input_size = 1234;
    snapshot_seed.digest[0] = 1;
    const auto snapshot_word = [](std::uint64_t ea)
    {
        ee_ida::s_snapshot_word result{};
        result.ea = ea;
        result.bytes[0] = 0;
        result.name = "original";
        return std::optional{result};
    };
    const auto idle = [] { return true; };
    const auto snapshot = ee_ida::capture_snapshot(*chunk_coverage, snapshot_seed,
        snapshot_word, metadata_xrefs, idle);
    const auto repeated_snapshot = ee_ida::capture_snapshot(*chunk_coverage, snapshot_seed,
        snapshot_word, metadata_xrefs, idle);
    using e_snapshot_change = ee_ida::e_snapshot_change;
    if (!snapshot || !repeated_snapshot || snapshot->words.size() != 9 ||
        snapshot->references.size() != 4 ||
        ee_ida::compare_snapshots(*snapshot, *repeated_snapshot) != e_snapshot_change::unchanged ||
        ee_ida::capture_snapshot(*chunk_coverage, snapshot_seed, snapshot_word, metadata_xrefs, idle, 8) ||
        ee_ida::capture_snapshot(*chunk_coverage, snapshot_seed, snapshot_word, metadata_xrefs, idle, 9, 3) ||
        ee_ida::capture_snapshot(*chunk_coverage, snapshot_seed, snapshot_word, metadata_xrefs, idle, 9, 4, 1) ||
        ee_ida::capture_snapshot(*chunk_coverage, snapshot_seed, snapshot_word, metadata_xrefs,
            [] { return false; }))
    {
        return 56;
    }
    auto changed_snapshot = *snapshot;
    changed_snapshot.words.front().name = "modified";
    if (ee_ida::compare_snapshots(*snapshot, changed_snapshot) != e_snapshot_change::words)
    {
        return 57;
    }
    changed_snapshot = *snapshot;
    changed_snapshot.words.front().bytes[0] = 1;
    if (ee_ida::compare_snapshots(*snapshot, changed_snapshot) != e_snapshot_change::words)
    {
        return 58;
    }
    changed_snapshot = *snapshot;
    changed_snapshot.references.front().from += 4u;
    if (ee_ida::compare_snapshots(*snapshot, changed_snapshot) != e_snapshot_change::references)
    {
        return 59;
    }
    changed_snapshot = *snapshot;
    changed_snapshot.chunks.back().owners.push_back(0xa000);
    if (ee_ida::compare_snapshots(*snapshot, changed_snapshot) != e_snapshot_change::chunks)
    {
        return 60;
    }
    changed_snapshot = *snapshot;
    changed_snapshot.entry.name = "changed";
    if (ee_ida::compare_snapshots(*snapshot, changed_snapshot) != e_snapshot_change::entry)
    {
        return 61;
    }
    std::cout << "Scoped snapshot exact-change and budget controls passed\n";
    ee_ida::s_replacement_plan partition_plan{};
    partition_plan.owner = 0x9000;
    partition_plan.entry_chunk = {0x9000, 0x9010};
    partition_plan.covered_bytes = 16;
    partition_plan.code_bytes = 16;
    for (unsigned i = 0; i < 2; ++i)
    {
        ee_ida::s_replacement_range partition_candidate{};
        partition_candidate.entry = 0x1000 + i * 8u;
        partition_candidate.idb_entry = 0x9000 + i * 8u;
        partition_candidate.linked_ranges.push_back({partition_candidate.entry, partition_candidate.entry + 8u});
        partition_candidate.mapped_ranges.push_back({*partition_candidate.idb_entry, *partition_candidate.idb_entry + 8u});
        partition_candidate.members = {partition_candidate.entry, partition_candidate.entry + 4u};
        partition_candidate.ordinary = 1;
        partition_candidate.delays = 1;
        partition_candidate.corroborated = true;
        partition_candidate.exact_return = true;
        partition_plan.candidates.push_back(partition_candidate);
    }
    ee_ida::s_reconstruction_snapshot partition_snapshot{};
    partition_snapshot.owner = 0x9000;
    partition_snapshot.chunks.push_back({{0x9000, 0x9010}, true, {0x9000}, 0x9000});
    for (std::uint64_t ea = 0x9000; ea < 0x9010; ea += 4u)
    {
        ee_ida::s_snapshot_word word{};
        word.ea = ea;
        word.item_head = ea;
        word.item_size = 4;
        word.code_word = true;
        word.executable = true;
        word.segment = ee_ida::s_idb_range{0x9000, 0xa000};
        for (unsigned i = 0; i < 4; ++i)
        {
            word.bytes[i] = 0;
            word.offsets[i] = ea - 0x9000 + i;
            word.owners[i] = 0x9000;
            word.chunks[i] = 0x9000;
        }
        partition_snapshot.words.push_back(word);
    }
    partition_snapshot.references.push_back({0x9000, 0x9008, false, true, false, 17});
    const auto is_call = [](unsigned type) { return type == 17; };
    const auto assess = [&](const auto& proposal, const auto& state)
    {
        return ee_ida::review_reconstruction(proposal, &state, &state, true, is_call);
    };
    if (!assess(partition_plan, partition_snapshot).reviewable())
    {
        return 62;
    }
    auto conflicting_partition = partition_plan;
    conflicting_partition.candidates.back().other_entries = 1;
    if (assess(conflicting_partition, partition_snapshot).reviewable())
    {
        return 63;
    }
    conflicting_partition = partition_plan;
    conflicting_partition.candidates.back().mapped_ranges.front().begin += 4u;
    if (assess(conflicting_partition, partition_snapshot).reviewable())
    {
        return 64;
    }
    auto conflicting_snapshot = partition_snapshot;
    conflicting_snapshot.references.front().type = 21;
    if (assess(partition_plan, conflicting_snapshot).reviewable())
    {
        return 65;
    }
    conflicting_snapshot = partition_snapshot;
    conflicting_snapshot.words.back().owners[3] = 0x9100;
    if (assess(partition_plan, conflicting_snapshot).reviewable() ||
        ee_ida::review_reconstruction(partition_plan, nullptr, &partition_snapshot,
            true, is_call).reviewable())
    {
        return 66;
    }
    std::cout << "Conservative reconstruction partition and refusal controls passed\n";
    const auto application_review = assess(partition_plan, partition_snapshot);
    using e_application_status = ee_ida::e_application_status;
    const auto simulate_application = [&](bool confirmed, bool fresh, int failure)
    {
        std::vector<ee_ida::s_idb_range> simulated{{0x9000, 0x9010}};
        unsigned mutation_calls = 0;
        const auto shrink_original = [&](ee_ida::s_idb_range range)
        {
            ++mutation_calls;
            simulated.front() = range;
            return failure != 1;
        };
        const auto is_unoccupied = [&](ee_ida::s_idb_range range)
        {
            return failure != 3 && std::none_of(simulated.begin(), simulated.end(),
                [&](const auto& existing)
                {
                    return existing.begin < range.end && range.begin < existing.end;
                });
        };
        const auto create_range = [&](ee_ida::s_idb_range range)
        {
            ++mutation_calls;
            simulated.push_back(range);
            return failure != 4;
        };
        const auto verify_range = [&](ee_ida::s_idb_range range)
        {
            return !(failure == 2 && range.begin == 0x9000) &&
                !(failure == 5 && range.begin == 0x9008) &&
                std::find(simulated.begin(), simulated.end(), range) != simulated.end();
        };
        const auto verify_all = [&](const auto& ranges)
        {
            return failure != 6 && ranges == simulated;
        };
        const auto applied = ee_ida::apply_reviewed_partition(application_review,
            partition_plan.entry_chunk, confirmed, [&] { return fresh; },
            shrink_original, is_unoccupied, create_range, verify_range, verify_all);
        return std::pair{applied, mutation_calls};
    };
    const auto [application_success, success_calls] = simulate_application(true, true, 0);
    if (application_success.status != e_application_status::complete ||
        application_success.verified_ranges != 2 || success_calls != 2 ||
        !application_success.mutation_attempted || application_success.failed_range)
    {
        return 67;
    }
    const auto [application_cancel, cancel_calls] = simulate_application(false, true, 0);
    const auto [application_stale, stale_calls] = simulate_application(true, false, 0);
    if (application_cancel.status != e_application_status::refused || cancel_calls != 0 ||
        application_stale.status != e_application_status::stale || stale_calls != 0 ||
        application_cancel.mutation_attempted || application_stale.mutation_attempted)
    {
        return 68;
    }
    constexpr std::array failure_statuses{e_application_status::shrink_failed,
        e_application_status::shrink_unverified, e_application_status::occupied,
        e_application_status::create_failed, e_application_status::create_unverified,
        e_application_status::final_unverified};
    for (std::size_t i = 0; i < failure_statuses.size(); ++i)
    {
        const auto [application_failure, failure_calls] =
            simulate_application(true, true, static_cast<int>(i + 1u));
        if (application_failure.status != failure_statuses[i] ||
            !application_failure.mutation_attempted ||
            failure_calls != (i < 3u ? 1u : 2u) ||
            application_failure.verified_ranges != (i < 2u ? 0u : i < 5u ? 1u : 2u) ||
            application_failure.failed_range.has_value() != (i != 5u))
        {
            return 69;
        }
    }
    std::cout << "Reconstruction application ordering, cancellation and partial-failure controls passed\n";
    const std::vector<ee_ida::s_idb_range> outside_before{
        {0xa000, 0xa010}, {0x9000, 0x9010}, {0x8000, 0x8010}};
    const std::vector<ee_ida::s_idb_range> outside_after{
        {0x9008, 0x9010}, {0x8000, 0x8010}, {0x9000, 0x9008}, {0xa000, 0xa010}};
    const auto unrelated_original = ee_ida::unrelated_entries(outside_before, partition_plan.entry_chunk);
    const auto unrelated_rebuilt = ee_ida::unrelated_entries(outside_after, partition_plan.entry_chunk);
    auto outside_changed = outside_after;
    outside_changed.back().end += 4u;
    if (!unrelated_original || !unrelated_rebuilt || unrelated_original != unrelated_rebuilt ||
        ee_ida::unrelated_entries(outside_changed, partition_plan.entry_chunk) == unrelated_original ||
        ee_ida::unrelated_entries({{0x8ffc, 0x9004}}, partition_plan.entry_chunk))
    {
        return 70;
    }
    const auto captured_references = ee_ida::capture_partition_references({0x9000, 0x9010}, metadata_xrefs);
    if (!captured_references || captured_references->size() != 2 ||
        ee_ida::capture_partition_references({0x9000, 0x9010}, metadata_xrefs, 1))
    {
        return 71;
    }
    auto preserved_original = partition_snapshot.words.front();
    preserved_original.name = "existing_label";
    preserved_original.comment = "existing comment";
    auto preserved_current = preserved_original;
    preserved_current.owners.fill(0x9100);
    preserved_current.chunks.fill(0x9100);
    if (!ee_ida::preserved_word(preserved_original, preserved_current))
    {
        return 72;
    }
    preserved_current.comment = "changed";
    if (ee_ida::preserved_word(preserved_original, preserved_current))
    {
        return 73;
    }
    preserved_current = preserved_original;
    preserved_current.name.clear();
    if (ee_ida::preserved_word(preserved_original, preserved_current))
    {
        return 74;
    }
    std::cout << "Preserved word metadata, exact directional references and unrelated range controls passed\n";
    using e_preservation_refusal = ee_ida::e_preservation_refusal;
    auto policy_snapshot = partition_snapshot;
    policy_snapshot.entry.properties[1] = 0xffff;
    policy_snapshot.entry.properties[6] = 0xffffffff;
    const auto no_interior = [](std::uint64_t) { return false; };
    const auto policy = [&](const auto& input)
    {
        return ee_ida::inspect_preservation_policy(input, 3, 0xffff, 0xffffffff, no_interior);
    };
    if (policy(policy_snapshot))
    {
        return 75;
    }
    policy_snapshot.entry.properties[2] = 16;
    const auto frame_refusal = policy(policy_snapshot);
    if (!frame_refusal || frame_refusal->reason != e_preservation_refusal::frame ||
        frame_refusal->ea != 0x9000)
    {
        return 76;
    }
    policy_snapshot.entry.properties[2] = 0;
    policy_snapshot.words.back().typed = true;
    const auto type_refusal = policy(policy_snapshot);
    if (!type_refusal || type_refusal->reason != e_preservation_refusal::type ||
        type_refusal->ea != 0x900c)
    {
        return 77;
    }
    policy_snapshot.words.back().typed = false;
    const auto interior_metadata_refusal = ee_ida::inspect_preservation_policy(policy_snapshot,
        3, 0xffff, 0xffffffff, [](std::uint64_t ea) { return ea == 0x9005; });
    if (!interior_metadata_refusal ||
        interior_metadata_refusal->reason != e_preservation_refusal::interior_metadata ||
        interior_metadata_refusal->ea != 0x9005)
    {
        return 78;
    }
    auto data_policy_snapshot = policy_snapshot;
    data_policy_snapshot.words[1].code_word = false;
    const auto data_interior = [](std::uint64_t ea) { return ea == 0x9005; };
    if (!ee_ida::inspect_preservation_policy(data_policy_snapshot, 3, 0xffff, 0xffffffff, data_interior) ||
        ee_ida::inspect_preservation_policy(data_policy_snapshot, 3, 0xffff, 0xffffffff, data_interior, true))
    {
        return 78;
    }
    data_policy_snapshot.words[1].code_word = true;
    if (!ee_ida::inspect_preservation_policy(data_policy_snapshot, 3, 0xffff, 0xffffffff, data_interior, true))
    {
        return 78;
    }
    auto retained_observation = policy_snapshot.entry;
    retained_observation.properties[0] = 3;
    if (!ee_ida::preserved_entry(policy_snapshot.entry, retained_observation, 3))
    {
        return 79;
    }
    retained_observation.properties[0] = 4;
    if (ee_ida::preserved_entry(policy_snapshot.entry, retained_observation, 3))
    {
        return 80;
    }
    retained_observation = policy_snapshot.entry;
    retained_observation.properties[1] = 0x1234;
    if (ee_ida::preserved_entry(policy_snapshot.entry, retained_observation, 3))
    {
        return 81;
    }
    std::cout << "Address-specific metadata refusal and retained-entry preservation controls passed\n";
    {
        ee_ida::s_reconstruction_review multi_review{};
        multi_review.ranges = {{0x1000, 0x1010}, {0x1010, 0x1020}, {0x1020, 0x1030}};
        const ee_ida::s_idb_range multi_original{0x1000, 0x1030};
        const auto run_multi = [&](const ee_ida::s_reconstruction_review& proposal,
            bool refuse_last_creation)
        {
            std::vector<ee_ida::s_idb_range> actual{multi_original};
            std::vector<std::uint64_t> attempted;
            const auto result_multi = ee_ida::apply_reviewed_partition(proposal, multi_original,
                true, [] { return true; },
                [&](ee_ida::s_idb_range requested)
                {
                    attempted.push_back(requested.begin);
                    actual.front() = requested;
                    return true;
                },
                [&](ee_ida::s_idb_range requested)
                {
                    return std::none_of(actual.begin(), actual.end(), [&](const auto& existing)
                    {
                        return existing.begin < requested.end && requested.begin < existing.end;
                    });
                },
                [&](ee_ida::s_idb_range requested)
                {
                    attempted.push_back(requested.begin);
                    if (refuse_last_creation && requested.begin == 0x1020)
                    {
                        return false;
                    }
                    actual.push_back(requested);
                    return true;
                },
                [&](ee_ida::s_idb_range requested)
                {
                    return std::find(actual.begin(), actual.end(), requested) != actual.end();
                },
                [&](const auto& expected_ranges) { return actual == expected_ranges; });
            return std::tuple{result_multi, attempted, actual};
        };
        const auto [multi_success, multi_calls, multi_actual] = run_multi(multi_review, false);
        if (multi_success.status != e_application_status::complete ||
            multi_success.verified_ranges != 3 || multi_actual != multi_review.ranges ||
            multi_calls != std::vector<std::uint64_t>{0x1000, 0x1010, 0x1020})
        {
            return 82;
        }
        const auto [multi_partial, partial_calls, partial_actual] = run_multi(multi_review, true);
        if (multi_partial.status != e_application_status::create_failed ||
            multi_partial.verified_ranges != 2 || !multi_partial.mutation_attempted ||
            multi_partial.failed_range != multi_review.ranges.back() ||
            partial_calls != multi_calls || partial_actual.size() != 2)
        {
            return 83;
        }
        auto invalid_multi = multi_review;
        invalid_multi.ranges[1].begin += 4u;
        const auto [invalid_result, invalid_calls, invalid_actual] = run_multi(invalid_multi, false);
        if (invalid_result.status != e_application_status::refused ||
            invalid_result.mutation_attempted || !invalid_calls.empty() ||
            invalid_actual != std::vector<ee_ida::s_idb_range>{multi_original})
        {
            return 84;
        }
    }
    std::cout << "Three-range reconstruction, late partial failure and gap refusal passed\n";
    {
        const auto existing_overlap = ee_ida::inspect_walk_overlaps(*replacement_plan, 0);
        if (!existing_overlap || existing_overlap->unique_common_words != 2 ||
            existing_overlap->peers.size() != 2)
        {
            return 85;
        }
        ee_ida::s_replacement_plan overlap_fixture{};
        const auto make_member = [](ee_ida::s_replacement_range& candidate, std::uint32_t pc,
            bool ordinary, bool delay, std::optional<std::uint64_t> mapped)
        {
            candidate.members.push_back(pc);
            candidate.member_observations.push_back({pc, ordinary, delay, mapped});
        };
        ee_ida::s_replacement_range left_walk{}, right_walk{};
        left_walk.entry = 0x1000;
        right_walk.entry = 0x1040;
        make_member(left_walk, 0x1000, true, false, 0x9000);
        make_member(right_walk, 0x1040, true, false, 0x9040);
        for (std::uint32_t i = 0; i < 19; ++i)
        {
            const auto pc = 0x1100 + i * 4u;
            make_member(left_walk, pc, i != 18, i == 18, pc + 0x8000u);
            make_member(right_walk, pc, i != 18, i == 18, pc + 0x8000u);
        }
        overlap_fixture.candidates = {left_walk, right_walk};
        const auto common_tail = ee_ida::inspect_walk_overlaps(overlap_fixture, 0);
        if (!common_tail || common_tail->unique_common_words != 19 || common_tail->peers.size() != 1 ||
            common_tail->peers.front().ordinary_both != 18 || common_tail->peers.front().delay_both != 1 ||
            common_tail->peers.front().runs.size() != 2 ||
            common_tail->peers.front().runs.front().linked != ee_ida::s_idb_range{0x1100, 0x1148} ||
            common_tail->peers.front().runs.back().mapped != ee_ida::s_idb_range{0x9148, 0x914c} ||
            common_tail->peers.front().selected_contains_peer_entry ||
            common_tail->peers.front().peer_contains_selected_entry)
        {
            return 86;
        }
        const auto limited_overlap = ee_ida::inspect_walk_overlaps(overlap_fixture, 0, 1);
        if (!limited_overlap || limited_overlap->unique_common_words != 19 ||
            limited_overlap->peers.front().omitted_runs != 1)
        {
            return 87;
        }
        overlap_fixture.candidates.back().member_observations.back().ordinary = true;
        overlap_fixture.candidates.back().member_observations.back().mapped.reset();
        const auto mixed_overlap = ee_ida::inspect_walk_overlaps(overlap_fixture, 0);
        if (!mixed_overlap || mixed_overlap->peers.front().mixed_roles != 1 ||
            mixed_overlap->peers.front().mapping_disagreement != 1 ||
            mixed_overlap->peers.front().runs.back().mapped)
        {
            return 88;
        }
        overlap_fixture.candidates.back().members.pop_back();
        if (ee_ida::inspect_walk_overlaps(overlap_fixture, 0))
        {
            return 89;
        }
    }
    std::cout << "Exact shared-PC overlap, role, mapping and report-limit controls passed\n";
    {
        using edge_kind = ee_ida::analysis::e_ee_edge;
        using shape_kind = ee_ida::e_overlap_shape;
        const auto make_exit_walk = [](std::uint32_t entry_pc)
        {
            ee_ida::s_replacement_range candidate{};
            candidate.entry = entry_pc;
            candidate.members = {entry_pc, entry_pc + 4u, 0x1100, 0x1104, 0x1108};
            for (const auto pc : candidate.members)
            {
                const bool is_delay = pc == entry_pc + 4u || pc == 0x1108;
                candidate.member_observations.push_back({pc, !is_delay, is_delay, pc + 0x8000u});
            }
            candidate.control = {
                {entry_pc, entry_pc + 4u, false, {{0x1100, edge_kind::taken, true, true}}},
                {0x1100, {}, false, {{0x1104, edge_kind::linear, false, true}}},
                {0x1104, 0x1108, true, {}}
            };
            return candidate;
        };
        const auto first_walk = make_exit_walk(0x1000);
        const auto second_walk = make_exit_walk(0x1040);
        const auto shared_exit = ee_ida::classify_overlap_shape(first_walk, second_walk);
        if (shared_exit.kind != shape_kind::shared_exit_region || shared_exit.common_ordinary != 2 ||
            shared_exit.common_returns != 1 || shared_exit.selected_ingress != 1 ||
            shared_exit.peer_ingress != 1)
        {
            return 90;
        }
        // The partition preserves candidate membership; it does not select
        // a primary owner or authorize a new function.
        ee_ida::s_replacement_plan chunk_input{};
        chunk_input.candidates = {first_walk, second_walk};
        chunk_input.uncovered_ranges = {{0x9008, 0x9040}};
        const auto chunks = ee_ida::partition_walk_chunks(chunk_input);
        if (!chunks || chunks->chunks.size() != 3 ||
            chunks->chunks[0].linked.begin != 0x1000 ||
            chunks->chunks[0].linked.end != 0x1008 ||
            chunks->chunks[1].parents != std::vector<std::uint32_t>{0x1040} ||
            chunks->chunks[2].linked.begin != 0x1100 ||
            chunks->chunks[2].mapped.begin != 0x9100 ||
            chunks->chunks[2].parents != std::vector<std::uint32_t>{0x1000, 0x1040} ||
            chunks->chunks[2].words.size() != 3 ||
            chunks->chunks[2].words.back().ordinary ||
            !chunks->chunks[2].words.back().delay ||
            chunks->uncovered_ranges != chunk_input.uncovered_ranges)
        {
            return 95;
        }
        chunk_input.owner = 0x9000;
        chunk_input.entry_chunk = {0x9000, 0x9008};
        const auto partition_fixture_coverage = ee_ida::inspect_owner_coverage(chunk_input,
            {{{0x9000, 0x9008}, true, {0x9000}, 0x9000},
             {{0x9100, 0x9108}, false, {0x9040, 0x9000}, 0x9040}});
        if (!partition_fixture_coverage)
        {
            return 103;
        }
        const auto selected_chunks = ee_ida::review_selected_chunks(chunk_input, *chunks,
            *partition_fixture_coverage, 0x1000);
        if (!selected_chunks || selected_chunks->total_rows != 2 ||
            selected_chunks->rows.size() != 2 ||
            selected_chunks->rows[0].shape != ee_ida::e_candidate_chunk_shape::exclusive_entry ||
            selected_chunks->rows[1].shape != ee_ida::e_candidate_chunk_shape::shared_exit_hypothesis ||
            selected_chunks->rows[1].pair_checks != 1 ||
            selected_chunks->rows[1].pieces.size() != 2 ||
            selected_chunks->rows[1].pieces[0].observed != std::optional<std::size_t>{1} ||
            selected_chunks->rows[1].pieces[1].observed ||
            selected_chunks->rows[1].pieces[1].range != ee_ida::s_idb_range{0x9108, 0x910c} ||
            partition_fixture_coverage->chunks[1].chunk.primary != 0x9040)
        {
            return 104;
        }
        const auto limited_chunks = ee_ida::review_selected_chunks(chunk_input, *chunks,
            *partition_fixture_coverage, 0x1000, ee_ida::max_chunk_review_work, 1);
        if (!limited_chunks || limited_chunks->omitted_rows != 1 ||
            ee_ida::review_selected_chunks(chunk_input, *chunks, *partition_fixture_coverage, 0x1000, 1))
        {
            return 105;
        }
        auto multichunk_fixture = chunk_input;
        multichunk_fixture.entry_chunk = {0x9000, 0x910c};
        multichunk_fixture.uncovered_ranges = {{0x9008, 0x9040}, {0x9048, 0x9100}};
        for (auto& walk : multichunk_fixture.candidates)
        {
            walk.corroborated = true;
            walk.exact_return = true;
            walk.idb_entry = walk.entry + 0x8000u;
            walk.mapped_ranges = {{*walk.idb_entry, *walk.idb_entry + 8u}, {0x9100, 0x910c}};
            for (const auto& member : walk.member_observations)
            {
                walk.ownership.push_back({member.pc, member.mapped, 0x9000, 0x9000,
                    ee_ida::e_database_item::code, true, {0x9000}});
            }
        }
        const auto multichunk_coverage = ee_ida::inspect_owner_coverage(multichunk_fixture,
            {{{0x9000, 0x910c}, true, {0x9000}, 0x9000}});
        if (!multichunk_coverage)
        {
            return 146;
        }
        const auto multichunk_preview = ee_ida::build_multichunk_proposal(multichunk_fixture,
            *multichunk_coverage);
        if (!multichunk_preview || multichunk_preview->retained != ee_ida::s_idb_range{0x9000, 0x9008} ||
            multichunk_preview->entries.size() != 2 || multichunk_preview->tails.size() != 1 ||
            multichunk_preview->tails.front().range != ee_ida::s_idb_range{0x9100, 0x910c} ||
            multichunk_preview->tails.front().parents != std::vector<std::uint64_t>{0x9000, 0x9040} ||
            multichunk_preview->tails.front().primary ||
            multichunk_preview->uncovered != multichunk_fixture.uncovered_ranges)
        {
            return 147;
        }
        auto multichunk_invalid_fixture = multichunk_fixture;
        multichunk_invalid_fixture.candidates.back().corroborated = false;
        if (ee_ida::build_multichunk_proposal(multichunk_invalid_fixture, *multichunk_coverage) ||
            ee_ida::build_multichunk_proposal(multichunk_fixture, *partition_fixture_coverage) ||
            ee_ida::build_multichunk_proposal(multichunk_fixture, *multichunk_coverage, 1))
        {
            return 148;
        }
        multichunk_invalid_fixture = multichunk_fixture;
        multichunk_invalid_fixture.candidates.back().ownership.back().complete = false;
        if (ee_ida::build_multichunk_proposal(multichunk_invalid_fixture, *multichunk_coverage))
        {
            return 149;
        }
        multichunk_invalid_fixture = multichunk_fixture;
        multichunk_invalid_fixture.uncovered_ranges.clear();
        if (ee_ida::build_multichunk_proposal(multichunk_invalid_fixture, *multichunk_coverage))
        {
            return 150;
        }
        auto multichunk_reverse_fixture = multichunk_fixture;
        std::reverse(multichunk_reverse_fixture.candidates.begin(), multichunk_reverse_fixture.candidates.end());
        const auto multichunk_reverse_preview = ee_ida::build_multichunk_proposal(multichunk_reverse_fixture,
            *multichunk_coverage);
        if (!multichunk_reverse_preview || *multichunk_reverse_preview != *multichunk_preview)
        {
            return 151;
        }
        auto multichunk_resolved = *multichunk_preview;
        multichunk_resolved.tails.front().primary = 0x9040;
        const auto multi_expected_first = ee_ida::expected_multichunk_inventory(multichunk_resolved, 0x9000);
        const auto multi_expected_second = ee_ida::expected_multichunk_inventory(multichunk_resolved, 0x9040);
        if (!multi_expected_first || !multi_expected_second || multi_expected_first->size() != 2 ||
            multi_expected_second->size() != 2 || multi_expected_first->back() != multi_expected_second->back() ||
            multi_expected_first->back().primary != 0x9040 ||
            multi_expected_first->back().owners != std::vector<std::uint64_t>{0x9000, 0x9040} ||
            ee_ida::expected_multichunk_inventory(*multichunk_preview, 0x9000) ||
            ee_ida::expected_multichunk_inventory(multichunk_resolved, 0x9990))
        {
            return 158;
        }
        using multi_status = ee_ida::e_multichunk_result;
        using multi_op = ee_ida::e_multichunk_operation;
        std::vector<ee_ida::s_multichunk_step> multi_steps;
        const auto multi_yes = [] { return true; };
        const auto multi_step_yes = [](const auto&) { return true; };
        const auto multi_final_yes = [](const auto&) { return ee_ida::e_multichunk_final::verified; };
        const auto multi_apply = [&](const ee_ida::s_multichunk_step& step)
        {
            multi_steps.push_back(step);
            return true;
        };
        const auto multi_result = ee_ida::apply_multichunk_proposal(multichunk_resolved, true,
            multi_yes, multi_step_yes, multi_apply, multi_step_yes, multi_final_yes);
        if (multi_result.status != multi_status::complete || multi_result.verified_steps != 4 ||
            !multi_result.mutation_attempted || multi_steps.size() != 4 ||
            multi_steps[0].operation != multi_op::shrink ||
            multi_steps[1].operation != multi_op::create ||
            multi_steps[2].operation != multi_op::attach || multi_steps[2].parent != 0x9040 ||
            multi_steps[3].parent != 0x9000)
        {
            return 152;
        }
        multi_steps.clear();
        if (ee_ida::apply_multichunk_proposal(*multichunk_preview, true, multi_yes,
                multi_step_yes, multi_apply, multi_step_yes, multi_final_yes).status != multi_status::refused ||
            ee_ida::apply_multichunk_proposal(multichunk_resolved, false, multi_yes,
                multi_step_yes, multi_apply, multi_step_yes, multi_final_yes).mutation_attempted ||
            ee_ida::apply_multichunk_proposal(multichunk_resolved, true, [] { return false; },
                multi_step_yes, multi_apply, multi_step_yes, multi_final_yes).status != multi_status::stale ||
            !multi_steps.empty())
        {
            return 153;
        }
        const auto multi_failure = ee_ida::apply_multichunk_proposal(multichunk_resolved, true,
            multi_yes, multi_step_yes, multi_apply, [](const auto& step)
            {
                return step.operation != multi_op::attach;
            }, multi_final_yes);
        if (multi_failure.status != multi_status::verification_failed ||
            multi_failure.verified_steps != 2 || !multi_failure.mutation_attempted ||
            !multi_failure.failed_step || multi_failure.failed_step->parent != 0x9040 ||
            multi_steps.size() != 3)
        {
            return 154;
        }
        multi_steps.clear();
        const auto pending = ee_ida::apply_multichunk_proposal(multichunk_resolved, true,
            multi_yes, multi_step_yes, multi_apply, multi_step_yes, [](const auto&)
            {
                return ee_ida::e_multichunk_final::analysis_pending;
            });
        if (pending.status != multi_status::analysis_pending || pending.verified_steps != 4 ||
            !pending.mutation_attempted || pending.failed_step || multi_steps.size() != 4)
        {
            return 154;
        }
        multi_steps.clear();
        const auto final_failure = ee_ida::apply_multichunk_proposal(multichunk_resolved, true,
            multi_yes, multi_step_yes, multi_apply, multi_step_yes, [](const auto&)
            {
                return ee_ida::e_multichunk_final::failed;
            });
        if (final_failure.status != multi_status::final_failed || final_failure.verified_steps != 4 ||
            !final_failure.mutation_attempted || final_failure.failed_step || multi_steps.size() != 4)
        {
            return 154;
        }
        ee_ida::s_multichunk_observations multi_observed{};
        multi_observed.database.owner = multichunk_fixture.owner;
        multi_observed.database.input_size = 0x1000;
        multi_observed.database.digest[0] = 1;
        multi_observed.database.chunks = {multichunk_coverage->chunks.front().chunk};
        multi_observed.frame.owner = multichunk_fixture.owner;
        multi_observed.data.inventory_complete = true;
        for (const auto& gap : multichunk_preview->uncovered)
        {
            ee_ida::s_data_item_snapshot multi_data_item{};
            multi_data_item.range = gap;
            for (auto ea = gap.begin; ea < gap.end; ++ea)
            {
                ee_ida::s_data_snapshot_byte multi_byte{};
                multi_byte.ea = ea;
                multi_byte.offset = ea - 0x9000;
                multi_data_item.bytes.push_back(multi_byte);
            }
            multi_observed.data.items.push_back(std::move(multi_data_item));
        }
        for (auto ea = multichunk_fixture.owner; ea < multichunk_fixture.entry_chunk.end; ea += 4)
        {
            ee_ida::s_snapshot_word multi_word{};
            multi_word.ea = ea;
            multi_word.item_head = ea;
            multi_word.item_size = 4;
            multi_word.code_word = std::none_of(multichunk_preview->uncovered.begin(),
                multichunk_preview->uncovered.end(), [ea](const auto& gap)
                {
                    return gap.begin <= ea && ea < gap.end;
                });
            multi_word.executable = true;
            multi_word.segment = multichunk_fixture.entry_chunk;
            for (unsigned j = 0; j < 4; ++j)
            {
                multi_word.bytes[j] = 0;
                multi_word.offsets[j] = ea + j - 0x9000;
                multi_word.owners[j] = 0x9000;
                multi_word.chunks[j] = 0x9000;
            }
            multi_observed.database.words.push_back(multi_word);
        }
        for (const auto& walk : multichunk_fixture.candidates)
        {
            ee_ida::s_candidate_stack_observation multi_stack{};
            multi_stack.owner = multichunk_fixture.owner;
            multi_stack.entry = walk.entry;
            multi_stack.complete_partition = true;
            for (const auto& member : walk.member_observations)
            {
                multi_stack.words.push_back({*member.mapped, ee_ida::s_stack_word_state{}, member.pc >= 0x1100});
            }
            multi_observed.stacks.push_back(std::move(multi_stack));
        }
        const auto multi_is_call = [](unsigned) { return false; };
        const std::map<std::uint64_t, std::uint64_t> multi_primary_choice{{0x9100, 0x9040}};
        const auto multi_review = ee_ida::review_multichunk_application(multichunk_fixture,
            *multichunk_coverage, multi_observed, multi_observed, true, true, multi_primary_choice, multi_is_call);
        if (!multi_review || *multi_review != multichunk_resolved ||
            ee_ida::review_multichunk_application(multichunk_fixture, *multichunk_coverage,
                multi_observed, multi_observed, true, true, {}, multi_is_call))
        {
            return 155;
        }
        if (std::string_view(ee_ida::multichunk_gate_name(ee_ida::e_multichunk_gate::primary)) !=
            "explicit shared-tail primary selection required")
        {
            return 157;
        }
        auto multi_changed = multi_observed;
        multi_changed.frame.labels.push_back({0x9000, "named"});
        using multi_gate = ee_ida::e_multichunk_gate;
        const auto multi_stale = ee_ida::review_multichunk_application(multichunk_fixture,
            *multichunk_coverage, multi_observed, multi_changed, true, true, multi_primary_choice, multi_is_call);
        const auto multi_frame_refused = ee_ida::review_multichunk_application(multichunk_fixture,
            *multichunk_coverage, multi_changed, multi_changed, true, true, multi_primary_choice, multi_is_call);
        if (multi_stale || multi_stale.error() != multi_gate::stale ||
            multi_frame_refused || multi_frame_refused.error() != multi_gate::frame)
        {
            return 156;
        }
        auto exact_evidence_fixture = chunk_input;
        for (auto& fixture_walk : exact_evidence_fixture.candidates)
        {
            for (const auto& fixture_word : fixture_walk.member_observations)
            {
                fixture_walk.ownership.push_back({fixture_word.pc, fixture_word.mapped,
                    0x9040, 0x9100, ee_ida::e_database_item::code, true, {0x9000, 0x9040}});
            }
        }
        const auto exact_chunk_evidence = ee_ida::inspect_chunk_evidence(exact_evidence_fixture,
            chunks->chunks.back());
        if (!exact_chunk_evidence || exact_chunk_evidence->delays.size() != 2 ||
            exact_chunk_evidence->delays[0] != ee_ida::s_chunk_delay_evidence{0x1000, 0x1104, 0x1108, true} ||
            exact_chunk_evidence->delays[1] != ee_ida::s_chunk_delay_evidence{0x1040, 0x1104, 0x1108, true} ||
            exact_chunk_evidence->missing_delay_parents != 0 ||
            !exact_chunk_evidence->words.back().observed ||
            exact_chunk_evidence->words.back().observed->parents != std::vector<std::uint64_t>{0x9000, 0x9040} ||
            exact_chunk_evidence->words.back().disagreement ||
            exact_chunk_evidence->words.back().missing != 0)
        {
            return 112;
        }
        exact_evidence_fixture.candidates.back().ownership.back().primary = 0x9000;
        exact_evidence_fixture.candidates.back().ownership.front().complete = false;
        exact_evidence_fixture.candidates.back().control.pop_back();
        const auto uncertain_chunk_evidence = ee_ida::inspect_chunk_evidence(exact_evidence_fixture,
            chunks->chunks.back());
        if (!uncertain_chunk_evidence || !uncertain_chunk_evidence->words.back().disagreement ||
            uncertain_chunk_evidence->missing_delay_parents != 1 ||
            ee_ida::inspect_chunk_evidence(exact_evidence_fixture, chunks->chunks.back(), 1))
        {
            return 113;
        }
        auto reversed_chunk_input = chunk_input;
        std::reverse(reversed_chunk_input.candidates.begin(), reversed_chunk_input.candidates.end());
        const auto reversed_chunks = ee_ida::partition_walk_chunks(reversed_chunk_input);
        if (!reversed_chunks || *reversed_chunks != *chunks)
        {
            return 96;
        }
        const auto exhausted_chunks = ee_ida::partition_walk_chunks(chunk_input, 9);
        if (exhausted_chunks ||
            exhausted_chunks.error() != ee_ida::e_chunk_partition_error::work_limit)
        {
            return 97;
        }
        auto broken_chunk_input = chunk_input;
        broken_chunk_input.candidates.back().member_observations.back().mapped = 0xa000;
        const auto mismapped_chunks = ee_ida::partition_walk_chunks(broken_chunk_input);
        if (mismapped_chunks ||
            mismapped_chunks.error() != ee_ida::e_chunk_partition_error::mapping_conflict)
        {
            return 98;
        }
        auto third_chunk_input = chunk_input;
        third_chunk_input.candidates.push_back(make_exit_walk(0x1080));
        const auto third_chunks = ee_ida::partition_walk_chunks(third_chunk_input);
        if (!third_chunks || third_chunks->chunks.size() != 4 ||
            third_chunks->chunks.back().parents.size() != 3)
        {
            return 99;
        }
        auto alternate_walk = second_walk;
        alternate_walk.entry = 0x1100;
        alternate_walk.members.erase(alternate_walk.members.begin(), alternate_walk.members.begin() + 2);
        alternate_walk.member_observations.erase(alternate_walk.member_observations.begin(),
            alternate_walk.member_observations.begin() + 2);
        alternate_walk.control.erase(alternate_walk.control.begin());
        const auto alternate_shape = ee_ida::classify_overlap_shape(first_walk, alternate_walk);
        if (alternate_shape.kind != shape_kind::selected_reaches_peer ||
            !alternate_shape.selected_contains_peer_walk ||
            ee_ida::classify_overlap_shape(alternate_walk, first_walk).kind != shape_kind::peer_reaches_selected)
        {
            return 91;
        }
        auto alternate_chunk_input = chunk_input;
        alternate_chunk_input.candidates = {first_walk, alternate_walk};
        const auto alternate_chunks = ee_ida::partition_walk_chunks(alternate_chunk_input);
        if (!alternate_chunks || alternate_chunks->chunks.size() != 2 ||
            alternate_chunks->chunks.back().entries != std::vector<std::uint32_t>{0x1100} ||
            alternate_chunks->chunks.back().parents.size() != 2)
        {
            return 100;
        }
        const auto alternate_review = ee_ida::review_selected_chunks(alternate_chunk_input,
            *alternate_chunks, *partition_fixture_coverage, 0x1000);
        if (!alternate_review ||
            alternate_review->rows.back().shape != ee_ida::e_candidate_chunk_shape::alternate_entry_hypothesis)
        {
            return 106;
        }
        auto role_conflict_input = chunk_input;
        ee_ida::s_replacement_range role_conflict_walk{};
        role_conflict_walk.entry = 0x1108;
        role_conflict_walk.members = {0x1108, 0x110c};
        role_conflict_walk.member_observations = {
            {0x1108, true, false, 0x9108}, {0x110c, false, true, 0x910c}};
        role_conflict_walk.control = {{0x1108, 0x110c, true, {}}};
        role_conflict_input.candidates = {first_walk, role_conflict_walk};
        const auto role_conflict_chunks = ee_ida::partition_walk_chunks(role_conflict_input);
        if (role_conflict_chunks ||
            role_conflict_chunks.error() != ee_ida::e_chunk_partition_error::role_conflict)
        {
            return 107;
        }
        ee_ida::s_replacement_plan contiguous_chunk_input{};
        contiguous_chunk_input.candidates = {role_conflict_walk};
        const auto contiguous_chunks = ee_ida::partition_walk_chunks(contiguous_chunk_input);
        if (!contiguous_chunks || contiguous_chunks->chunks.size() != 1 ||
            contiguous_chunks->chunks.front().linked != ee_ida::s_idb_range{0x1108, 0x1110})
        {
            return 108;
        }
        auto incomplete_chunk_input = chunk_input;
        incomplete_chunk_input.candidates.back().control.pop_back();
        const auto incomplete_chunks = ee_ida::partition_walk_chunks(incomplete_chunk_input);
        if (incomplete_chunks ||
            incomplete_chunks.error() != ee_ida::e_chunk_partition_error::incomplete_walk)
        {
            return 101;
        }
        const auto partial_chunk_fixture = ee_ida::partition_walk_chunks(incomplete_chunk_input,
            ee_ida::max_plan_rows, true);
        if (!partial_chunk_fixture ||
            partial_chunk_fixture->incomplete_entries != std::vector<std::uint32_t>{0x1040} ||
            partial_chunk_fixture->chunks.back().parents != std::vector<std::uint32_t>{0x1000, 0x1040})
        {
            return 109;
        }
        const auto partial_chunk_fixture_review = ee_ida::review_selected_chunks(incomplete_chunk_input,
            *partial_chunk_fixture, *partition_fixture_coverage, 0x1000);
        if (!partial_chunk_fixture_review || partial_chunk_fixture_review->rows.size() != 2 ||
            std::any_of(partial_chunk_fixture_review->rows.begin(), partial_chunk_fixture_review->rows.end(),
                [](const auto& item)
                {
                    return item.shape != ee_ida::e_candidate_chunk_shape::partial_membership;
                }))
        {
            return 110;
        }
        auto empty_peer_fixture = chunk_input;
        empty_peer_fixture.candidates.back().members.clear();
        empty_peer_fixture.candidates.back().member_observations.clear();
        empty_peer_fixture.candidates.back().control.clear();
        const auto empty_peer_partition = ee_ida::partition_walk_chunks(empty_peer_fixture,
            ee_ida::max_plan_rows, true);
        if (!empty_peer_partition ||
            empty_peer_partition->incomplete_entries != std::vector<std::uint32_t>{0x1040} ||
            empty_peer_partition->chunks.back().parents != std::vector<std::uint32_t>{0x1000} ||
            ee_ida::partition_walk_chunks(broken_chunk_input, ee_ida::max_plan_rows, true))
        {
            return 111;
        }
        auto conflicting_walk = second_walk;
        conflicting_walk.member_observations.back().mapped = 0xa000;
        if (ee_ida::classify_overlap_shape(first_walk, conflicting_walk).kind != shape_kind::conflicting)
        {
            return 92;
        }
        auto incomplete_control = second_walk;
        incomplete_control.control.pop_back();
        if (ee_ida::classify_overlap_shape(first_walk, incomplete_control).kind != shape_kind::incomplete)
        {
            return 93;
        }
        auto cyclic_left = first_walk;
        auto cyclic_right = second_walk;
        for (auto* candidate : {&cyclic_left, &cyclic_right})
        {
            candidate->control.back().exact_return = false;
            candidate->control.back().successors = {{0x1100, edge_kind::taken, true, true}};
        }
        if (ee_ida::classify_overlap_shape(cyclic_left, cyclic_right).kind != shape_kind::unresolved)
        {
            return 94;
        }
    }
    std::cout << "Structured shared-exit and alternate-entry evidence controls passed\n";
    {
        const auto missing_chunk = ee_ida::boundary_observation(
            ee_ida::observe_database(0x9004, 0x9000, {}, ee_ida::e_database_item::code));
        if (missing_chunk.complete || ee_ida::belongs_to(missing_chunk, 0x9000))
        {
            return 102;
        }
    }
    std::cout << "Read-only candidate chunk partition and missing-chunk controls passed\n";
    {
        using gap_status = ee_ida::e_data_gap_status;
        ee_ida::s_owner_coverage data_gap_fixture{};
        data_gap_fixture.chunks.push_back({{{0xa000, 0xa010}, true, {0xa000}, 0xa000},
            12, {{0xa004, 0xa008}}});
        const auto data_gap_observer = [](std::uint64_t address)
            -> std::optional<ee_ida::s_data_gap_byte>
        {
            return ee_ida::s_data_gap_byte{0xa004, 4, std::uint8_t{0x42},
                address - 0xa000, 0xa000, 0xa000, address == 0xa004, true, true};
        };
        const auto data_gap_result = ee_ida::inspect_data_gap_items(data_gap_fixture, data_gap_observer);
        if (!data_gap_result.complete || data_gap_result.examined_bytes != 4 ||
            data_gap_result.items.size() != 1 ||
            data_gap_result.items.front().status != gap_status::observed_data)
        {
            return 114;
        }
        const auto changed_data_gap = [&](std::uint64_t address)
        {
            auto state = data_gap_observer(address);
            state->original_match = address != 0xa006;
            return state;
        };
        if (ee_ida::inspect_data_gap_items(data_gap_fixture, changed_data_gap).items.front().status !=
            gap_status::mapping_mismatch ||
            ee_ida::inspect_data_gap_items(data_gap_fixture, data_gap_observer, 3).complete)
        {
            return 115;
        }
        auto crossing_data_gap = data_gap_fixture;
        crossing_data_gap.chunks.front().gaps.front().end = 0xa007;
        if (ee_ida::inspect_data_gap_items(crossing_data_gap, data_gap_observer).items.front().status !=
            gap_status::crosses_gap)
        {
            return 116;
        }
        auto shared_data_gap = data_gap_fixture;
        shared_data_gap.chunks.front().chunk.owners.push_back(0xa020);
        if (ee_ida::inspect_data_gap_items(shared_data_gap, data_gap_observer).items.front().status !=
            gap_status::shared_owner)
        {
            return 117;
        }
        const auto missing_data_gap = [&](std::uint64_t address)
        {
            auto state = data_gap_observer(address);
            if (address == 0xa005)
            {
                state->value.reset();
            }
            return state;
        };
        if (ee_ida::inspect_data_gap_items(data_gap_fixture, missing_data_gap).items.front().status !=
            gap_status::unavailable)
        {
            return 118;
        }
    }
    std::cout << "Embedded data item extent, mapping and budget controls passed\n";
    {
        ee_ida::s_data_gap_report data_snapshot_fixture{};
        data_snapshot_fixture.items = {
            {{0xb004, 0xb008}, ee_ida::e_data_gap_status::observed_data, 4},
            {{0xb008, 0xb00c}, ee_ida::e_data_gap_status::crosses_gap, {}}};
        const auto data_snapshot_observe = [](std::uint64_t address, ee_ida::s_idb_range)
            -> std::optional<ee_ida::s_data_snapshot_byte>
        {
            ee_ida::s_data_snapshot_byte state{};
            state.ea = address;
            state.offset = address - 0xb000;
            state.value = 0x42;
            if (address == 0xb005)
            {
                state.comment = "interior comment";
            }
            return state;
        };
        const auto data_snapshot_xrefs = [](std::uint64_t address, bool incoming, const auto& visit)
        {
            if (incoming && address == 0xb006)
            {
                return visit(ee_ida::s_metadata_xref{0xc000, address, false, true, 1});
            }
            if (!incoming && address == 0xb005)
            {
                return visit(ee_ida::s_metadata_xref{address, 0xc004, false, false, 2});
            }
            return true;
        };
        const auto data_snapshot_idle = [] { return true; };
        const auto data_snapshot_result = ee_ida::capture_data_gap_snapshot(data_snapshot_fixture,
            data_snapshot_observe, data_snapshot_xrefs, data_snapshot_idle);
        if (!data_snapshot_result || data_snapshot_result->items.size() != 1 ||
            data_snapshot_result->skipped_items != 1 ||
            data_snapshot_result->items.front().bytes.size() != 4 ||
            data_snapshot_result->items.front().bytes[1].comment != "interior comment" ||
            data_snapshot_result->references.size() != 2)
        {
            return 119;
        }
        using data_review_kind = ee_ida::e_data_preservation_review;
        using data_change_kind = ee_ida::e_data_preservation_change;
        ee_ida::s_owner_coverage preservation_data_coverage{};
        preservation_data_coverage.chunks.push_back({
            {{0xb000, 0xb010}, true, {0xb000}, 0xb000}, 12, {{0xb004, 0xb008}}});
        ee_ida::s_chunk_partition preservation_data_partition{};
        auto preservation_data_snapshot = *data_snapshot_result;
        if (ee_ida::review_data_preservation_scope(preservation_data_coverage,
                preservation_data_partition, preservation_data_snapshot) != data_review_kind::incomplete_inventory)
        {
            return 123;
        }
        preservation_data_snapshot.skipped_items = 0;
        if (ee_ida::review_data_preservation_scope(preservation_data_coverage,
                preservation_data_partition, preservation_data_snapshot) != data_review_kind::observed_scope ||
            ee_ida::compare_data_preservation(preservation_data_snapshot,
                preservation_data_snapshot) != data_change_kind::unchanged)
        {
            return 124;
        }
        auto preservation_data_conflict = preservation_data_partition;
        ee_ida::s_candidate_chunk preservation_data_run{};
        preservation_data_run.mapped = {0xb006, 0xb00a};
        preservation_data_conflict.chunks.push_back(preservation_data_run);
        if (ee_ida::review_data_preservation_scope(preservation_data_coverage,
                preservation_data_conflict, preservation_data_snapshot) != data_review_kind::code_overlap)
        {
            return 125;
        }
        auto preservation_data_changed = preservation_data_snapshot;
        preservation_data_changed.items.front().bytes[1].typed = true;
        if (ee_ida::review_data_preservation_scope(preservation_data_coverage,
                preservation_data_partition, preservation_data_changed) != data_review_kind::unsupported_type ||
            ee_ida::compare_data_preservation(preservation_data_snapshot,
                preservation_data_changed) != data_change_kind::bytes_or_metadata)
        {
            return 126;
        }
        preservation_data_changed = preservation_data_snapshot;
        preservation_data_changed.references.front().code = true;
        if (ee_ida::review_data_preservation_scope(preservation_data_coverage,
                preservation_data_partition, preservation_data_changed) != data_review_kind::code_reference ||
            ee_ida::compare_data_preservation(preservation_data_snapshot,
                preservation_data_changed) != data_change_kind::references)
        {
            return 127;
        }
        preservation_data_changed = preservation_data_snapshot;
        preservation_data_changed.items.clear();
        if (ee_ida::review_data_preservation_scope(preservation_data_coverage,
                preservation_data_partition, preservation_data_changed) != data_review_kind::invalid_scope ||
            ee_ida::compare_data_preservation(preservation_data_snapshot,
                preservation_data_changed) != data_change_kind::item_layout)
        {
            return 128;
        }
        preservation_data_partition.incomplete_entries.push_back(0x1000);
        if (ee_ida::review_data_preservation_scope(preservation_data_coverage,
                preservation_data_partition, preservation_data_snapshot) != data_review_kind::incomplete_partition)
        {
            return 129;
        }
        const auto data_snapshot_modified = [&](std::uint64_t address, ee_ida::s_idb_range bounds)
        {
            auto state = data_snapshot_observe(address, bounds);
            if (address == 0xb005)
            {
                state->comment = "modified comment";
            }
            return state;
        };
        const auto data_snapshot_second = ee_ida::capture_data_gap_snapshot(data_snapshot_fixture,
            data_snapshot_modified, data_snapshot_xrefs, data_snapshot_idle);
        if (!data_snapshot_second || *data_snapshot_second == *data_snapshot_result)
        {
            return 120;
        }
        if (ee_ida::capture_data_gap_snapshot(data_snapshot_fixture, data_snapshot_observe,
                data_snapshot_xrefs, data_snapshot_idle, 3) ||
            ee_ida::capture_data_gap_snapshot(data_snapshot_fixture, data_snapshot_observe,
                data_snapshot_xrefs, data_snapshot_idle, 4, 1) ||
            ee_ida::capture_data_gap_snapshot(data_snapshot_fixture, data_snapshot_observe,
                data_snapshot_xrefs, data_snapshot_idle, 4, 2, 1) ||
            ee_ida::capture_data_gap_snapshot(data_snapshot_fixture, data_snapshot_observe,
                data_snapshot_xrefs, [] { return false; }))
        {
            return 121;
        }
        const auto data_snapshot_wrong_offset = [&](std::uint64_t address, ee_ida::s_idb_range bounds)
        {
            auto state = data_snapshot_observe(address, bounds);
            if (address == 0xb007)
            {
                ++state->offset;
            }
            return state;
        };
        if (ee_ida::capture_data_gap_snapshot(data_snapshot_fixture, data_snapshot_wrong_offset,
                data_snapshot_xrefs, data_snapshot_idle))
        {
            return 122;
        }
    }
    std::cout << "Embedded data byte metadata and directional reference controls passed\n";
    {
        using frame_inventory_kind = ee_ida::e_frame_inventory_status;
        ee_ida::s_owner_coverage frame_inventory_coverage{};
        frame_inventory_coverage.chunks.push_back({
            {{0xd000, 0xd020}, true, {0xd000}, 0xd000}, 32, {}});
        ee_ida::s_frame_inventory frame_inventory_fixture{};
        frame_inventory_fixture.owner = 0xd000;
        if (ee_ida::validate_frame_inventory(frame_inventory_fixture, frame_inventory_coverage) !=
            frame_inventory_kind::observed)
        {
            return 130;
        }
        frame_inventory_fixture.frame_id = 1;
        frame_inventory_fixture.frame_type = "synthetic";
        frame_inventory_fixture.total_bytes = 32;
        frame_inventory_fixture.locals = 16;
        frame_inventory_fixture.saved = 8;
        frame_inventory_fixture.parts = {{{0, 16}, {16, 24}, {24, 24}, {24, 32}}};
        frame_inventory_fixture.members.push_back({0, 32, 0, "local", "comment", false, false, false});
        frame_inventory_fixture.points = {{0xd004, -24}, {0xd020, 0}};
        frame_inventory_fixture.regvars.push_back({{0xd000, 0xd010}, "s0", "object", ""});
        if (ee_ida::validate_frame_inventory(frame_inventory_fixture, frame_inventory_coverage) !=
            frame_inventory_kind::observed ||
            ee_ida::validate_frame_inventory(frame_inventory_fixture, frame_inventory_coverage, 3) !=
                frame_inventory_kind::work_limit)
        {
            return 131;
        }
        auto frame_inventory_changed = frame_inventory_fixture;
        frame_inventory_changed.members.front().size_bits = 257;
        if (ee_ida::validate_frame_inventory(frame_inventory_changed, frame_inventory_coverage) !=
            frame_inventory_kind::invalid_layout)
        {
            return 132;
        }
        frame_inventory_changed = frame_inventory_fixture;
        frame_inventory_changed.points.back().ea = 0xd024;
        if (ee_ida::validate_frame_inventory(frame_inventory_changed, frame_inventory_coverage) !=
            frame_inventory_kind::invalid_scope)
        {
            return 133;
        }
        frame_inventory_changed = frame_inventory_fixture;
        frame_inventory_changed.frame_id.reset();
        if (ee_ida::validate_frame_inventory(frame_inventory_changed, frame_inventory_coverage) !=
            frame_inventory_kind::inconsistent_frame ||
            ee_ida::validate_frame_inventory(frame_inventory_fixture, frame_inventory_coverage,
                ee_ida::max_frame_inventory_rows, 2) != frame_inventory_kind::work_limit)
        {
            return 134;
        }
        frame_inventory_changed = frame_inventory_fixture;
        frame_inventory_changed.points.front().cumulative_delta = -32;
        if (frame_inventory_changed == frame_inventory_fixture)
        {
            return 135;
        }
    }
    std::cout << "Frame inventory layout, SP observations and limits passed\n";
    {
        ee_ida::s_owner_coverage candidate_frame_coverage{};
        candidate_frame_coverage.chunks.push_back({
            {{0xe000, 0xe020}, true, {0xe000}, 0xe000}, 32, {}});
        ee_ida::s_frame_inventory candidate_frame_fixture{};
        candidate_frame_fixture.owner = 0xe000;
        candidate_frame_fixture.points = {{0xe004, -16}, {0xe008, -16}, {0xe00c, -16}, {0xe010, 0}};
        candidate_frame_fixture.labels = {{0xe004, "private"}, {0xe00c, "shared"}};
        candidate_frame_fixture.regvars = {{{0xe004, 0xe014}, "s0", "value", ""}};
        ee_ida::s_chunk_partition candidate_frame_partition{};
        ee_ida::s_candidate_chunk candidate_frame_private{}, candidate_frame_shared{};
        candidate_frame_private.mapped = {0xe000, 0xe008};
        candidate_frame_private.parents = {0x1000};
        candidate_frame_shared.mapped = {0xe008, 0xe010};
        candidate_frame_shared.parents = {0x1000, 0x2000};
        candidate_frame_partition.chunks = {candidate_frame_private, candidate_frame_shared};
        using frame_scope_kind = ee_ida::e_frame_scope_review;
        const auto candidate_frame_result = ee_ida::inspect_candidate_frame_scope(candidate_frame_fixture,
            candidate_frame_coverage, candidate_frame_partition, 0x1000);
        if (!candidate_frame_result || candidate_frame_result->exclusive_points != 1 ||
            candidate_frame_result->shared_points != 1 || candidate_frame_result->boundary_points != 2 ||
            candidate_frame_result->exclusive_labels != 1 || candidate_frame_result->shared_labels != 1 ||
            candidate_frame_result->intersecting_regvars != 1 || candidate_frame_result->crossing_regvars != 1 ||
            candidate_frame_result->shared_regvars != 1 || candidate_frame_result->review != frame_scope_kind::stack_points)
        {
            return 136;
        }
        candidate_frame_partition.incomplete_entries.push_back(0x2000);
        const auto candidate_frame_partial = ee_ida::inspect_candidate_frame_scope(candidate_frame_fixture,
            candidate_frame_coverage, candidate_frame_partition, 0x1000);
        if (!candidate_frame_partial || candidate_frame_partial->review != frame_scope_kind::incomplete_evidence ||
            ee_ida::inspect_candidate_frame_scope(candidate_frame_fixture,
                candidate_frame_coverage, candidate_frame_partition, 0x1000, 2))
        {
            return 137;
        }
        candidate_frame_fixture.labels.back().ea = 0xe020;
        if (ee_ida::inspect_candidate_frame_scope(candidate_frame_fixture,
                candidate_frame_coverage, candidate_frame_partition, 0x1000))
        {
            return 138;
        }
        candidate_frame_fixture.labels.clear();
        candidate_frame_fixture.points.clear();
        candidate_frame_fixture.regvars.clear();
        candidate_frame_partition.incomplete_entries.clear();
        const auto candidate_frame_empty = ee_ida::inspect_candidate_frame_scope(candidate_frame_fixture,
            candidate_frame_coverage, candidate_frame_partition, 0x1000);
        if (!candidate_frame_empty || candidate_frame_empty->review != frame_scope_kind::no_observed_frame_metadata)
        {
            return 139;
        }
    }
    std::cout << "Candidate frame scope, boundary and local label controls passed\n";
    {
        ee_ida::s_owner_coverage stack_fixture_coverage{};
        stack_fixture_coverage.chunks.push_back({
            {{0xf000, 0xf010}, true, {0xf000}, 0xf000}, 16, {}});
        ee_ida::s_frame_inventory stack_fixture_frame{};
        stack_fixture_frame.owner = 0xf000;
        ee_ida::s_chunk_partition stack_fixture_partition{};
        ee_ida::s_candidate_chunk stack_fixture_run{};
        stack_fixture_run.mapped = {0xf004, 0xf00c};
        stack_fixture_run.parents = {0x1000, 0x2000};
        stack_fixture_run.words = {{0x1004, true, false, 0xf004}, {0x1008, false, true, 0xf008}};
        stack_fixture_partition.chunks.push_back(stack_fixture_run);
        const auto stack_fixture_observe = [](std::uint64_t owner, std::uint64_t address)
            -> std::optional<ee_ida::s_stack_word_state>
        {
            if (owner != 0xf000)
            {
                return std::nullopt;
            }
            return address == 0xf004 ? ee_ida::s_stack_word_state{-16, -16, 0, 2} :
                ee_ida::s_stack_word_state{};
        };
        const auto stack_fixture_idle = [] { return true; };
        const auto stack_fixture_result = ee_ida::observe_candidate_stack(stack_fixture_coverage,
            stack_fixture_partition, 0xf000, 0x1000, stack_fixture_observe, stack_fixture_idle);
        using stack_compare_kind = ee_ida::e_frame_preservation_change;
        if (!stack_fixture_result || stack_fixture_result->words.size() != 2 ||
            stack_fixture_result->missing != 0 || stack_fixture_result->nonzero != 1 ||
            stack_fixture_result->marked != 1 || stack_fixture_result->shared_marked != 1 ||
            ee_ida::compare_frame_preservation(stack_fixture_frame, stack_fixture_frame,
                *stack_fixture_result, *stack_fixture_result) != stack_compare_kind::unchanged)
        {
            return 140;
        }
        auto stack_fixture_changed = *stack_fixture_result;
        stack_fixture_changed.words.front().state->effective = -32;
        if (ee_ida::compare_frame_preservation(stack_fixture_frame, stack_fixture_frame,
                *stack_fixture_result, stack_fixture_changed) != stack_compare_kind::stack_observations)
        {
            return 141;
        }
        stack_fixture_changed = *stack_fixture_result;
        stack_fixture_changed.words.front().state.reset();
        if (ee_ida::compare_frame_preservation(stack_fixture_frame, stack_fixture_frame,
                *stack_fixture_result, stack_fixture_changed) != stack_compare_kind::incomplete_scope)
        {
            return 142;
        }
        auto stack_fixture_frame_changed = stack_fixture_frame;
        stack_fixture_frame_changed.labels.push_back({0xf004, "new_label"});
        if (ee_ida::compare_frame_preservation(stack_fixture_frame, stack_fixture_frame_changed,
                *stack_fixture_result, *stack_fixture_result) != stack_compare_kind::frame_metadata ||
            ee_ida::observe_candidate_stack(stack_fixture_coverage, stack_fixture_partition,
                0xf000, 0x1000, stack_fixture_observe, stack_fixture_idle, 1) ||
            ee_ida::observe_candidate_stack(stack_fixture_coverage, stack_fixture_partition,
                0xf000, 0x1000, stack_fixture_observe, [] { return false; }))
        {
            return 143;
        }
        stack_fixture_partition.incomplete_entries.push_back(0x2000);
        const auto stack_fixture_partial = ee_ida::observe_candidate_stack(stack_fixture_coverage,
            stack_fixture_partition, 0xf000, 0x1000, stack_fixture_observe, stack_fixture_idle);
        if (!stack_fixture_partial || stack_fixture_partial->complete_partition ||
            ee_ida::compare_frame_preservation(stack_fixture_frame, stack_fixture_frame,
                *stack_fixture_result, *stack_fixture_partial) != stack_compare_kind::incomplete_scope)
        {
            return 144;
        }
        stack_fixture_partition.chunks.front().words.back().mapped = 0xf00c;
        if (ee_ida::observe_candidate_stack(stack_fixture_coverage, stack_fixture_partition,
                0xf000, 0x1000, stack_fixture_observe, stack_fixture_idle))
        {
            return 145;
        }
    }
    std::cout << "Old-owner stack operand observations and frame comparison controls passed\n";
    return 0;
}
