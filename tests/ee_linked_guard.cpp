#include <ee_reference/ee_linked_guard.hpp>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;
using e = a::e_guard_path_status;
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
    put(b,68,64);put(b,72,64);put(b,76,5);put(b,80,4);
    if (overlap)
    {
        put(b,84,1);put(b,92,0x1010);put(b,104,4);put(b,108,6);put(b,112,4);
    }
    // Success falls through to JR. Failure loops on a direct J.
    constexpr std::array words{0x2c880007u,0x11000004u,0u,0u,
        0x01200008u,0u,0x08000406u,0u};
    for (std::size_t i=0u;i<words.size();++i)
    {
        put(b,128u+i*4u,words[i]);
    }
    return b;
}

int main()
{
    const auto inspect=[](const t_bytes& bytes,std::uint32_t entry=0x1000u)
    {
        const auto file=elf::c_file::open(bytes);
        if (!file)
        {
            return std::expected<a::s_linked_guard_observation,a::e_linked_guard_error>{
                std::unexpected(a::e_linked_guard_error::mapping_failed)};
        }
        return a::observe_linked_index_guard(*file,entry,0x1000u,0x1010u);
    };
    const auto base=fixture();
    const auto good=inspect(base);
    if (!good || !good->direct_flag_definition || !good->consumer_reached ||
        !good->paths || good->paths->status!=e::guarded ||
        good->consumer_word!=0x01200008u || good->guard_file_offset!=128u ||
        good->consumer_file_offset!=144u)
    {
        return 1;
    }
    const auto direct_branch=inspect(base,0x1004u);
    const auto direct_consumer=inspect(base,0x1010u);
    if (!direct_branch || direct_branch->direct_flag_definition ||
        !direct_branch->paths || direct_branch->paths->status!=e::bypass ||
        !direct_consumer || direct_consumer->paths || !direct_consumer->consumer_reached)
    {
        return 2;
    }
    auto bytes=base;
    put(bytes,132u,0x11000002u); // failure also reaches consumer
    const auto bypass=inspect(bytes);
    put(bytes,132u,0x11000001u); // parallel success/failure targets
    const auto parallel=inspect(bytes);
    if (!bypass || !bypass->paths || bypass->paths->status!=e::bypass ||
        !bypass->paths->guarded_visit || !parallel || !parallel->paths ||
        parallel->paths->status!=e::bypass || !parallel->paths->guarded_visit)
    {
        return 3;
    }
    bytes=base;
    put(bytes,136u,0x24840001u); // ADDIU writes index in delay
    const auto clobber=inspect(bytes);
    put(bytes,132u,0x51000004u); // BEQL annuls success delay
    const auto annul=inspect(bytes);
    if (!clobber || !clobber->paths || clobber->paths->status!=e::bypass ||
        !annul || !annul->paths || annul->paths->status!=e::guarded)
    {
        return 4;
    }
    bytes=base;
    put(bytes,140u,0x24840001u);
    const auto later_write=inspect(bytes);
    put(bytes,140u,0x00802021u); // unsupported effect
    const auto unknown=inspect(bytes);
    bytes=base;
    put(bytes,152u,0x03e00008u); // unresolved exit could reenter
    const auto open=inspect(bytes);
    if (!later_write || !later_write->paths || later_write->paths->status!=e::bypass ||
        !unknown || !unknown->paths || unknown->paths->status!=e::bypass ||
        !unknown->paths->reachable_open || !open || !open->paths ||
        open->paths->status!=e::open || !open->paths->guarded_visit)
    {
        return 5;
    }
    const auto overlap=inspect(fixture(true));
    const auto file=elf::c_file::open(base);
    if (!file || overlap || overlap.error()!=a::e_linked_guard_error::mapping_failed)
    {
        return 6;
    }
    const auto small=a::observe_linked_index_guard(*file,0x1000u,0x1000u,0x1010u,1u);
    const auto budget=a::observe_linked_index_guard(*file,0x1000u,0x1000u,0x1010u,4096u,0u);
    if (small || budget || small.error()!=a::e_linked_guard_error::work_limit ||
        budget.error()!=a::e_linked_guard_error::work_limit)
    {
        return 7;
    }
    return 0;
}
