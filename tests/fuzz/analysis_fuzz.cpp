#include <ee_reference/interval_coverage.hpp>
#include <ee_reference/multi_oracle.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <span>
#include <vector>

namespace a=ee_reference::analysis;

struct s_input
{
    std::span<const std::uint8_t> bytes;
    std::size_t offset{};

    unsigned next()
    {
        return offset<bytes.size()?bytes[offset++]:0u;
    }
};

void require(bool condition,const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr,"analysis fuzz invariant: %s\n",message);
        std::abort();
    }
}

void intervals(s_input& input)
{
    const auto count=input.next()%17u;
    const bool upper=(input.next()&1u)!=0u;
    const std::uint64_t base=upper?0x100000000ULL-64u:0u;
    const bool malformed=(input.next()&7u)==0u;
    const auto budget=input.next();
    std::vector<a::s_coverage_interval> records;
    for (unsigned i=0u;i<count;++i)
    {
        const auto space=input.next()%3u;
        const auto begin=input.next()%64u;
        const auto length=1u+input.next()%(64u-begin);
        records.push_back({space,base+begin,base+begin+length});
    }
    if (malformed && !records.empty())
    {
        records.back().end=records.back().begin;
    }
    const auto result=a::observe_interval_coverage(records);
    if (malformed && !records.empty())
    {
        require(!result && result.error()==a::e_interval_coverage_error::invalid_interval,
            "invalid interval rejection");
        return;
    }
    require(result.has_value(),"valid interval acceptance");
    // Independent byte-grid projection and distinct endpoint partition.
    // The small grid translates to either low or top-of-address-space coordinates.
    std::size_t segment_index{},space_index{},memberships{};
    for (unsigned space=0u;space<3u;++space)
    {
        std::set<std::uint64_t> endpoints;
        for (const auto& record:records)
        {
            if (record.space==space)
            {
                endpoints.insert(record.begin);
                endpoints.insert(record.end);
            }
        }
        if (endpoints.empty())
        {
            continue;
        }
        require(space_index<result->spaces.size(),"space presence");
        const auto& summary=result->spaces[space_index++];
        require(summary.space==space && summary.begin==*endpoints.begin() &&
            summary.end==*endpoints.rbegin(),"space envelope");
        std::uint64_t covered{},overlap{},gaps{};
        std::size_t components{};
        bool prior{};
        for (auto pc=summary.begin;pc<summary.end;++pc)
        {
            unsigned active{};
            for (const auto& record:records)
            {
                active+=record.space==space && record.begin<=pc && pc<record.end?1u:0u;
            }
            covered+=active!=0u?1u:0u;
            overlap+=active>1u?1u:0u;
            gaps+=active==0u?1u:0u;
            components+=active!=0u && !prior?1u:0u;
            prior=active!=0u;
        }
        require(summary.covered_bytes==covered && summary.overlap_bytes==overlap &&
            summary.gap_bytes==gaps && summary.components==components,"byte-grid summary");
        for (auto it=endpoints.begin(),next=std::next(it);next!=endpoints.end();++it,++next)
        {
            require(segment_index<result->segments.size(),"segment presence");
            const auto& segment=result->segments[segment_index++];
            std::vector<std::size_t> expected;
            for (std::size_t i=0u;i<records.size();++i)
            {
                const auto& record=records[i];
                if (record.space==space && record.begin<=*it && *next<=record.end)
                {
                    expected.push_back(i);
                }
            }
            memberships+=expected.size();
            require(segment.space==space && segment.begin==*it && segment.end==*next &&
                segment.members==expected,"endpoint member identities");
        }
    }
    require(segment_index==result->segments.size() && space_index==result->spaces.size(),
        "no invented spaces or segments");
    const a::s_interval_coverage_limits limits{16u,budget%34u,budget};
    const auto limited=a::observe_interval_coverage(records,limits);
    const bool fits=segment_index<=limits.segments && memberships<=limits.memberships;
    require(limited.has_value()==fits,"interval budget decision");
    if (!limited)
    {
        require(limited.error()==a::e_interval_coverage_error::work_limit,"interval budget error");
    }
    else
    {
        require(limited->segments.size()==segment_index && limited->spaces.size()==space_index,
            "interval budget exact output extent");
    }
}

void oracles(s_input& input)
{
    const unsigned count=1u+input.next()%8u;
    const unsigned keys=1u+input.next()%12u;
    const unsigned malformed=input.next()%8u;
    std::array<std::vector<a::s_checkpoint_record>,8> records;
    std::array<a::s_oracle_stream,8> streams{};
    // Payload storage is stable for the duration of all comparisons.
    std::array<std::array<std::array<std::uint8_t,4>,12>,8> payloads{};
    constexpr std::array<std::uint64_t,4> ordinals{0u,1u,0xffffffffULL,0xffffffffffffffffULL};
    for (unsigned i=0u;i<count;++i)
    {
        const auto lineage=1u+input.next()%4u;
        for (unsigned k=0u;k<keys;++k)
        {
            const auto state=input.next()%6u;
            const auto value=input.next()%4u;
            if (state==0u)
            {
                continue;
            }
            const a::s_checkpoint_key key{ordinals[k/3u],k%3u,0xffffffffu};
            a::s_checkpoint_record record{key,{}};
            if (state>=2u)
            {
                payloads[i][k].fill(static_cast<std::uint8_t>(value));
                record.bytes=std::span(payloads[i][k]).first(state-1u);
            }
            records[i].push_back(record);
        }
        streams[i]={i+1u,lineage,records[i]};
    }
    std::optional<a::e_oracle_error> expected_error;
    if (malformed==0u)
    {
        streams[0].source_id=0u;
        expected_error=a::e_oracle_error::source_identity;
    }
    else if (malformed==1u)
    {
        streams[0].lineage_id=0u;
        expected_error=a::e_oracle_error::source_identity;
    }
    else if (malformed==2u && count>1u)
    {
        streams[1].source_id=streams[0].source_id;
        expected_error=a::e_oracle_error::source_identity;
    }
    else if (malformed==3u && !records[0].empty())
    {
        records[0][0].bytes=std::span<const std::uint8_t>{};
        expected_error=a::e_oracle_error::empty_payload;
    }
    else if (malformed==4u && records[0].size()>1u)
    {
        records[0][1].key=records[0][0].key;
        expected_error=a::e_oracle_error::key_order;
    }
    const auto result=a::compare_oracles(std::span(streams).first(count));
    if (expected_error)
    {
        require(!result && result.error()==*expected_error,"malformed oracle rejection");
        return;
    }
    require(result.has_value(),"valid oracle acceptance");
    // Independent map projection; no synchronized cursor algorithm.
    std::map<a::s_checkpoint_key,std::array<std::optional<std::size_t>,8>> indices;
    for (unsigned i=0u;i<count;++i)
    {
        for (std::size_t j=0u;j<records[i].size();++j)
        {
            indices[records[i][j].key][i]=j;
        }
    }
    require(result->size()==indices.size(),"oracle union size");
    std::size_t row_index{};
    for (const auto& [key,positions]:indices)
    {
        const auto& row=(*result)[row_index++];
        require(row.key==key,"oracle key order");
        std::size_t known{},groups{};
        bool extent{},conflict{};
        for (unsigned i=0u;i<8u;++i)
        {
            const auto& observation=row.observations[i];
            require(observation.index==positions[i],"oracle missing/index");
            const auto bytes=positions[i]?records[i][*positions[i]].bytes:std::nullopt;
            if (!bytes)
            {
                require(!observation.size && !observation.group,"oracle explicit unknown");
                continue;
            }
            ++known;
            std::size_t first=i;
            for (unsigned j=0u;j<i;++j)
            {
                if (!positions[j])
                {
                    continue;
                }
                const auto prior=records[j][*positions[j]].bytes;
                if (!prior)
                {
                    continue;
                }
                const bool equal=std::ranges::equal(*bytes,*prior);
                if (equal && first==i)
                {
                    first=j;
                }
                extent|=bytes->size()!=prior->size();
                conflict|=!equal && streams[i].lineage_id==streams[j].lineage_id;
            }
            groups+=first==i?1u:0u;
            require(observation.size==bytes->size() && observation.group==first,"oracle group");
        }
        require(row.known_count==known && row.group_count==groups &&
            row.extent_mismatch==extent && row.lineage_conflict==conflict,"oracle summary");
    }
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data,std::size_t size)
{
    if (size==0u || size>1024u)
    {
        return 0;
    }
    s_input input{std::span(data+1u,size-1u)};
    if ((data[0]&1u)==0u)
    {
        intervals(input);
    }
    else
    {
        oracles(input);
    }
    return 0;
}
