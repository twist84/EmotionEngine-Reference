#include <ee_reference/discovery_score.hpp>

#include <array>

namespace a = ee_reference::analysis;
using entry = a::s_discovery_entry;

int main()
{
    const std::array truth{entry{1,0x1000},entry{1,0x1000},
        entry{2,0x1000},entry{1,0x1010}};
    const std::array reported{entry{1,0x1000},entry{1,0x1000},
        entry{3,0x1000},entry{1,0x1010},entry{1,0x1020}};
    const auto result=a::score_discovery_starts(truth,reported);
    if (!result || result->truth_unique!=3u || result->reported_unique!=4u ||
        result->matched!=2u || result->missing!=1u || result->extra!=2u ||
        result->truth_duplicates!=1u || result->reported_duplicates!=1u ||
        result->precision()!=0.5 || result->recall()!=2.0/3.0)
    {
        return 1;
    }
    const auto empty=a::score_discovery_starts({},{});
    const auto absent=a::score_discovery_starts(truth,{});
    const auto unknown=a::score_discovery_starts({},reported);
    if (!empty || empty->precision() || empty->recall() ||
        !absent || absent->precision() || absent->recall()!=0.0 ||
        !unknown || unknown->precision()!=0.0 || unknown->recall())
    {
        return 2;
    }
    const auto limited=a::score_discovery_starts(truth,reported,8u);
    if (limited || limited.error()!=a::e_discovery_score_error::work_limit)
    {
        return 3;
    }
    const std::array bad{entry{1,3}};
    const auto malformed=a::score_discovery_starts(truth,bad);
    if (malformed || malformed.error()!=a::e_discovery_score_error::unaligned_entry)
    {
        return 4;
    }
    return 0;
}
