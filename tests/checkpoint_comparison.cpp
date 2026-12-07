#include <ee_reference/checkpoint_comparison.hpp>

namespace a=ee_reference::analysis;
using k=a::e_checkpoint_relation;
using e=a::e_checkpoint_error;

int main()
{
    const a::s_checkpoint_key key{0xffffffffffffffffULL,7u,2u};
    const std::array<std::array<std::uint8_t,3>,3> values{{{0,1,2},{0,9,2},{0,1,9}}};
    for (unsigned x=0u;x<3u;++x)
    {
        for (unsigned y=0u;y<3u;++y)
        {
            for (unsigned z=0u;z<3u;++z)
            {
                const std::array<a::s_checkpoint_record,1> ref{{{key,std::span(values[x])}}};
                const std::array<a::s_checkpoint_record,1> base{{{key,std::span(values[y])}}};
                const std::array<a::s_checkpoint_record,1> cand{{{key,std::span(values[z])}}};
                const auto result=a::compare_checkpoints(ref,base,cand);
                const auto expected=x==y && x==z?k::all_equal:
                    x==z?k::candidate_matches_reference:x==y?k::baseline_matches_reference:
                    y==z?k::shared_difference:k::distinct_differences;
                if (!result || result->size()!=1u || result->front().relation!=expected ||
                    result->front().key!=key || !result->front().differences[0] ||
                    (result->front().differences[0]->count==0u)!=(x==y))
                {
                    return 1;
                }
            }
        }
    }
    const std::array<a::s_checkpoint_record,3> reference{{
        {{1,0,0},std::span(values[0])},{{2,0,0},std::span(values[1])},
        {{4,0,0},std::span(values[2])}}};
    const std::array<a::s_checkpoint_record,3> baseline{{
        {{1,0,0},std::span(values[0])},{{2,0,0},{}},
        {{3,0,0},std::span(values[0])}}};
    const std::array<a::s_checkpoint_record,3> candidate{{
        {{1,0,0},std::span(values[0]).first(2u)},{{2,0,0},std::span(values[2])},
        {{4,0,0},std::span(values[2])}}};
    const auto result=a::compare_checkpoints(reference,baseline,candidate);
    if (!result || result->size()!=4u || (*result)[0].relation!=k::extent_mismatch ||
        !(*result)[0].differences[0] || (*result)[0].differences[1] ||
        (*result)[1].relation!=k::incomplete || !(*result)[1].indices[1] ||
        (*result)[1].known[1] || !(*result)[1].differences[1] ||
        (*result)[1].differences[1]->count!=2u || (*result)[1].differences[1]->first!=1u ||
        (*result)[2].indices[0] || !(*result)[2].indices[1] || (*result)[2].indices[2] ||
        (*result)[3].relation!=k::incomplete || (*result)[3].indices[1])
    {
        return 2;
    }
    auto unordered=reference;
    unordered[1].key=unordered[0].key;
    const auto duplicate=a::compare_checkpoints(unordered,baseline,candidate);
    unordered=reference;
    std::swap(unordered[0],unordered[1]);
    const auto backwards=a::compare_checkpoints(unordered,baseline,candidate);
    unordered=reference;
    unordered[0].bytes=std::span<const std::uint8_t>{};
    const auto empty=a::compare_checkpoints(unordered,baseline,candidate);
    const std::vector<a::s_checkpoint_record> large(65537u);
    const auto too_many=a::compare_checkpoints(large,{},{});
    if (duplicate || duplicate.error()!=e::key_order || backwards || backwards.error()!=e::key_order ||
        empty || empty.error()!=e::empty_payload || too_many || too_many.error()!=e::record_limit ||
        a::compare_checkpoint_bytes(std::span(values[0]),std::span(values[1]).first(2u)))
    {
        return 3;
    }
    const auto no_data=a::compare_checkpoints({},{},{});
    return no_data && no_data->empty()?0:4;
}
