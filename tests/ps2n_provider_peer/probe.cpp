#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <utility>
#include <vector>

using u32 = std::uint32_t;
using u64 = std::uint64_t;
using fn = void(*)();
void first() { std::abort(); }
void second() { std::abort(); }
void old() { std::abort(); }
void check(bool ok, const char* label)
{
    if (!ok)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}

namespace ps2n::ee
{
struct FunctionRan { const char* image; u32 start; };
}
namespace ee
{
struct FunctionInfo { u32 start, end; };
struct ImageInfo { u32 text_start, text_end; const char* id; const FunctionInfo* functions; u32 function_count; };
std::map<const ImageInfo*,std::vector<u64>> s_missing, s_ran_bits;
std::vector<ps2n::ee::FunctionRan> s_ran_order;
#include "ee.inc"

void test()
{
    unsigned cases = 0;
    constexpr u32 base = 0x1000;
    const std::array<FunctionInfo,3> funcs{{{base,base+8},{base+16,base+24},{base+256,base+264}}};
    for (unsigned start : {0u,1u,63u,64u,65u,127u,128u})
    for (unsigned length : {1u,2u,63u,64u,65u,129u})
    {
        s_missing.clear();
        ImageInfo from{base,base+512,"a",funcs.data(),3};
        ImageInfo to{base+4*start,base+4*(start+length),"a",funcs.data(),3};
        std::set<u32> pcs;
        std::vector<u64> bits(2);
        for (unsigned i=0;i<128;++i)
        {
            if (i%3==0 || i==63 || i==64 || i==127)
            {
                bits[i/64] |= u64{1}<<(i%64);
                pcs.insert(base+4*i);
            }
        }
        s_missing[&from] = bits;
        s_missing[&to] = {1};
        CarryMissing(&from,&to);
        std::vector<u64> expected((length+63)/64);
        expected[0]=1;
        for (u32 pc:pcs)
        {
            if (pc>=to.text_start && pc<to.text_end)
            {
                unsigned off=(pc-to.text_start)/4;
                expected[off/64]|=u64{1}<<(off%64);
            }
        }
        check(s_missing[&to]==expected && s_missing[&from]==bits,"missing PC range/union");
        CarryMissing(&from,&to);
        CarryMissing(&to,&to);
        CarryMissing(nullptr,&to);
        CarryMissing(&from,nullptr);
        check(s_missing[&to]==expected,"missing idempotence");
        ++cases;
    }
    // Exact starts, interior PCs, gaps, wrong id, duplicate observations.
    for (unsigned mask=0;mask<32;++mask)
    {
        ImageInfo image{base,base+512,"a",funcs.data(),3};
        s_ran_bits.clear();
        s_ran_bits[&image]={~u64{0}};
        s_ran_order.clear();
        const std::array<ps2n::ee::FunctionRan,5> observations{{
            {"a",base},{"a",base+4},{"a",base+16},{"b",base+256},{"a",base+256}}};
        for(unsigned i=0;i<5;++i)
        {
            if(mask&(1u<<i))
            {
                s_ran_order.push_back(observations[i]);
                s_ran_order.push_back(observations[i]);
            }
        }
        TakeFunctionsRan(image);
        const u64 expected=(mask&1?1:0)|(mask&4?2:0)|(mask&16?4:0);
        check(s_ran_bits[&image]==std::vector<u64>{expected},"exact start and id");
    }
    std::cout<<"ee "<<cases<<" 32\n";
}
}

namespace iop
{
namespace r3 { using Key=std::pair<u64,u64>; }
// Peer field spelling; callable identity alone is tested, no invocation.
struct s_info { u64 key_a,key_b; ::fn fn; };
using block_info=s_info;
struct ImageInfo { u32 block_count; const block_info* blocks; };
struct ShapeRecord { r3::Key key; ::fn fn; u64 runs; bool interpreted; u64 interpreted_runs; };
struct Block { unsigned shape; u64 runs; ::fn fn; unsigned flags; };
std::vector<std::unique_ptr<ShapeRecord>> s_shapes;
std::vector<Block*> s_blocks;
std::map<r3::Key,fn> s_compiled;
bool s_compiled_enabled;
constexpr unsigned kCompiled=4;
void Interpret(){std::abort();}
namespace exact
{
using BlockInfo=block_info;
#include "iop.inc"
}
void test()
{
    for(unsigned n=0;n<64;++n)
    {
        const bool enabled=n&1, prior=n&2, has=n&4, duplicate=n&8, reverse=n&16, ran=n&32;
        s_compiled_enabled=enabled;
        s_shapes.clear(); s_blocks.clear(); s_compiled.clear();
        s_compiled[{9,9}]=old;
        s_shapes.push_back(std::make_unique<ShapeRecord>(ShapeRecord{{1,2},prior?old:nullptr,ran?3u:0u,true,99}));
        s_shapes.push_back(std::make_unique<ShapeRecord>(ShapeRecord{{9,9},old,0,false,0}));
        Block a{0,ran?5u:0u,old,8|kCompiled}, b{0,ran?7u:0u,old,16|kCompiled}, c{1,0,old,32|kCompiled};
        s_blocks={&a,&b,&c};
        const block_info blocks[]={{1,2,reverse?second:first},{1,2,reverse?first:second}};
        ImageInfo image{has?(duplicate?2u:1u):0u,blocks};
        const ImageInfo* images[]={&image};
        exact::SetImages(images,1);
        const fn expected=has?(reverse?second:first):nullptr;
        check(s_shapes[0]->fn==expected && s_shapes[1]->fn==nullptr,"IOP key map");
        check(s_shapes[0]->interpreted_runs==((!prior||!enabled)&&ran?15u:99u),"IOP prior count");
        check(a.fn==(enabled&&expected?expected:Interpret) && b.fn==a.fn && c.fn==Interpret,"IOP rebind");
        const unsigned compiled=enabled&&expected?kCompiled:0;
        check(a.flags==(8|compiled)&&b.flags==(16|compiled)&&c.flags==32,"IOP flag preservation");
        check(!s_compiled.contains({9,9}) && s_shapes[0]->runs==(ran?3u:0u) && a.runs==(ran?5u:0u),"IOP history");
        std::cout<<"iop "<<n<<' '<<(expected==first?1:expected==second?2:0)<<' '<<s_shapes[0]->interpreted_runs<<' '<<(compiled!=0)<<'\n';
    }
}
}

namespace vu
{
using PlanKey=std::pair<u64,u64>;
using BlockFn=fn;
struct s_plan { ::fn fn; };
struct ShadowBlock { bool stop; s_plan* plan; ::fn fn; };
struct BlockManager
{
    std::vector<ShadowBlock> blocks;
    template<typename F> void forEach(F f) { for(auto& b:blocks){f(b);} }
};
struct Program { std::array<std::unique_ptr<BlockManager>,2> block; };
struct Vu { int index; std::map<PlanKey,std::unique_ptr<s_plan>> plans; std::vector<std::unique_ptr<Program>> owned; };
struct BlockInfo { bool vu; u64 key_a,key_b; ::fn fn; };
struct ImageInfo { u32 block_count; const BlockInfo* blocks; };
std::map<PlanKey,fn> s_compiled[2];
Vu s_vu[2];
bool s_useCompiled;
void StopBlock(){std::abort();}
void InterpretBlock(){std::abort();}
#include "vu.inc"
void test()
{
    for(unsigned n=0;n<32;++n)
    {
        const bool enabled=n&1, has0=n&2, has1=n&4, duplicate=n&8, reverse=n&16;
        s_useCompiled=enabled;
        for(auto& v:s_vu)
        {
            v.plans.clear(); v.owned.clear();
            v.plans[{1,2}]=std::make_unique<s_plan>(s_plan{old});
            v.plans[{9,9}]=std::make_unique<s_plan>(s_plan{old});
            auto p=std::make_unique<Program>();
            p->block[0]=std::make_unique<BlockManager>();
            p->block[0]->blocks={{false,v.plans[{1,2}].get(),old},{true,nullptr,old},{false,v.plans[{9,9}].get(),old}};
            v.owned.push_back(std::move(p));
        }
        std::vector<BlockInfo> blocks;
        for(unsigned unit=0;unit<2;++unit)
        {
            if(unit?has1:has0)
            {
                blocks.push_back({unit!=0,1,2,reverse?second:first});
                if(duplicate){blocks.push_back({unit!=0,1,2,reverse?first:second});}
            }
        }
        ImageInfo image{static_cast<u32>(blocks.size()),blocks.data()};
        const ImageInfo* images[]={&image};
        SetImages(images,1);
        for(bool mode:{enabled,!enabled,enabled})
        {
            SetCompiledBlocksEnabled(mode);
            for(unsigned unit=0;unit<2;++unit)
            {
                auto& v=s_vu[unit];
                const bool has=unit?has1:has0;
                const fn selected=has?((reverse!=duplicate)?second:first):nullptr;
                const fn expected=mode?selected:nullptr;
                check(v.index==static_cast<int>(unit)&&v.plans[{1,2}]->fn==expected&&v.plans[{9,9}]->fn==nullptr,"VU plan binding");
                const auto& b=v.owned[0]->block[0]->blocks;
                check(b[0].fn==(expected?expected:InterpretBlock)&&b[1].fn==StopBlock&&b[2].fn==InterpretBlock,"VU block binding");
                check(s_compiled[unit].size()==unsigned(has),"VU map replacement");
            }
        }
        std::cout<<"vu "<<n<<' '<<s_compiled[0].size()<<' '<<s_compiled[1].size()<<'\n';
    }
}
}

int main(){ee::test();iop::test();vu::test();}
