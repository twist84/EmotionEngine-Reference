#include <ee_reference/discovery.hpp>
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

#include <array>
#include <fstream>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;

template<std::size_t t_size>
void put(std::array<std::uint8_t, t_size>& bytes, std::size_t offset,
         std::uint32_t value, unsigned width = 4)
{
    for (unsigned i = 0; i < width; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

std::array<std::uint8_t, 448> fixture()
{
    std::array<std::uint8_t, 448> bytes{};
    bytes[0] = 0x7f; bytes[1] = 'E'; bytes[2] = 'L'; bytes[3] = 'F';
    bytes[4] = 1; bytes[5] = 1; bytes[6] = 1;
    put(bytes, 16, 2, 2); put(bytes, 18, 8, 2); put(bytes, 20, 1);
    put(bytes, 24, 0x1000); put(bytes, 28, 52); put(bytes, 32, 116);
    put(bytes, 40, 52, 2); put(bytes, 42, 32, 2); put(bytes, 44, 1, 2);
    put(bytes, 46, 40, 2); put(bytes, 48, 4, 2); put(bytes, 50, 1, 2);
    put(bytes, 52, 1); put(bytes, 56, 320); put(bytes, 60, 0x1000);
    put(bytes, 68, 32); put(bytes, 72, 48); put(bytes, 76, 5); put(bytes, 80, 4);
    // String table.
    put(bytes, 160, 3); put(bytes, 172, 280); put(bytes, 176, 8);
    bytes[281] = 'f'; bytes[282] = 0xff; bytes[283] = 'x';
    // Executable allocated PROGBITS, matching the segment.
    put(bytes, 200, 1); put(bytes, 204, 6); put(bytes, 208, 0x1000);
    put(bytes, 212, 320); put(bytes, 216, 32);
    // Symbol table: null, function, alias, out-of-file function.
    put(bytes, 240, 2); put(bytes, 252, 368); put(bytes, 256, 64);
    put(bytes, 260, 1); put(bytes, 272, 16);
    for (unsigned i = 1; i < 4; ++i)
    {
        const auto p = 368u + i * 16u;
        put(bytes, p, 1); put(bytes, p + 4, i == 3 ? 0x1020u : 0x1008u);
        put(bytes, p + 8, i == 1 ? 8u : 0u);
        bytes[p + 12] = 2;
        put(bytes, p + 14, 2, 2);
    }
    put(bytes, 320, 0x0c000402u); // JAL 0x1008
    put(bytes, 324, 0x0c000408u); // JAL 0x1020, BSS only
    return bytes;
}

int main(int argc, char** argv)
{
    auto bytes = fixture();
    auto file = elf::c_file::open(bytes);
    if (!file)
    {
        return 1;
    }
    const auto result = a::discover_entries(*file, true);
    if (!result || result->entries.size() != 4 || result->rejected_entries != 1 ||
        result->rejected_calls != 1 || result->symbols_examined != 4 || result->words_examined != 8)
    {
        return 2;
    }
    if (result->entries[1].evidence != a::e_entry_evidence::direct_jal ||
        result->entries[1].source_pc != 0x1000u || result->entries[1].address != 0x1008u ||
        result->entries[2].size != 8u || result->entries[3].size ||
        result->entries[3].file_offset != 328u)
    {
        return 3;
    }
    a::s_discovery_limits limit{};
    limit.words = 7;
    if (a::discover_entries(*file, true, limit) ||
        a::map_executable(*file, 0x1020, 4) ||
        a::map_executable(*file, 0x1001, 4))
    {
        return 4;
    }
    if (argc == 2)
    {
        std::ofstream out(argv[1], std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!out)
        {
            return 5;
        }
    }
    else if (argc != 1)
    {
        return 6;
    }
    // Non-executable overlapping memory invalidates otherwise executable mapping.
    put(bytes, 44, 2, 2); put(bytes, 84, 1); put(bytes, 88, 352);
    put(bytes, 92, 0x1008); put(bytes, 100, 0); put(bytes, 104, 4);
    put(bytes, 108, 4);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 7;
    }
    const auto ambiguous = a::map_executable(*file, 0x1008, 4);
    if (ambiguous || ambiguous.error() != a::e_mapping_error::ambiguous)
    {
        return 8;
    }
    // Separate synthetic mapped section: stack frame, then a leaf
    // after a return. Neither changes legacy entry/JAL observations.
    bytes = fixture();
    put(bytes, 320, 0x27bdffe0u); // ADDIU SP,SP,-32
    put(bytes, 324, 0xffbf0010u); // SD RA,16(SP)
    put(bytes, 328, 0x03e00008u);
    put(bytes, 332, 0);
    put(bytes, 336, 0x24820001u); // ADDIU V0,A0,1
    put(bytes, 340, 0x03e00008u);
    put(bytes, 344, 0);
    put(bytes, 348, 0x27bdfff0u); // truncated frame
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 9;
    }
    const auto patterns = a::discover_entry_patterns(*file);
    if (!patterns || patterns->words_examined != 8 || patterns->entries.size() != 2 ||
        patterns->entries[0].evidence != a::e_entry_evidence::stack_frame ||
        patterns->entries[0].address != 0x1000u || patterns->entries[0].source_pc != 0x1004u ||
        patterns->entries[1].evidence != a::e_entry_evidence::leaf_return ||
        patterns->entries[1].address != 0x1010u || patterns->entries[1].source_pc != 0x1014u)
    {
        return 10;
    }
    limit.words = 8;
    limit.entries = 1;
    if (a::discover_entry_patterns(*file, limit))
    {
        return 11;
    }
    limit.entries = 10;
    limit.mapping_work = 0;
    if (a::discover_entry_patterns(*file, limit))
    {
        return 12;
    }
    // Out-of-frame save, leaf RA clobber and truncated frame.
    put(bytes, 324, 0xffbf0020u);
    put(bytes, 336, 0x249f0001u);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 13;
    }
    // Allocation in a branch delay slot cannot seed a frame.
    put(bytes, 320, 0x10000002u);
    put(bytes, 324, 0x27bdffe0u);
    put(bytes, 328, 0xffbf0010u);
    put(bytes, 332, 0x2f746573u);
    put(bytes, 336, 0x742e6269u);
    put(bytes, 340, 0x0000006eu);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 14;
    }
    // RA save after a distinct callee-saved store and an intervening NOP.
    bytes = fixture();
    put(bytes, 320, 0x27bdffc0u);
    put(bytes, 324, 0xffb00020u);
    put(bytes, 328, 0);
    put(bytes, 332, 0x7fbf0030u);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 16;
    }
    const auto deferred_save = a::discover_entry_patterns(*file);
    if (!deferred_save || deferred_save->entries.size() != 1 ||
        deferred_save->entries[0].source_pc != 0x100cu)
    {
        return 17;
    }
    // Disallow overlapping stores, duplicate saves and arbitrary arithmetic.
    for (const auto bad : {0xffb00030u, 0xffb00020u, 0x27bd0010u})
    {
        put(bytes, 324, 0xffb00020u);
        put(bytes, 328, bad);
        file = elf::c_file::open(bytes);
        if (!file || !a::discover_entry_patterns(*file) ||
            !a::discover_entry_patterns(*file)->entries.empty())
        {
            return 18;
        }
    }
    // Also reject an overlapping store to a distinct register.
    put(bytes, 328, 0xffb10030u);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) ||
        !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 19;
    }
    // Interleaved setup may write a callee-saved register only after
    // its distinct save. Normal conditional delay RA saves are valid
    // structural observations, unlike likely or linking branches.
    bytes = fixture();
    put(bytes, 320, 0x27bdffe0u);
    put(bytes, 324, 0xffb00000u);
    put(bytes, 328, 0x3c100044u);
    put(bytes, 332, 0x8e020000u);
    put(bytes, 336, 0x14400001u);
    put(bytes, 340, 0xffbf0010u);
    file = elf::c_file::open(bytes);
    const auto interleaved = file ? a::discover_entry_patterns(*file) :
        std::expected<a::s_entry_candidates, a::e_discovery_error>{std::unexpected(a::e_discovery_error::unsupported_file)};
    if (!interleaved || interleaved->entries.size() != 1 || interleaved->entries[0].source_pc != 0x1014u)
    {
        return 56;
    }
    for (const auto bad : {0x3c110044u, 0x27bd0010u, 0x8fbf0000u, 0xae020000u})
    {
        put(bytes, 328, bad);
        file = elf::c_file::open(bytes);
        if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
        {
            return 57;
        }
    }
    put(bytes, 328, 0x3c100044u);
    for (const auto bad_branch : {0x54400001u, 0x0c000406u, 0x08000406u})
    {
        put(bytes, 336, bad_branch);
        file = elf::c_file::open(bytes);
        if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
        {
            return 58;
        }
    }
    // Overlapping sections do not supply pattern evidence.
    put(bytes, 320, 0x67bdffe0u);
    put(bytes, 324, 0x7fbf0010u);
    put(bytes, 44, 2, 2); put(bytes, 84, 1); put(bytes, 88, 352);
    put(bytes, 92, 0x1008); put(bytes, 100, 0); put(bytes, 104, 4);
    put(bytes, 108, 4);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 15;
    }
    // Replace the symbol table with a mapped non-executable data section.
    // The containing PT_LOAD is executable; section flags remain distinct.
    bytes = fixture();
    put(bytes, 68, 48);
    put(bytes, 240, 1); put(bytes, 244, 2); put(bytes, 248, 0x1020);
    put(bytes, 252, 352); put(bytes, 256, 16); put(bytes, 260, 0); put(bytes, 272, 0);
    put(bytes, 320, 0x24820001u);
    put(bytes, 324, 0x03e00008u);
    put(bytes, 328, 0);
    put(bytes, 352, 0x1000); put(bytes, 356, 0x1004);
    put(bytes, 360, 0x1000); put(bytes, 364, 0x1008);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 20;
    }
    const auto pointers = a::discover_pointer_entries(*file);
    if (!pointers || pointers->entries.size() != 3 || pointers->pointer_runs != 1 ||
        pointers->selector_rejected != 1 || pointers->words_examined != 4 ||
        pointers->entries[1].source_file_offset != 356u ||
        pointers->entries[1].target_file_offset != 324u ||
        pointers->entries[1].source_section != 3u ||
        pointers->entries[1].run_address != 0x1020u || pointers->entries[1].run_words != 3u)
    {
        return 21;
    }
    a::s_discovery_limits pointer_limits{};
    pointer_limits.words = 3;
    if (a::discover_pointer_entries(*file, pointer_limits))
    {
        return 22;
    }
    pointer_limits.words = 4;
    pointer_limits.entries = 2;
    if (a::discover_pointer_entries(*file, pointer_limits))
    {
        return 23;
    }
    pointer_limits.entries = 4;
    pointer_limits.mapping_work = 2;
    if (a::discover_pointer_entries(*file, pointer_limits))
    {
        return 24;
    }
    put(bytes, 356, 0x1000);
    file = elf::c_file::open(bytes);
    const auto repeated = file ? a::discover_pointer_entries(*file) :
        std::expected<a::s_pointer_entries, a::e_discovery_error>{std::unexpected(a::e_discovery_error::unsupported_file)};
    if (!repeated || repeated->entries.size() != 3 || repeated->pointer_runs != 0)
    {
        return 25;
    }
    // Section/segment offset mismatch refuses the source.
    put(bytes, 252, 356);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 26;
    }
    const auto mismatched = a::discover_pointer_entries(*file);
    if (!mismatched || !mismatched->entries.empty() || mismatched->sections_rejected != 1)
    {
        return 27;
    }
    // Three fixed-stride rows, with nonpointer metadata between slots.
    put(bytes, 252, 352); put(bytes, 256, 24);
    put(bytes, 68, 56); put(bytes, 72, 56);
    put(bytes, 352, 0x1000); put(bytes, 356, 1);
    put(bytes, 360, 0x1004); put(bytes, 364, 3);
    put(bytes, 368, 0x1000); put(bytes, 372, 5);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 28;
    }
    const auto families = a::discover_pointer_entries(*file);
    if (!families || families->entries.size() != 3 || families->pointer_runs != 0 ||
        families->families.size() != 1 || families->families[0].first_slot != 0x1020u ||
        families->families[0].first_file_offset != 352u ||
        families->families[0].stride_bytes != 8u || families->families[0].rows != 3u)
    {
        return 29;
    }
    // A missing middle slot must not be bridged as a three-row family.
    put(bytes, 360, 0x1001);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 30;
    }
    const auto broken = a::discover_pointer_entries(*file);
    if (!broken || broken->entries.size() != 2 || !broken->families.empty())
    {
        return 31;
    }
    // Audit a JAL into an embedded path, a JAL into a data section and
    // pointer corroboration without dropping the original observations.
    put(bytes, 320, 0x0c000404u);
    put(bytes, 324, 0x0c000408u);
    put(bytes, 328, 0);
    put(bytes, 332, 0);
    constexpr std::string_view path_text = "asset/test.bin";
    for (std::size_t i = 0; i < path_text.size(); ++i)
    {
        bytes[336 + i] = static_cast<std::uint8_t>(path_text[i]);
    }
    bytes[350] = 0; bytes[351] = 0;
    put(bytes, 352, 0x1010); put(bytes, 356, 1);
    put(bytes, 360, 0x1000); put(bytes, 364, 3);
    put(bytes, 368, 0x1010); put(bytes, 372, 5);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 32;
    }
    const auto audit = a::audit_entry_candidates(*file);
    if (!audit || audit->records.size() != 3 || audit->retained != 1 ||
        audit->withheld != 2 || audit->conflicts != 0 ||
        audit->records[1].address != 0x1010u || audit->records[1].path_bytes != 14u ||
        audit->records[1].calls != 1 || audit->records[1].pointers != 2 ||
        audit->records[1].family_memberships != 2 ||
        audit->records[2].data_sections != 1 ||
        audit->records[2].disposition != a::e_entry_disposition::withhold_data_hint)
    {
        return 33;
    }
    // An explicit ELF entry conflicting with the path must not be withheld.
    put(bytes, 24, 0x1010);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 34;
    }
    const auto conflict = a::audit_entry_candidates(*file);
    if (!conflict || conflict->conflicts != 1 || conflict->withheld != 1 ||
        conflict->records[1].disposition != a::e_entry_disposition::conflicting_evidence)
    {
        return 35;
    }
    // SDBZ-style WAX data and code share one allocated section.
    // The old scan must not change; the new policy retains source flags.
    bytes = fixture();
    put(bytes, 204, 7);
    put(bytes, 320, 0x24820001u);
    put(bytes, 324, 0x03e00008u);
    put(bytes, 328, 0);
    put(bytes, 332, 0x1000);
    put(bytes, 336, 0x1004);
    put(bytes, 340, 0x1000);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 36;
    }
    const auto normal = a::discover_pointer_entries(*file);
    const auto mixed = a::discover_pointer_entries(*file, {}, a::e_pointer_scan_policy::include_mixed_wax);
    if (!normal || !normal->entries.empty() || !mixed || mixed->entries.size() != 3 ||
        mixed->pointer_runs != 1 || mixed->entries[0].source_flags != 7u ||
        mixed->entries[0].source_address != 0x100cu)
    {
        return 37;
    }
    const auto wax_audit = a::audit_entry_candidates(*file, {}, a::e_pointer_scan_policy::include_mixed_wax);
    if (!wax_audit || wax_audit->records.size() != 3 ||
        wax_audit->records[0].mixed_pointers != 2 ||
        wax_audit->records[1].mixed_pointers != 1 || !wax_audit->records[1].pointer_only ||
        wax_audit->records[1].pointer_flow != a::e_pointer_flow_evidence::return_candidate ||
        wax_audit->pointer_returns != 1)
    {
        return 38;
    }
    // A pointer into an indirect transfer or exception is not proof of
    // data. Preserve it but keep the code-evidence classification weak.
    put(bytes, 324, 0x01000008u); // JR T0
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 39;
    }
    const auto indirect_audit = a::audit_entry_candidates(*file, {}, a::e_pointer_scan_policy::include_mixed_wax);
    if (!indirect_audit || indirect_audit->records[1].pointer_flow !=
        a::e_pointer_flow_evidence::unresolved_transfer || indirect_audit->pointer_unresolved != 1)
    {
        return 40;
    }
    put(bytes, 324, 0x0000000cu); // SYSCALL
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 41;
    }
    const auto stopped_audit = a::audit_entry_candidates(*file, {}, a::e_pointer_scan_policy::include_mixed_wax);
    if (!stopped_audit || stopped_audit->records[1].pointer_flow !=
        a::e_pointer_flow_evidence::incomplete_flow || stopped_audit->pointer_incomplete != 1 ||
        stopped_audit->records[1].pointer_boundaries.recognized_stop != 1 ||
        stopped_audit->records[1].pointer_boundaries.first_incomplete_pc != 0x1004u)
    {
        return 42;
    }
    // A return can coexist with several incomplete boundary reasons.
    a::s_ee_flow diagnostic{0x1000u, {}, {}};
    for (const auto boundary : {a::e_ee_boundary::stop, a::e_ee_boundary::missing,
        a::e_ee_boundary::missing_delay, a::e_ee_boundary::complex_delay, a::e_ee_boundary::indirect})
    {
        a::s_ee_flow_node node{};
        node.pc = 0x1000u + static_cast<std::uint32_t>(diagnostic.nodes.size()) * 4u;
        node.boundary = boundary;
        if (boundary == a::e_ee_boundary::stop)
        {
            node.word = 0x0000000cu;
        }
        if (boundary == a::e_ee_boundary::indirect)
        {
            node.word = 0x03e00008u;
        }
        diagnostic.nodes.push_back(node);
    }
    const auto reasons = a::observe_pointer_flow_boundaries(diagnostic);
    if (reasons.recognized_stop != 1 || reasons.stop_exception_effect != 1 ||
        reasons.missing != 1 || reasons.missing_delay != 1 ||
        reasons.complex_delay != 1 || reasons.returns != 1 || reasons.first_incomplete_pc != 0x1000u)
    {
        return 43;
    }
    // Three retained entries share a direct tail and a delay PC.
    bytes = fixture();
    put(bytes, 320, 0x08000404u); // J 0x1010
    put(bytes, 324, 0);
    put(bytes, 328, 0x08000404u);
    put(bytes, 332, 0);
    put(bytes, 336, 0x03e00008u);
    put(bytes, 340, 0);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 44;
    }
    a::s_entry_audit seeds;
    for (const auto pc : {0x1000u, 0x1008u, 0x1010u})
    {
        a::s_entry_audit_record item{};
        item.address = pc;
        seeds.records.push_back(item);
    }
    const auto relation = a::inspect_entry_relationships(*file, seeds);
    if (!relation || relation->walks.size() != 3 || relation->relations.size() != 2 ||
        relation->ordinary_pcs != 3 || relation->delay_pcs != 3 ||
        relation->shared_ordinary_pcs != 1 || relation->shared_delay_pcs != 1 ||
        relation->walks[0].thunk_target != 0x1010u ||
        relation->walks[1].thunk_target != 0x1010u || relation->walks[2].thunk_transfer)
    {
        return 45;
    }
    if (a::inspect_entry_relationships(*file, seeds, 256, 16000000, 1) ||
        a::inspect_entry_relationships(*file, seeds, 256, 0))
    {
        return 46;
    }
    const auto limited = a::inspect_entry_relationships(*file, seeds, 1);
    if (!limited || limited->node_limited != 2 || limited->ordinary_pcs != 1)
    {
        return 47;
    }
    // Register jump remains a thunk candidate without a guessed target.
    put(bytes, 320, 0x01000008u);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 48;
    }
    const auto stub = a::inspect_entry_relationships(*file, seeds);
    if (!stub || !stub->walks[0].thunk_indirect ||
        stub->walks[0].thunk_transfer != 0x1000u || stub->walks[0].thunk_target)
    {
        return 49;
    }
    // Static pointer load followed by JR; slot bytes are not runtime proof.
    bytes = fixture();
    put(bytes, 320, 0x3c080000u); // LUI T0,0
    put(bytes, 324, 0x8d081018u); // LW T0,0x1018(T0)
    put(bytes, 328, 0x01000008u);
    put(bytes, 332, 0);
    put(bytes, 336, 0x03e00008u);
    put(bytes, 340, 0);
    put(bytes, 344, 0x1010u);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 50;
    }
    const auto loaded = a::inspect_loaded_transfer(*file, 0x1000u);
    if (!loaded || loaded->load_pc != 0x1004u || loaded->jump_pc != 0x1008u ||
        loaded->link || loaded->slot.address != 0x1018u ||
        loaded->slot.entries[0].target != 0x1010u)
    {
        return 51;
    }
    const auto linked_stub = a::inspect_entry_relationships(*file, seeds);
    if (!linked_stub || linked_stub->walks[0].thunk_slot != 0x1018u ||
        linked_stub->walks[0].thunk_linked_raw != 0x1010u ||
        linked_stub->walks[0].thunk_linked_target != 0x1010u ||
        linked_stub->walks[0].thunk_target)
    {
        return 53;
    }
    a::s_indirect_evidence linked_evidence;
    linked_evidence.loads.push_back(*loaded);
    a::s_pointer_entries pointer_evidence;
    pointer_evidence.entries.push_back({2, 0, 0x1018u, 344u, 0x1010u, 0, 336u,
        0x03e00008u, 0x1018u, 3u, 7u});
    const auto correlation = a::audit_indirect_targets(linked_evidence, pointer_evidence, seeds);
    if (!correlation || correlation->records.size() != 1 || correlation->existing_entries != 1 ||
        correlation->retained_entries != 1 || correlation->additional_targets != 0 ||
        correlation->records[0].loaded_slots != 1 || correlation->records[0].raw_pointer_slots != 1 ||
        correlation->records[0].array_slots != 1 ||
        a::audit_indirect_targets(linked_evidence, pointer_evidence, seeds, 0))
    {
        return 54;
    }
    // A pointer to the same destination in another slot cannot corroborate the load.
    pointer_evidence.entries[0].source_address = 0x101cu;
    const auto unrelated = a::audit_indirect_targets(linked_evidence, pointer_evidence, seeds);
    if (!unrelated || unrelated->records[0].raw_pointer_slots != 0)
    {
        return 55;
    }
    put(bytes, 328, 0x01200008u); // Wrong source register.
    file = elf::c_file::open(bytes);
    if (!file || a::inspect_loaded_transfer(*file, 0x1000u))
    {
        return 52;
    }
    // An aligned tail stub with two address arguments and a mapped J.
    bytes = fixture();
    put(bytes, 320, 0x3c040055u);
    put(bytes, 324, 0x3c050000u);
    put(bytes, 328, 0x24842000u);
    put(bytes, 332, 0x24a5101cu);
    put(bytes, 336, 0x24060010u);
    put(bytes, 340, 0x08000407u);
    put(bytes, 344, 0x24070002u);
    put(bytes, 348, 0x03e00008u);
    file = elf::c_file::open(bytes);
    const auto tail = file ? a::discover_entry_patterns(*file) :
        std::expected<a::s_entry_candidates, a::e_discovery_error>{std::unexpected(a::e_discovery_error::unsupported_file)};
    if (!tail || tail->entries.size() != 1 || tail->entries[0].evidence != a::e_entry_evidence::tail_stub ||
        tail->entries[0].address != 0x1000u || tail->entries[0].source_pc != 0x1014u)
    {
        return 59;
    }
    const auto tail_audit = a::audit_entry_candidates(*file);
    if (!tail_audit || tail_audit->records[0].tail_stubs != 1)
    {
        return 60;
    }
    for (const auto bad : {0x24a51020u, 0x24a5101du, 0x24a4101cu})
    {
        put(bytes, 332, bad);
        file = elf::c_file::open(bytes);
        if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
        {
            return 61;
        }
    }
    put(bytes, 332, 0x24a5101cu);
    put(bytes, 340, 0x08000408u);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 62;
    }
    // Bounded memory leaf after an ordinary return and one NOP pad.
    bytes = fixture();
    put(bytes, 320, 0x24820001u);
    put(bytes, 324, 0x03e00008u);
    put(bytes, 328, 0);
    put(bytes, 332, 0);
    put(bytes, 336, 0x8c820010u);
    put(bytes, 340, 0x00021080u);
    put(bytes, 344, 0x03e00008u);
    put(bytes, 348, 0xaca20000u);
    file = elf::c_file::open(bytes);
    const auto memory_leaf = file ? a::discover_entry_patterns(*file) :
        std::expected<a::s_entry_candidates, a::e_discovery_error>{std::unexpected(a::e_discovery_error::unsupported_file)};
    if (!memory_leaf || memory_leaf->entries.size() != 2 ||
        memory_leaf->entries[1].evidence != a::e_entry_evidence::leaf_return ||
        memory_leaf->entries[1].address != 0x1010u || memory_leaf->entries[1].source_pc != 0x1018u)
    {
        return 63;
    }
    for (const auto bad : {0x8fb20000u, 0x8fa20000u, 0x8c9f0000u, 0x10000001u, 0xafa20000u})
    {
        put(bytes, 336, bad);
        file = elf::c_file::open(bytes);
        if (!file || !a::discover_entry_patterns(*file) || a::discover_entry_patterns(*file)->entries.size() != 1)
        {
            return 64;
        }
    }
    // Volatile setup before the frame and an observed saved argument-base
    // copy before a non-stack store. Preserve both entry hypotheses.
    bytes = fixture();
    put(bytes, 320, 0x3c020045u);
    put(bytes, 324, 0x27bdffe0u);
    put(bytes, 328, 0xffb20010u);
    put(bytes, 332, 0x00c0902du);
    put(bytes, 336, 0xae400000u);
    put(bytes, 340, 0xffbf0018u);
    file = elf::c_file::open(bytes);
    const auto prefix = file ? a::discover_entry_patterns(*file) :
        std::expected<a::s_entry_candidates, a::e_discovery_error>{std::unexpected(a::e_discovery_error::unsupported_file)};
    if (!prefix || prefix->entries.size() != 2 || prefix->entries[0].address != 0x1004u ||
        prefix->entries[1].address != 0x1000u || prefix->entries[1].source_pc != 0x1014u)
    {
        return 65;
    }
    for (const auto bad : {0x3c120045u, 0x00a0982du, 0x03a0902du})
    {
        put(bytes, 332, bad);
        file = elf::c_file::open(bytes);
        if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
        {
            return 66;
        }
    }
    // Reassignment invalidates the copied argument-base observation.
    put(bytes, 332, 0x00c0902du);
    put(bytes, 336, 0x26520004u);
    put(bytes, 340, 0xae400000u);
    put(bytes, 344, 0xffbf0018u);
    file = elf::c_file::open(bytes);
    if (!file || !a::discover_entry_patterns(*file) || !a::discover_entry_patterns(*file)->entries.empty())
    {
        return 67;
    }
    // Lexical identifier evidence is independent of existing data verdicts.
    constexpr std::array<std::uint8_t, 9> identifier{'A','b','c','d','_','1','2','3',0};
    constexpr std::array<std::uint8_t, 9> numeric{'A','1','2','3','4','5','6','7',0};
    constexpr std::array<std::uint8_t, 9> invalid{'A','b','c','d','/','1','2','3',0};
    if (a::observe_identifier_prefix(identifier) != 8u ||
        a::observe_identifier_prefix(std::span{identifier}.first(8)) ||
        a::observe_identifier_prefix(numeric) || a::observe_identifier_prefix(invalid))
    {
        return 68;
    }
    // Subcounts partition the two original stop counters.
    a::s_ee_flow stop_graph{0x1000u, {}, {}};
    for (const auto word : {0x0000000cu, 0x42000018u, 0x1ce10000u, 0x00000001u})
    {
        a::s_ee_flow_node node{};
        node.pc = 0x1000u + static_cast<std::uint32_t>(stop_graph.nodes.size()) * 4u;
        node.word = word;
        node.boundary = a::e_ee_boundary::stop;
        stop_graph.nodes.push_back(node);
    }
    const auto detailed = a::observe_pointer_flow_boundaries(stop_graph);
    if (detailed.stop_exception_effect != 1 || detailed.stop_system_context != 1 ||
        detailed.stop_transfer_fields != 1 || detailed.selector_unknown != 1 ||
        detailed.recognized_stop != 3 || detailed.unknown_selector != 1)
    {
        return 69;
    }
    // Small scalar evidence is not a disposition and requires a full mapping.
    bytes = fixture();
    for (std::size_t i = 0; i < 8u; ++i)
    {
        put(bytes, 320u + i * 4u, static_cast<std::uint32_t>(i + 1u));
    }
    file = elf::c_file::open(bytes);
    const auto scalar = file ? a::audit_entry_candidates(*file) :
        std::expected<a::s_entry_audit, a::e_discovery_error>{std::unexpected(a::e_discovery_error::unsupported_file)};
    if (!scalar || scalar->records[0].small_scalar_words != 8u ||
        scalar->records[0].disposition != a::e_entry_disposition::retain_candidate ||
        a::observe_small_scalar_prefix(std::span{bytes}.subspan(320, 28)))
    {
        return 70;
    }
    put(bytes, 348, 0x10000u);
    if (a::observe_small_scalar_prefix(std::span{bytes}.subspan(320, 32)))
    {
        return 71;
    }
    for (std::size_t i = 0; i < 8u; ++i)
    {
        put(bytes, 320u + i * 4u, 1u);
    }
    if (a::observe_small_scalar_prefix(std::span{bytes}.subspan(320, 32)))
    {
        return 72;
    }
    // Synthetic double load, unrelated setup, signed offsets and register copy.
    bytes = fixture();
    put(bytes, 320, 0x8c88fffcu);
    put(bytes, 324, 0x24070010u);
    put(bytes, 328, 0x01004825u);
    put(bytes, 332, 0x8d390020u);
    put(bytes, 336, 0x0320f809u);
    put(bytes, 340, 0);
    file = elf::c_file::open(bytes);
    if (!file)
    {
        return 90;
    }
    const auto object = a::scan_object_dispatch(*file);
    if (!object || object->sites.size() != 1 || object->sites[0].root_register != 4u ||
        object->sites[0].source_register != 25u || !object->sites[0].link ||
        object->sites[0].dependencies.size() != 3 ||
        object->sites[0].dependencies[0].offset != -4 ||
        object->sites[0].dependencies[1].load ||
        object->sites[0].dependencies[2].offset != 32)
    {
        return 91;
    }
    a::s_switch_scan_limits object_limits;
    object_limits.sites = 0;
    if (a::scan_object_dispatch(*file, object_limits) ||
        a::inspect_object_dispatch(std::span<const std::uint8_t>{bytes}.subspan(320, 23), 0x1000u, 4))
    {
        return 92;
    }
    // Intervening writes or transfers must not be skipped.
    for (const auto clobber : {0x24080001u, 0x10000001u, 0xad090000u})
    {
        put(bytes, 324, clobber);
        file = elf::c_file::open(bytes);
        if (!file)
        {
            return 93;
        }
        const auto rejected = a::scan_object_dispatch(*file);
        if (!rejected || !rejected->sites.empty())
        {
            return 94;
        }
    }
    {
        // A WAX section contains a linked pointer run and independent store/dispatch shapes.
        bytes = fixture();
        put(bytes, 204, 7); put(bytes, 68, 48); put(bytes, 216, 48);
        put(bytes, 320, 0x3c080000u); // LUI t0,0
        put(bytes, 324, 0x35081020u); // ORI t0,t0,0x1020
        put(bytes, 328, 0xac880004u); // SW t0,4(a0)
        put(bytes, 332, 0x8c990004u); // LW t9,4(a0)
        put(bytes, 336, 0x8f390004u); // LW t9,4(t9)
        put(bytes, 340, 0x03200008u); // JR t9
        put(bytes, 344, 0);
        put(bytes, 352, 0x1000); put(bytes, 356, 0x1004); put(bytes, 360, 0x1008);
        file = elf::c_file::open(bytes);
        if (!file)
        {
            return 95;
        }
        const auto vtables = a::scan_vtable_evidence(*file);
        if (!vtables || vtables->stores.size() != 1u || vtables->shapes.size() != 1u ||
            vtables->slots.size() != 1u || vtables->stores[0].run_address != 0x1020u ||
            vtables->stores[0].installation.receiver_offset != 4 ||
            vtables->slots[0].slot_address != 0x1024u || vtables->slots[0].linked_target != 0x1004u)
        {
            return 96;
        }
        // Same run but interior base: do not force the run start to be the table base.
        put(bytes, 324, 0x35081024u);
        file = elf::c_file::open(bytes);
        const auto interior = a::scan_vtable_evidence(*file);
        if (!interior || interior->slots.size() != 1u || interior->slots[0].linked_target != 0x1008u)
        {
            return 97;
        }
        // Exact offset mismatch and nonmatching run must not produce a slot.
        put(bytes, 328, 0xac880008u);
        file = elf::c_file::open(bytes);
        const auto mismatch = a::scan_vtable_evidence(*file);
        if (!mismatch || mismatch->stores.size() != 1u || !mismatch->slots.empty())
        {
            return 98;
        }
        put(bytes, 324, 0x35081030u);
        file = elf::c_file::open(bytes);
        const auto unrelated_vtable = a::scan_vtable_evidence(*file);
        if (!unrelated_vtable || !unrelated_vtable->stores.empty() || !unrelated_vtable->slots.empty() ||
            a::inspect_table_installation(std::span{bytes}.subspan(320, 11), 0x1000, 0))
        {
            return 99;
        }
        // Two independently mapped zero words before a run are retained as
        // raw prefix evidence, never assumed to be a particular ABI header.
        bytes = fixture();
        put(bytes, 204, 7); put(bytes, 68, 48); put(bytes, 216, 48);
        put(bytes, 320, 0x3c080000u);
        put(bytes, 324, 0x3508101cu);
        put(bytes, 328, 0xac880004u);
        put(bytes, 332, 0x8c990004u);
        put(bytes, 336, 0x8f390008u);
        put(bytes, 340, 0x03200008u);
        put(bytes, 356, 0x1000); put(bytes, 360, 0x1004); put(bytes, 364, 0x1008);
        file = elf::c_file::open(bytes);
        const auto prefixed = a::scan_vtable_evidence(*file);
        if (!prefixed || prefixed->stores.size() != 1u || prefixed->slots.size() != 1u ||
            prefixed->stores[0].prefix_words != std::vector<std::uint32_t>{0, 0} ||
            prefixed->stores[0].table_file_offset != 348u ||
            prefixed->stores[0].run_address != 0x1024u || prefixed->slots[0].linked_target != 0x1000u)
        {
            return 100;
        }
        put(bytes, 348, 1);
        file = elf::c_file::open(bytes);
        const auto bad_prefix = a::scan_vtable_evidence(*file);
        if (!bad_prefix || !bad_prefix->stores.empty())
        {
            return 101;
        }
        std::array<std::uint8_t, 20> vtable_store_words{};
        put(vtable_store_words, 0, 0x3c080001u); put(vtable_store_words, 4, 0x24060010u);
        put(vtable_store_words, 8, 0x2508fffcu); put(vtable_store_words, 12, 0xac870000u);
        put(vtable_store_words, 16, 0xac88fffcu);
        const auto store_slice = a::inspect_table_installation_at_store(vtable_store_words, 0x1000u, 4);
        if (!store_slice || store_slice->table_address != 0xfffcu ||
            store_slice->receiver_offset != -4 || store_slice->words.size() != 5u)
        {
            return 102;
        }
        for (const auto barrier : {0x24080001u, 0x10000001u, 0x0000000cu})
        {
            put(vtable_store_words, 12, barrier);
            if (a::inspect_table_installation_at_store(vtable_store_words, 0x1000u, 4))
            {
                return 103;
            }
        }
    }
    {
        std::vector<a::s_family_layout> family_layouts{
            {0x2000, 0x2008, 2, {0}, {0}, {{8, 0x1000}, {12, 0x1004}, {16, 0x1008}}},
            {0x2100, 0x2108, 2, {1}, {0}, {{8, 0x1000}, {12, 0x1004}, {16, 0x100c}}},
            {0x2200, 0x2208, 2, {2}, {4}, {{8, 0x1000}, {12, 0x1004}, {16, 0x1008}}},
            {0x2004, 0x2008, 2, {3}, {0}, {{8, 0x1010}, {12, 0x1010}, {16, 0x1010}}},
            {0x2300, 0x2308, 2, {4}, {0}, {{8, 0x1000}, {12, 0x1000}, {16, 0x1000}}}
        };
        const auto family_result = a::compare_vtable_layouts(family_layouts);
        if (!family_result || family_result->relations.size() != 1u ||
            family_result->relations[0].first != 0u || family_result->relations[0].second != 1u ||
            family_result->relations[0].shared_offsets != std::vector<std::uint32_t>{8, 12} ||
            family_result->relations[0].different_offsets != std::vector<std::uint32_t>{16} ||
            family_result->relations[0].distinct_shared != 2u)
        {
            return 104;
        }
        a::s_discovery_limits family_limits;
        family_limits.mapping_work = 0;
        if (a::compare_vtable_layouts(family_layouts, family_limits))
        {
            return 105;
        }
        // Interior aliases of one physical run are not independent layouts.
        family_layouts.resize(2);
        family_layouts[1].run_address = family_layouts[0].run_address;
        const auto family_alias = a::compare_vtable_layouts(family_layouts);
        if (!family_alias || !family_alias->relations.empty())
        {
            return 106;
        }
    }
    {
        // Writable linked slot with conflicting constants and an unknown store.
        bytes = fixture();
        put(bytes, 68, 48); put(bytes, 72, 52); put(bytes, 76, 7); put(bytes, 216, 48);
        put(bytes, 320, 0x3c080000u);
        put(bytes, 324, 0x8d08102cu);
        put(bytes, 328, 0x01000008u);
        put(bytes, 332, 0);
        put(bytes, 336, 0x3c090000u);
        put(bytes, 340, 0x240a1008u);
        put(bytes, 344, 0xad2a102cu);
        put(bytes, 348, 0x240a1010u);
        put(bytes, 352, 0xad2a102cu);
        put(bytes, 356, 0xad24102cu);
        put(bytes, 360, 0xad2a1030u);
        put(bytes, 364, 0);
        file = elf::c_file::open(bytes);
        const auto assignment_report = a::scan_pointer_assignments(*file);
        if (!assignment_report || assignment_report->indirect_slots != 1u ||
            assignment_report->slots.size() != 2u || assignment_report->stores != 4u ||
            assignment_report->slots[0].address != 0x102cu ||
            assignment_report->slots[0].jump_pcs != std::vector<std::uint32_t>{0x1008u} ||
            assignment_report->slots[0].distinct_values != std::set<std::uint32_t>{0x1008u, 0x1010u} ||
            assignment_report->slots[0].unknown_values != 1u ||
            assignment_report->slots[0].mapping.linked_raw != 0u ||
            assignment_report->slots[1].mapping.file_offset ||
            assignment_report->slots[1].mapping.linked_raw)
        {
            return 107;
        }
        // Non-writable mapped storage cannot be a writable assignment slot.
        put(bytes, 76, 5);
        file = elf::c_file::open(bytes);
        const auto read_only_assignment = a::scan_pointer_assignments(*file);
        if (!read_only_assignment || !read_only_assignment->slots.empty() ||
            read_only_assignment->nonwritable_indirect_slots != 1u)
        {
            return 108;
        }
        std::array<std::uint8_t, 16> assignment_words{};
        put(assignment_words, 0, 0x3c080001u);
        put(assignment_words, 4, 0x2508fffcu);
        put(assignment_words, 8, 0x01004825u);
        put(assignment_words, 12, 0xac890000u);
        const auto assignment_slice = a::inspect_store_constant(assignment_words, 0x1000u, 3, 9);
        if (!assignment_slice || assignment_slice->value != 0xfffcu ||
            assignment_slice->definition_pcs != std::vector<std::uint32_t>{0x1000u, 0x1004u, 0x1008u})
        {
            return 109;
        }
        put(assignment_words, 4, 0x10000001u);
        if (a::inspect_store_constant(assignment_words, 0x1000u, 3, 9) ||
            a::inspect_store_constant(std::span{assignment_words}.first(15), 0x1000u, 3, 9))
        {
            return 110;
        }
    }
    {
        // A BSS-backed pointer consumer, with interleaved setup and a copy.
        bytes = fixture();
        put(bytes, 68, 48); put(bytes, 72, 52); put(bytes, 76, 7); put(bytes, 216, 48);
        put(bytes, 320, 0x3c080000u); put(bytes, 324, 0x8d091030u);
        put(bytes, 328, 0x24070010u); put(bytes, 332, 0x0120c825u);
        put(bytes, 336, 0x03200008u); put(bytes, 340, 0);
        put(bytes, 344, 0x3c0a0000u); put(bytes, 348, 0x240b1010u);
        put(bytes, 352, 0xad4b1030u); put(bytes, 356, 0x240b1004u);
        put(bytes, 360, 0xad4b1030u); put(bytes, 364, 0);
        file = elf::c_file::open(bytes);
        const auto bss_consumer_report = a::scan_pointer_assignments(*file);
        if (!bss_consumer_report || bss_consumer_report->legacy_indirect_slots != 0u ||
            bss_consumer_report->indirect_slots != 1u || bss_consumer_report->additional_consumers != 1u ||
            bss_consumer_report->slots.size() != 1u || bss_consumer_report->slots[0].address != 0x1030u ||
            bss_consumer_report->slots[0].mapping.linked_raw ||
            bss_consumer_report->slots[0].distinct_values != std::set<std::uint32_t>{0x1004u, 0x1010u} ||
            bss_consumer_report->slots[0].consumers.size() != 1u)
        {
            return 111;
        }
        const auto& bss_consumer = bss_consumer_report->slots[0].consumers[0];
        if (bss_consumer.jump_pc != 0x1010u || bss_consumer.load_pc != 0x1004u ||
            bss_consumer.source_register != 25u || bss_consumer.legacy ||
            bss_consumer.copy_pcs != std::vector<std::uint32_t>{0x100cu})
        {
            return 112;
        }
        put(bytes, 328, 0x24090010u);
        file = elf::c_file::open(bytes);
        const auto clobbered_consumer = a::scan_pointer_assignments(*file);
        if (!clobbered_consumer || clobbered_consumer->additional_consumers != 0u ||
            clobbered_consumer->slots.size() != 1u ||
            !clobbered_consumer->slots[0].jump_pcs.empty())
        {
            return 113;
        }
    }
    {
        // A direct J can be an internal transfer or a tail-shaped stub.
        // The same bytes must not introduce a new retained entry.
        bytes = fixture();
        put(bytes, 320, 0x08000404u);
        put(bytes, 324, 0);
        put(bytes, 336, 0x03e00008u);
        put(bytes, 340, 0);
        file = elf::c_file::open(bytes);
        if (!file)
        {
            return 114;
        }
        a::s_entry_audit tail_seeds;
        a::s_entry_audit_record start{};
        start.address = 0x1000u;
        tail_seeds.records.push_back(start);
        const auto raw_entries = a::discover_entries(*file, true);
        const auto unseeded = a::inspect_entry_relationships(*file, tail_seeds);
        if (!raw_entries || !unseeded || unseeded->walks.size() != 1u ||
            unseeded->walks[0].thunk_transfer != 0x1000u ||
            unseeded->walks[0].thunk_target != 0x1010u || !unseeded->relations.empty())
        {
            return 115;
        }
        for (const auto& candidate : raw_entries->entries)
        {
            if (candidate.address == 0x1010u)
            {
                return 116;
            }
        }
        a::s_entry_audit_record target{};
        target.address = 0x1010u;
        tail_seeds.records.push_back(target);
        const auto seeded = a::inspect_entry_relationships(*file, tail_seeds);
        if (!seeded || seeded->walks.size() != 2u || seeded->relations.size() != 1u ||
            seeded->relations[0].from != 0x1000u || seeded->relations[0].to != 0x1010u ||
            seeded->relations[0].kind != a::e_entry_relation::ordinary_entry ||
            seeded->shared_ordinary_pcs != 1u || seeded->walks[0].thunk_target != 0x1010u)
        {
            return 117;
        }
        // Conditional and linking transfers are not nonlinking tail stubs.
        for (const auto word : {0x10220003u, 0x0c000404u})
        {
            put(bytes, 320, word);
            put(bytes, 328, 0x0000000cu);
            file = elf::c_file::open(bytes);
            if (!file)
            {
                return 118;
            }
            const auto other = a::inspect_entry_relationships(*file, tail_seeds);
            if (!other || other->walks[0].thunk_transfer || other->walks[0].thunk_target ||
                other->relations.size() != (word == 0x10220003u ? 1u : 0u))
            {
                return 119;
            }
        }
        // Mapped jump destination alone is not sufficient with a complex slot.
        put(bytes, 320, 0x08000404u);
        put(bytes, 324, 0x0000000cu);
        file = elf::c_file::open(bytes);
        if (!file)
        {
            return 120;
        }
        const auto complex = a::inspect_entry_relationships(*file, tail_seeds);
        if (!complex || complex->walks[0].thunk_transfer || !complex->relations.empty())
        {
            return 121;
        }
        // A BSS-only destination has no file-backed thunk target.
        put(bytes, 320, 0x08000408u);
        put(bytes, 324, 0);
        file = elf::c_file::open(bytes);
        if (!file)
        {
            return 122;
        }
        const auto unmapped = a::inspect_entry_relationships(*file, tail_seeds);
        if (!unmapped || unmapped->walks[0].thunk_transfer || unmapped->walks[0].thunk_target ||
            !unmapped->relations.empty())
        {
            return 123;
        }
        // Keep known delay-slot membership distinct from ordinary membership.
        put(bytes, 320, 0x08000404u);
        file = elf::c_file::open(bytes);
        if (!file)
        {
            return 124;
        }
        a::s_entry_audit_record delay{};
        delay.address = 0x1004u;
        tail_seeds.records.push_back(delay);
        const auto slots = a::inspect_entry_relationships(*file, tail_seeds);
        if (!slots || slots->walks.size() != 3u)
        {
            return 125;
        }
        bool delay_relation = false, ordinary_relation = false;
        for (const auto& item : slots->relations)
        {
            delay_relation |= item.from == 0x1000u && item.to == 0x1004u &&
                item.kind == a::e_entry_relation::delay_entry;
            ordinary_relation |= item.from == 0x1000u && item.to == 0x1010u &&
                item.kind == a::e_entry_relation::ordinary_entry;
        }
        if (!delay_relation || !ordinary_relation)
        {
            return 126;
        }
    }
    return 0;
}
