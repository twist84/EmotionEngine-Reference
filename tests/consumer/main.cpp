#include <ee_reference/linked_eh_frame_json.hpp>
#include <ee_reference/linked_eh_frame.hpp>
#include <ee_reference/eh_frame.hpp>
#include <ee_reference/r5900_elf_profile.hpp>
#include <ee_reference/integer_candidate.hpp>
#include <ee_reference/primary_hardware_inventory.hpp>
#include <ee_reference/primary_vu_inventory.hpp>
#include <ee_reference/version.hpp>
#include <ee_reference/disassembly.hpp>
#include <ee_reference/device_streams.hpp>
#include <ee_reference/irx.hpp>
#include <ee_reference/sony_relocations.hpp>
#include <ee_reference/vu_micro_execution.hpp>
#include <ee_reference/vu_cop2_transfer.hpp>
#include <ee_reference/dma_execution.hpp>
#include <ee_reference/vif_transport.hpp>
#include <ee_reference/gif_execution.hpp>
#include <ee_reference/gs_transfer.hpp>
#include <ee_reference/ipu_codec.hpp>
#include <ee_reference/ipu_stream.hpp>
#include <ee_reference/sif_rpc.hpp>
#include <ee_reference/ee_encoding_audit.hpp>
#include <ee_reference/cop0_breakpoint.hpp>
#include <ee_reference/cop0_register_effects.hpp>
#include <ee_reference/cop1_execution.hpp>

// Phase G additive public headers, tested through both package modes.
#include <ee_reference/checkpoint_comparison.hpp>
#include <ee_reference/multi_oracle.hpp>
#include <ee_reference/runtime_observations.hpp>
#include <ee_reference/dmac_pending_comparison.hpp>
#include <ee_reference/dvp_shadow_fill.hpp>
#include <ee_reference/dwarf1.hpp>
#include <ee_reference/dwarf1_associations.hpp>
#include <ee_reference/dwarf1_associations_json.hpp>
#include <ee_reference/dwarf1_json.hpp>
#include <ee_reference/gif_primary_pre.hpp>
#include <ee_reference/gs_capture_comparison.hpp>
#include <ee_reference/gs_ordered_dependencies.hpp>
#include <ee_reference/gs_storage_overlap.hpp>
#include <ee_reference/mdebug_files.hpp>
#include <ee_reference/mwo3.hpp>
#include <ee_reference/mwo3_entries.hpp>
#include <ee_reference/mwo3_entries_json.hpp>
#include <ee_reference/mwo3_json.hpp>
#include <ee_reference/mwo_header.hpp>
#include <ee_reference/mwo_header_json.hpp>
#include <ee_reference/ps2gdb_payload.hpp>
#include <ee_reference/short_loop_observations.hpp>
#include <ee_reference/toolchain_comments.hpp>
#include <ee_reference/toolchain_json.hpp>
#include <ee_reference/vu_memory_overlap.hpp>
#include <ee_reference/wide_pointer_families.hpp>
#include <ee_reference/ee_linked_data_flow_json.hpp>
#include <ee_reference/symbol_coverage_json.hpp>
#include <ee_reference/candidate_dependencies.hpp>
#include <ee_reference/indirect_provenance_json.hpp>
#include <sstream>

namespace ee = ee_reference;
static_assert(ee::version_string == "0.1.0");
static_assert(ee::interface_version == 1);
static_assert(ee::interchange_version == 1);
static_assert(ee::schema_version == 1);
static_assert(ee::all_instructions().size() == 551);
static_assert(ee::devices::all_dma_kinds().size() == 8);
static_assert(ee::elf::all_elf_layouts().size() == 8);

int main()
{
    const auto decoded = ee::decode_ee(0x1043ffffu);
    if (!decoded.instruction || decoded.instruction->name != "beq")
    {
        return 1;
    }
    // Exercise installed/embedded public execution headers without
    // any private source-tree includes, CLI or third-party runtime.
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector,256> memory{};
    constexpr auto unit = ee::e_vu_unit::vu0;
    state.timed.registers.vf[1][0] = 0x40000000u;
    state.timed.registers.vf[2][0] = 0x40400000u;
    constexpr unsigned add = 0x28u | (8u << 21u) | (1u << 11u) |
        (2u << 16u) | (3u << 6u);
    if (!ee::execute_vu_micro_pair(state,memory,unit,0x8000033cu,add) ||
        state.timed.registers.read_vf(3)[0] != 0u ||
        !ee::advance_vu_micro_memory(state,memory,unit,3u) ||
        state.timed.registers.read_vf(3)[0] != 0x40a00000u)
    {
        return 2;
    }
    const auto transfer = ee::execute_vu_cop2_transfer(state,unit,
        0x48221800u,{});
    if (transfer.outcome != ee::e_vu_cop2_outcome::completed ||
        !transfer.gpr || (*transfer.gpr)[0] != 0x40a00000u)
    {
        return 3;
    }
    namespace d = ee::devices;
    // Flat END tag with a single inline VIF qword: STCYCL, signed
    // S-8 UNPACK, one padded payload word, then NOP.
    constexpr std::array<std::uint8_t,32> capture{
        1u,0u,0u,0x70u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,
        1u,1u,0u,1u,0u,0u,1u,0x62u,0x80u,0u,0u,0u,0u,0u,0u,0u};
    const d::s_vif1_chain_state channel{0x105u,0u,0u,0x100u,{}};
    const auto plan = d::plan_vif1_chain(capture,0x100u,channel,
        d::e_vif1_tte_policy::disabled);
    if (!plan || plan->bytes.size() != 16u)
    {
        return 4;
    }
    d::c_vif_transport transport(d::e_vif_unit::vif1);
    d::s_vif_packet_state context{};
    std::array<d::t_vif_vector,1024> data{};
    std::array<d::t_vif_micro_pair,2048> micro{};
    if (!transport.append(plan->bytes))
    {
        return 5;
    }
    for (unsigned i = 0u; i < 3u; ++i)
    {
        if (!transport.retire_local(context,data,micro))
        {
            return 6;
        }
    }
    const auto published = d::project_vif1_chain_publication(*plan,channel,0u,
        d::e_deferred_dma_result::completed);
    if (!transport.pending_bytes().empty() ||
        data[0] != d::t_vif_vector{0xffffff80u,0xffffff80u,0xffffff80u,0xffffff80u} ||
        !published || published->channel.tadr != 0x120u || published->dstat != 2u)
    {
        return 7;
    }
    constexpr std::array<std::uint8_t,16> gif_tag{0u,0x80u};
    const std::array<d::s_gif_segment,1> segments{{{1u,gif_tag}}};
    const auto gif_plan = d::plan_gif_batch({},segments);
    if (!gif_plan || gif_plan->events.size() != 2u ||
        gif_plan->events.back().kind != d::e_gif_event::packet_end)
    {
        return 8;
    }
    const auto rgb = d::observe_ipu_csc_pixel(16u,128u,128u,0u,0u);
    constexpr std::array<std::uint8_t,64> bind{
        64u,0u,0u,0u,0u,0u,0u,0u,9u,0u,0u,0x80u};
    const auto rpc = d::read_sif_rpc(bind);
    if (!rgb || *rgb != d::s_ipu_rgb{0u,0u,0u,128u} ||
        !rpc || rpc->kind != d::e_sif_rpc_kind::bind)
    {
        return 9;
    }
    const auto audit = ee::audit_ee_encoding(*decoded.instruction);
    const auto count = ee::project_cop0_count_advance(0xffffffffu,0u,0u,1u);
    ee::s_cop0_selected_registers registers{};
    registers.count = count.count;
    registers.cause = count.cause;
    const auto acknowledged = ee::project_cop0_selected_write(registers,11u,5u);
    if (!audit || audit->unclassified != 0u || !count.reached_compare ||
        count.cause != 0x8000u || acknowledged.state.cause != 0u)
    {
        return 10;
    }
    ee::s_cop1_local_state fpu{};
    fpu.fpr[1] = 0x40800000u;
    fpu.fpr[2] = 0x40000000u;
    if (ee::retire_cop1_candidate(fpu,0x460208c0u,true).status != ee::e_cop1_local_status::completed ||
        fpu.fpr[3] != 0x40c00000u ||
        ee::retire_cop1_candidate(fpu,0x46031832u,true).status != ee::e_cop1_local_status::completed)
    {
        return 11;
    }
    const auto branch = ee::retire_cop1_candidate(fpu,0x45030001u,true,{},0x100u);
    if (!branch.branch || !branch.branch->taken || !branch.branch->execute_delay ||
        branch.branch->successor != 0x108u)
    {
        return 12;
    }
    const auto primary_registers = d::primary_hardware_registers();
    if (primary_registers.size() != 137u ||
        primary_registers.front().location != 0x1000f000u ||
        primary_registers.back().location != d::specified_sif_smflg_address ||
        primary_registers.back().documented_mask || primary_registers.back().access)
    {
        return 13;
    }
    constexpr auto primary_vu = ee::primary_vu_inventory();
    if (primary_vu.ccrs[19] || !primary_vu.ccrs[31] || primary_vu.ccrs[31]->read_mask ||
        primary_vu.memories[2].base != 0x11008000u ||
        primary_vu.publications[1].t_to_ordinary_operand != 1u ||
        primary_vu.collisions[1][8] != ee::e_primary_vu_flag_collision::unresolved_status ||
        primary_vu.write_priorities[7] != ee::e_primary_vu_writer::cop2)
    {
        return 14;
    }
    const auto dependencies = d::observe_gs_ordered_dependencies({},0u);
    const auto checkpoints = ee::analysis::compare_checkpoints({},{},{});
    constexpr auto pending = d::compare_dmac_pending(0x8000u);
    if (!dependencies || !dependencies->empty() || !checkpoints || !checkpoints->empty() ||
        pending.primary != 0x8000u || pending.legacy_channels != 0u)
    {
        return 15;
    }
    constexpr std::array<std::uint8_t,2> first{1u,2u}, second{1u,3u};
    constexpr ee::analysis::s_checkpoint_key key{1u,2u,3u};
    const std::array<ee::analysis::s_checkpoint_record,2> records{{
        {key,std::span(first)},{key,std::span(second)}}};
    const std::array<ee::analysis::s_oracle_stream,2> oracles{{
        {1u,1u,std::span(records).first(1u)},{2u,1u,std::span(records).last(1u)}}};
    const auto compared = ee::analysis::compare_oracles(oracles);
    constexpr auto progress = d::observe_qword_progress(4u,7u,3u,true);
    constexpr std::array<std::uint8_t,4> relation{0u,1u,0u,0u};
    constexpr auto order = d::audit_strict_weak_order(relation,2u);
    if (!compared || compared->size() != 1u || compared->front().group_count != 2u ||
        !compared->front().lineage_conflict || progress.moved_qwc != 1u ||
        progress.remaining_fifo_words != 3u || !order || order->violation != d::e_order_violation::none)
    {
        return 16;
    }
    constexpr std::array<ee::analysis::s_coverage_interval,2> extents{{
        {1u,0u,16u},{1u,4u,8u}}};
    const auto coverage = ee::analysis::observe_interval_coverage(extents);
    if (!coverage || coverage->spaces.size() != 1u ||
        coverage->spaces[0].covered_bytes != 16u || coverage->spaces[0].overlap_bytes != 4u)
    {
        return 17;
    }
    const ee::analysis::s_symbol_ranges ranges{true,0u,{},{}};
    const auto symbols = ee::analysis::observe_symbol_coverage(ranges);
    std::ostringstream output;
    if (!symbols || !ee::analysis::write_symbol_coverage_json(output,ranges,*symbols) ||
        output.str().find("symbol_interval_coverage") == std::string::npos)
    {
        return 18;
    }
    constexpr std::array<ee::analysis::s_dependency_candidate,1> candidates{{{true}}};
    constexpr std::array<std::size_t,1> target{0u};
    const std::array<ee::analysis::s_candidate_dependency,1> links{{
        {0u,ee::analysis::e_dependency_scope::closed,target}}};
    const auto graph = ee::analysis::observe_candidate_dependencies(candidates,links);
    if (!graph || !graph->candidates[0].possible_cycle ||
        graph->dependencies[0].state != ee::analysis::e_dependency_state::unique_known_target)
    {
        return 19;
    }
    const auto indirect = ee::analysis::observe_indirect_dependencies({});
    if (!indirect || !indirect->evidence.empty() || !indirect->graph.candidates.empty())
    {
        return 20;
    }
    std::ostringstream indirect_output;
    if (!ee::analysis::write_indirect_dependencies_json(indirect_output,{},*indirect) ||
        indirect_output.str().find("ee_linked_indirect_dependencies") == std::string::npos)
    {
        return 21;
    }
    ee::s_integer_local_state integer{};
    integer.gpr[1] = {0x7fffffffu,0u};
    integer.gpr[2] = {1u,0u};
    integer.gpr[3][1] = 0x1234u;
    if (ee::retire_integer_candidate(integer,0x00221821u) != ee::e_integer_local_status::completed ||
        integer.gpr[3] != ee::s_integer_gpr{0xffffffff80000000ULL,0x1234u})
    {
        return 22;
    }
    return 0;
}
