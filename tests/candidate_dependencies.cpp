#include <ee_reference/candidate_dependencies.hpp>

#include <array>

namespace a = ee_reference::analysis;
using scope = a::e_dependency_scope;
using state = a::e_candidate_state;
using ds = a::e_dependency_state;
using error = a::e_candidate_dependency_error;

int main()
{
    constexpr std::array<a::s_dependency_candidate,10> candidates{{
        {true},{true},{true},{false},{true},{true},{true},{true},{true},{true}}};
    constexpr std::array<std::size_t,2> ambiguous{2u,1u}, partly_excluded{3u,2u};
    constexpr std::array<std::size_t,1> missing{3u}, dead{4u}, one{1u}, two{2u},
        self{8u}, tail{0u};
    const std::array<a::s_candidate_dependency,10> dependencies{{
        {0u,scope::closed,ambiguous},{1u,scope::closed,two},
        {2u,scope::closed,one},{4u,scope::closed,missing},
        {5u,scope::closed,dead},{6u,scope::open,missing},
        {7u,scope::external,{}},{8u,scope::closed,self},
        {9u,scope::closed,tail},{0u,scope::closed,partly_excluded}}};
    const auto result = a::observe_candidate_dependencies(candidates,dependencies);
    if (!result || result->candidates.size() != 10u || result->dependencies.size() != 10u)
    {
        return 1;
    }
    for (std::size_t i = 0u; i < candidates.size(); ++i)
    {
        const auto expected = i == 3u ? state::excluded_input :
            (i == 4u || i == 5u ? state::excluded_dependency : state::retained);
        if (result->candidates[i].state != expected ||
            result->candidates[i].possible_cycle != (i == 1u || i == 2u || i == 8u))
        {
            return 2;
        }
    }
    if (result->candidates[4].excluding_dependency != 3u ||
        result->candidates[5].excluding_dependency != 4u ||
        result->dependencies[0].state != ds::ambiguous_known_targets ||
        result->dependencies[0].retained_alternatives != std::vector<std::size_t>{1u,2u} ||
        result->dependencies[5].state != ds::open_unknown ||
        !result->dependencies[5].retained_alternatives.empty() ||
        result->dependencies[6].state != ds::external_unknown ||
        result->dependencies[9].state != ds::unique_known_target ||
        result->dependencies[9].retained_alternatives != std::vector<std::size_t>{2u})
    {
        return 3;
    }
    constexpr std::array<a::s_dependency_candidate,2> pair{{{true},{true}}};
    constexpr std::array<std::size_t,1> zero{0u};
    const std::array<a::s_candidate_dependency,3> broken_cycle{{
        {0u,scope::closed,one},{1u,scope::closed,zero},{0u,scope::closed,{}}}};
    const auto broken = a::observe_candidate_dependencies(pair,broken_cycle);
    if (!broken || broken->candidates[0].state != state::excluded_dependency ||
        broken->candidates[1].state != state::excluded_dependency ||
        broken->candidates[0].possible_cycle || broken->candidates[1].possible_cycle)
    {
        return 4;
    }
    constexpr std::array<std::size_t,2> duplicates{0u,0u};
    const std::array<a::s_candidate_dependency,4> invalid{{
        {2u,scope::closed,{}},{0u,scope::closed,two},
        {0u,scope::closed,duplicates},{0u,scope::external,zero}}};
    for (const auto& d : invalid)
    {
        const auto bad = a::observe_candidate_dependencies(pair,std::span(&d,1u));
        if (bad || bad.error() != error::invalid_input)
        {
            return 5;
        }
    }
    for (const auto limits : {a::s_candidate_dependency_limits{9u,10u,11u},
        a::s_candidate_dependency_limits{10u,9u,11u},
        a::s_candidate_dependency_limits{10u,10u,10u}})
    {
        const auto bad = a::observe_candidate_dependencies(candidates,dependencies,limits);
        if (bad || bad.error() != error::work_limit)
        {
            return 6;
        }
    }
    if (!a::observe_candidate_dependencies(candidates,dependencies,{10u,10u,11u}) ||
        !a::observe_candidate_dependencies({},{}))
    {
        return 7;
    }
    // Long chain: no recursion or repeated full-graph rescans.
    constexpr std::size_t count = 16384u;
    std::vector<a::s_dependency_candidate> chain(count);
    chain.back().admissible = false;
    std::vector<std::size_t> targets(count-1u);
    std::vector<a::s_candidate_dependency> links;
    for (std::size_t i = 0u; i + 1u < count; ++i)
    {
        targets[i] = i + 1u;
        links.push_back({i,scope::closed,std::span(&targets[i],1u)});
    }
    const auto propagated = a::observe_candidate_dependencies(chain,links);
    if (!propagated || propagated->candidates.front().state != state::excluded_dependency ||
        propagated->candidates.front().excluding_dependency != 0u)
    {
        return 8;
    }
    return 0;
}
