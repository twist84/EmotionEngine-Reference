#include <ee_reference/function_matching.hpp>

#include <array>

namespace a=ee_reference::analysis;
namespace elf=ee_reference::elf;
using t_bytes=std::vector<std::uint8_t>;

void put(t_bytes& b,std::size_t p,std::uint32_t v,unsigned width=4u)
{
    for (unsigned i=0u;i<width;++i)
    {
        b[p+i]=static_cast<std::uint8_t>(v>>(i*8u));
    }
}

t_bytes fixture(char target,std::uint32_t addend,bool local=false)
{
    t_bytes b(400u);
    b[0]=0x7fu;b[1]='E';b[2]='L';b[3]='F';b[4]=1;b[5]=1;b[6]=1;
    put(b,16,1,2);put(b,18,8,2);put(b,20,1);put(b,32,52);
    put(b,40,52,2);put(b,46,40,2);put(b,48,5,2);
    put(b,92+4,1);put(b,92+8,6);put(b,92+16,252);put(b,92+20,16);put(b,92+32,4);
    put(b,132+4,3);put(b,132+16,268);put(b,132+20,8);
    b[269]='f';b[271]=static_cast<std::uint8_t>(target);
    put(b,172+4,2);put(b,172+16,276);put(b,172+20,64);put(b,172+24,2);put(b,172+36,16);
    // Two aliases of the same declared range; external target.
    for (const auto p:{292u,308u})
    {
        put(b,p,1);put(b,p+8,16);b[p+12]=0x12;put(b,p+14,1,2);
    }
    put(b,324,3);b[336]=local?0x02:0x12;put(b,338,local?1u:0u,2);
    put(b,212+4,4);put(b,212+16,340);put(b,212+20,12);
    put(b,212+24,3);put(b,212+28,1);put(b,212+36,12);
    put(b,252,0x0c000000u);put(b,260,0x03e00008u);
    put(b,340,0);put(b,344,0x304);put(b,348,addend);
    return b;
}
int main()
{
    const auto a_bytes=fixture('a',0);
    const auto b_bytes=fixture('b',4);
    const auto c_bytes=fixture('a',4);
    const auto d_bytes=fixture('a',0,true);
    const auto x=elf::c_file::open(a_bytes),y=elf::c_file::open(b_bytes),
        z=elf::c_file::open(c_bytes),w=elf::c_file::open(d_bytes);
    if (!x || !y || !z || !w)
    {
        return 1;
    }
    for (const auto& [file,evidence]:std::array{
        std::pair{&*y,a::e_target_evidence::differing_external_names},
        std::pair{&*z,a::e_target_evidence::matching_external_names},
        std::pair{&*w,a::e_target_evidence::unresolved}})
    {
        const auto m=a::match_declared_functions(*x,*file);
        if (!m || m->matches.size()!=4u || m->candidate_pairs!=4u ||
            m->left.functions.size()!=2u || m->right.functions.size()!=2u)
        {
            return 2;
        }
        for (const auto& row:m->matches)
        {
            if (!row.same_raw_words || row.targets.evidence!=evidence ||
                row.targets.different_explicit_addends!=(file==&*w?0u:1u))
            {
                return 3;
            }
        }
    }
    a::s_function_match_limits limit{};
    limit.ranges=3;
    if (a::match_declared_functions(*x,*y,limit))
    {
        return 4;
    }
    limit={};limit.candidate_pairs=3;
    if (a::match_declared_functions(*x,*y,limit))
    {
        return 5;
    }
    limit={};limit.relocation_work=3;
    if (a::match_declared_functions(*x,*y,limit))
    {
        return 6;
    }
    auto bad=b_bytes;put(bad,344,0x302);
    const auto bad_file=elf::c_file::open(bad);
    if (!bad_file)
    {
        return 7;
    }
    const auto rejected=a::match_declared_functions(*x,*bad_file);
    if (!rejected || !rejected->matches.empty() ||
        rejected->right.functions[0].error!=a::e_fingerprint_error::unsupported_relocation)
    {
        return 8;
    }
    auto changed=b_bytes;put(changed,256,0x24020001u);
    const auto changed_file=elf::c_file::open(changed);
    if (!changed_file)
    {
        return 9;
    }
    const auto different=a::match_declared_functions(*x,*changed_file);
    if (!different || !different->matches.empty())
    {
        return 10;
    }
    return 0;
}
