#include <ee_reference/guard_paths.hpp>

namespace a = ee_reference::analysis;
using e = a::e_guard_path_status;

int main()
{
    std::array<a::s_guard_node,4> nodes{};
    const std::array edges{a::s_guard_edge{0,1,true},a::s_guard_edge{0,3,true},
        a::s_guard_edge{1,2,true}};
    const auto positive=a::inspect_guard_paths(nodes,edges,0,2,0);
    if (!positive || positive->status!=e::guarded || !positive->guarded_visit ||
        positive->unguarded_visit || positive->reachable_open)
    {
        return 1;
    }
    auto changed=edges;
    changed[0].preserves_index=false; // delay-slot clobber
    const auto delay=a::inspect_guard_paths(nodes,changed,0,2,0);
    changed=edges;
    changed[2].preserves_index=false;
    const auto clobber=a::inspect_guard_paths(nodes,changed,0,2,0);
    if (!delay || delay->status!=e::bypass || !clobber || clobber->status!=e::bypass)
    {
        return 2;
    }
    const std::array parallel{a::s_guard_edge{0,1,true},a::s_guard_edge{0,1,true},
        a::s_guard_edge{1,2,true}};
    const auto bypass=a::inspect_guard_paths(nodes,parallel,0,2,0);
    const std::array loop{a::s_guard_edge{0,1,true},a::s_guard_edge{1,2,true},
        a::s_guard_edge{2,1,false}};
    const auto revisit=a::inspect_guard_paths(nodes,loop,0,2,0);
    if (!bypass || bypass->status!=e::bypass || !bypass->guarded_visit ||
        !revisit || revisit->status!=e::bypass || !revisit->guarded_visit)
    {
        return 3;
    }
    nodes[3].open_successors=true;
    const auto open=a::inspect_guard_paths(nodes,edges,0,2,0);
    const auto disconnected=a::inspect_guard_paths(nodes,loop,0,2,0);
    const auto unknown=a::inspect_guard_paths(nodes,edges,0,1,0);
    if (!open || open->status!=e::open || !open->guarded_visit ||
        !disconnected || disconnected->reachable_open || !unknown || unknown->status!=e::open)
    {
        return 4;
    }
    nodes[3].open_successors=false;
    const auto unreachable=a::inspect_guard_paths(nodes,loop,0,3,0);
    const auto at_entry=a::inspect_guard_paths(nodes,edges,0,0,0);
    const auto invalid=a::inspect_guard_paths(nodes,edges,0,2,3);
    const std::array bad{a::s_guard_edge{0,4,true}};
    const auto invalid_edge=a::inspect_guard_paths(nodes,bad,0,2,0);
    const std::vector<a::s_guard_node> oversized(4097);
    const auto limited=a::inspect_guard_paths(oversized,edges,0,2,0);
    if (!unreachable || unreachable->status!=e::unreachable || !at_entry ||
        at_entry->status!=e::bypass || invalid || invalid_edge || limited ||
        invalid.error()!=a::e_guard_path_error::invalid_input ||
        invalid_edge.error()!=a::e_guard_path_error::invalid_input ||
        limited.error()!=a::e_guard_path_error::work_limit)
    {
        return 5;
    }
    // Independently compute transitive closure over a six-state graph.
    // All 512 directed edge masks, two selected-edge delay policies,
    // and every possible consumer coordinate. Guard edge 0 is mandatory.
    const std::array<a::s_guard_node,3> small{};
    for (unsigned mask=0;mask<512u;++mask)
    {
        for (unsigned preserve=0;preserve<2u;++preserve)
        {
            std::vector<a::s_guard_edge> graph{{0,1,preserve!=0u}};
            std::array<std::array<bool,6>,6> matrix{};
            matrix[0][2u+preserve]=true;
            matrix[1][2u+preserve]=true;
            for (unsigned bit=0;bit<9u;++bit)
            {
                if ((mask & (1u<<bit))==0u)
                {
                    continue;
                }
                const auto source=bit/3u,target=bit%3u;
                const bool keep=(bit%2u)==0u;
                graph.push_back({source,target,keep});
                matrix[2u*source][2u*target]=true;
                matrix[2u*source+1u][2u*target+(keep?1u:0u)]=true;
            }
            for (unsigned i=0;i<6u;++i)
            {
                matrix[i][i]=true;
            }
            for (unsigned k=0;k<6u;++k)
            {
                for (unsigned i=0;i<6u;++i)
                {
                    for (unsigned j=0;j<6u;++j)
                    {
                        matrix[i][j]=matrix[i][j] || (matrix[i][k] && matrix[k][j]);
                    }
                }
            }
            for (unsigned consumer=0;consumer<3u;++consumer)
            {
                const auto result=a::inspect_guard_paths(small,graph,0,consumer,0);
                const bool dirty=matrix[0][2u*consumer],clean=matrix[0][2u*consumer+1u];
                const auto expected=dirty?e::bypass:clean?e::guarded:e::unreachable;
                if (!result || result->status!=expected ||
                    result->guarded_visit!=clean || result->unguarded_visit!=dirty)
                {
                    return 6;
                }
            }
        }
    }
    return 0;
}
