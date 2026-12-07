#include <ee_reference/indirect_dependencies.hpp>

#include <array>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;
using t_bytes = std::array<std::uint8_t,512>;

void put(t_bytes& bytes,std::size_t offset,std::uint32_t value,unsigned size = 4u)
{
    for (unsigned i = 0u; i < size; ++i)
    {
        bytes[offset+i] = static_cast<std::uint8_t>(value >> (8u*i));
    }
}

t_bytes fixture(bool overlap = false)
{
    t_bytes b{};
    b[0]=0x7fu; b[1]='E'; b[2]='L'; b[3]='F';
    b[4]=1u; b[5]=1u; b[6]=1u;
    put(b,16,2,2); put(b,18,8,2); put(b,20,1);
    put(b,24,0x1000); put(b,28,52);
    put(b,40,52,2); put(b,42,32,2); put(b,44,overlap?3u:2u,2);
    put(b,52,1); put(b,56,192); put(b,60,0x1000);
    put(b,68,128); put(b,72,128); put(b,76,5); put(b,80,4);
    put(b,84,1); put(b,88,320); put(b,92,0x2000);
    put(b,100,64); put(b,104,64); put(b,108,6); put(b,112,4);
    if (overlap)
    {
        put(b,116,1); put(b,124,0x2024); put(b,136,4); put(b,140,6);
    }
    // Receiver root $4 = 0x2000, LW $8,4($4), LW $9,4($8), JR $9.
    put(b,192,0x24042000); put(b,196,0x8c880004);
    put(b,200,0x8d090004); put(b,204,0x01200008);
    put(b,208,0); put(b,324,0x2020); put(b,356,0x1040);
    put(b,256,0x03e00008); put(b,260,0);
    // Direct register target, overwritten only in its delay slot.
    put(b,224,0x24081040); put(b,228,0x01000008); put(b,232,0x24082000);
    // Unknown root, but an otherwise recognizable dispatch.
    put(b,272,0x8c880004); put(b,276,0x8d090004);
    put(b,280,0x01200008); put(b,284,0);
    return b;
}

int main()
{
    using e = a::e_indirect_provenance_error;
    const auto bytes = fixture();
    const auto file = elf::c_file::open(bytes);
    if (!file)
    {
        return 1;
    }
    const auto report = a::inspect_indirect_provenance(*file,0x1000);
    if (!report || report->sites.size() != 1u || report->additional_mapping_work != 6u)
    {
        return 2;
    }
    const auto& site = report->sites[0];
    if (!site.usable || site.constant || !site.receiver || !site.receiver->root ||
        site.receiver->root->low_word != 0x2000u || site.receiver->root->origin != 0x1000u ||
        site.receiver->shape.root_register != 4u || !site.receiver->receiver_slot ||
        site.receiver->receiver_slot->address != 0x2004u || site.receiver->receiver_slot->file_offset != 324u ||
        !site.receiver->method_slot || site.receiver->method_slot->address != 0x2024u ||
        !site.receiver->target || site.receiver->target->address != 0x1040u ||
        site.receiver->target->word != 0x03e00008u)
    {
        return 3;
    }
    const auto direct = a::inspect_indirect_provenance(*file,0x1020);
    if (!direct || direct->sites.size() != 1u || !direct->sites[0].constant ||
        direct->sites[0].constant->low_word != 0x1040u ||
        !direct->sites[0].constant_target || direct->sites[0].constant_target->word != 0x03e00008u ||
        direct->sites[0].receiver)
    {
        return 4;
    }
    const auto unknown = a::inspect_indirect_provenance(*file,0x1050);
    if (!unknown || unknown->sites.size() != 1u || !unknown->sites[0].receiver ||
        unknown->sites[0].receiver->root || unknown->sites[0].receiver->receiver_slot)
    {
        return 5;
    }
    const auto overlapping = fixture(true);
    const auto overlap = elf::c_file::open(overlapping);
    if (!overlap)
    {
        return 6;
    }
    const auto ambiguous = a::inspect_indirect_provenance(*overlap,0x1000);
    if (!ambiguous || !ambiguous->sites[0].receiver ||
        !ambiguous->sites[0].receiver->method_slot ||
        ambiguous->sites[0].receiver->method_slot->error != a::e_mapping_error::ambiguous ||
        ambiguous->sites[0].receiver->target)
    {
        return 7;
    }
    const auto limited = a::inspect_indirect_provenance(*file,0x1000,{}, {4096u,65536u,15u,4096u});
    const auto no_sites = a::inspect_indirect_provenance(*file,0x1000,{}, {4096u,65536u,16000000u,0u});
    if (limited || limited.error() != e::mapping_limit || no_sites || no_sites.error() != e::site_limit)
    {
        return 8;
    }
    // A branch into the second load makes the lexical prefix insufficient.
    auto join_bytes = fixture();
    put(join_bytes,192,0x10800001); // BEQ $4,$0,+1 -> 0x1008
    put(join_bytes,196,0x8c880004);
    const auto join_file = elf::c_file::open(join_bytes);
    if (!join_file)
    {
        return 9;
    }
    const auto join = a::inspect_indirect_provenance(*join_file,0x1000);
    if (!join || join->sites.size() != 1u || join->sites[0].receiver)
    {
        return 10;
    }
    // Reject missing delay evidence and aliased JALR without inventing a target.
    auto invalid_bytes = fixture();
    put(invalid_bytes,192,0x24081040);
    put(invalid_bytes,196,0x01004009); // JALR $8,$8
    put(invalid_bytes,200,0);
    const auto invalid_file = elf::c_file::open(invalid_bytes);
    if (!invalid_file)
    {
        return 11;
    }
    const auto invalid = a::inspect_indirect_provenance(*invalid_file,0x1000);
    if (!invalid || invalid->sites.size() != 1u || invalid->sites[0].usable ||
        invalid->sites[0].constant_target || invalid->sites[0].receiver)
    {
        return 12;
    }
    const auto destination = a::inspect_indirect_provenance(*file,0x1040);
    if (!destination)
    {
        return 13;
    }
    // Same-address aliases remain separate; another image never matches.
    const std::array<a::s_indirect_candidate_input,6> sources{{
        {1u,std::cref(*report),true},{1u,std::cref(*direct),true},
        {1u,std::cref(*destination),true},{1u,std::cref(*destination),false},
        {2u,std::cref(*destination),true},{1u,std::cref(*unknown),true}}};
    const auto deps = a::observe_indirect_dependencies(sources);
    if (!deps || deps->evidence.size() != 6u ||
        deps->evidence[0].alternatives.size() != 2u ||
        deps->evidence[0].alternatives[0].candidate != 2u ||
        !deps->evidence[0].alternatives[0].receiver ||
        deps->evidence[0].alternatives[0].constant ||
        deps->evidence[0].alternatives[1].candidate != 3u ||
        deps->evidence[1].alternatives.size() != 2u ||
        !deps->evidence[1].alternatives[0].constant ||
        deps->evidence[1].alternatives[0].receiver ||
        deps->graph.dependencies[0].retained_alternatives != std::vector<std::size_t>{2u} ||
        deps->graph.dependencies[0].state != a::e_dependency_state::open_unknown ||
        deps->graph.dependencies[5].state != a::e_dependency_state::open_unknown ||
        !deps->evidence[5].alternatives.empty())
    {
        return 14;
    }
    const std::array<a::s_indirect_candidate_input,2> excluded{{
        {1u,std::cref(*report),true},{1u,std::cref(*destination),false}}};
    const auto all_excluded = a::observe_indirect_dependencies(excluded);
    if (!all_excluded || all_excluded->graph.candidates[0].state != a::e_candidate_state::retained ||
        all_excluded->graph.dependencies[0].state != a::e_dependency_state::open_unknown ||
        !all_excluded->graph.dependencies[0].retained_alternatives.empty())
    {
        return 15;
    }
    for (const auto limits : {a::s_candidate_dependency_limits{5u,6u,4u},
        a::s_candidate_dependency_limits{6u,5u,4u},
        a::s_candidate_dependency_limits{6u,6u,3u}})
    {
        const auto over = a::observe_indirect_dependencies(sources,limits);
        if (over || over.error() != a::e_candidate_dependency_error::work_limit)
        {
            return 16;
        }
    }
    if (!a::observe_indirect_dependencies(sources,{6u,6u,4u}) ||
        !a::observe_indirect_dependencies({}))
    {
        return 17;
    }
    return 0;
}
