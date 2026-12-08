#include <ee_reference/fixed_stride_transfer.hpp>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;
using t_bytes = std::array<std::uint8_t,256>;

void put(t_bytes& b,std::size_t p,std::uint32_t v,unsigned width=4u)
{
    for (unsigned i=0u;i<width;++i)
    {
        b[p+i]=static_cast<std::uint8_t>(v>>(8u*i));
    }
}

t_bytes fixture(bool overlap=false)
{
    t_bytes b{};
    b[0]=0x7f;b[1]='E';b[2]='L';b[3]='F';b[4]=1;b[5]=1;b[6]=1;
    put(b,16,2,2);put(b,18,8,2);put(b,20,1);
    put(b,24,0x1000);put(b,28,52);
    put(b,40,52,2);put(b,42,32,2);put(b,44,overlap?2u:1u,2);
    put(b,52,1);put(b,56,128);put(b,60,0x1000);
    put(b,68,56);put(b,72,56);put(b,76,5);put(b,80,4);
    if (overlap)
    {
        put(b,84,1);put(b,92,0x1028);put(b,104,4);put(b,108,6);put(b,112,4);
    }
    const std::array words{0x3c080000u,0x25081020u,0x000448c0u,
        0x01094021u,0x01000008u,0u};
    for (std::size_t i=0u;i<words.size();++i)
    {
        put(b,128+i*4u,words[i]);
    }
    put(b,160,0x0800040cu);put(b,168,0x0800040cu);put(b,176,0x03e00008u);
    return b;
}

int main()
{
    auto bytes=fixture();
    const auto f=elf::c_file::open(bytes);
    if (!f)
    {
        return 1;
    }
    const auto shape=a::inspect_fixed_stride_transfer(*f,0x1000);
    if (!shape || !*shape || (*shape)->base!=0x1020u || (*shape)->stride!=8u ||
        (*shape)->index_register!=4u || !(*shape)->targets.empty() || (*shape)->supplied_count)
    {
        return 2;
    }
    const auto bounded=a::inspect_fixed_stride_transfer(*f,0x1000,4u);
    if (!bounded || !*bounded || (*bounded)->targets.size()!=4u ||
        (*bounded)->targets[0].word!=0x0800040cu ||
        (*bounded)->targets[1].file_offset!=168u ||
        (*bounded)->targets[2].word!=0x03e00008u ||
        (*bounded)->targets[3].mapping_error!=a::e_mapping_error::not_executable)
    {
        return 3;
    }
    const auto limited=a::inspect_fixed_stride_transfer(*f,0x1000,4u,3u);
    const auto budget=a::inspect_fixed_stride_transfer(*f,0x1000,4u,4u,4u);
    const auto zero=a::inspect_fixed_stride_transfer(*f,0x1000,0u);
    if (limited || budget || zero || limited.error()!=a::e_fixed_stride_error::work_limit ||
        budget.error()!=a::e_fixed_stride_error::work_limit ||
        zero.error()!=a::e_fixed_stride_error::invalid_bound)
    {
        return 4;
    }
    const auto overlap_bytes=fixture(true);
    const auto overlap=elf::c_file::open(overlap_bytes);
    if (!overlap)
    {
        return 5;
    }
    const auto ambiguous=a::inspect_fixed_stride_transfer(*overlap,0x1000,2u);
    if (!ambiguous || !*ambiguous ||
        (*ambiguous)->targets[1].mapping_error!=a::e_mapping_error::ambiguous)
    {
        return 6;
    }
    for (const auto bad:std::array{std::pair{136u,0x000848c0u},
        std::pair{140u,0x010a4021u},std::pair{148u,0x08000400u}})
    {
        auto changed=fixture();
        put(changed,bad.first,bad.second);
        const auto malformed=elf::c_file::open(changed);
        if (!malformed)
        {
            return 7;
        }
        const auto rejected=a::inspect_fixed_stride_transfer(*malformed,0x1000,2u);
        if (!rejected || *rejected)
        {
            return 8;
        }
    }
    // ORI high address: do not silently enumerate a wrapped low VA.
    put(bytes,128,0x3c08ffffu);put(bytes,132,0x3508fff8u);
    const auto high=elf::c_file::open(bytes);
    if (!high)
    {
        return 9;
    }
    const auto overflow=a::inspect_fixed_stride_transfer(*high,0x1000,2u);
    if (!overflow || !*overflow || (*overflow)->targets[0].address!=0xfffffff8u ||
        (*overflow)->targets[1].address ||
        (*overflow)->targets[1].mapping_error!=a::e_mapping_error::invalid_range)
    {
        return 10;
    }
    return 0;
}
