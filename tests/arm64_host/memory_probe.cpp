#include <array>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>

struct s_load_result
{
    std::uint64_t valid, value;
    bool operator==(const s_load_result&) const = default;
};

extern "C" unsigned ee_copy_quad(std::uint8_t*,std::uint64_t,std::uint64_t,std::uint64_t,unsigned);
extern "C" s_load_result ee_load_scalar(const std::uint8_t*,std::uint64_t,std::uint64_t,std::uint64_t,unsigned);

using t_buffer=std::array<std::uint8_t,64>;

t_buffer initial()
{
    t_buffer data{};
    for (std::size_t i=0u;i<data.size();++i)
    {
        data[i]=static_cast<std::uint8_t>(i*37u+129u);
    }
    return data;
}

void print_bytes(const t_buffer& data)
{
    for (const auto byte:data)
    {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << unsigned(byte);
    }
    std::cout << std::dec;
}

int main()
{
    constexpr auto max=std::numeric_limits<std::uint64_t>::max();
    constexpr std::array<std::uint64_t,5> sizes{0,15,16,31,32};
    std::array<std::uint64_t,35> offsets{};
    for (std::size_t i=0u;i<34u;++i)
    {
        offsets[i]=i;
    }
    offsets.back()=max;
    bool passed=true;
    std::size_t copy_count=0u,load_count=0u;
    for (const auto size:sizes)
    {
        for (const auto src:offsets)
        {
            for (const auto dst:offsets)
            {
                for (unsigned aligned=0u;aligned<2u;++aligned)
                {
                    alignas(16) auto data=initial();
                    auto expected=data;
                    const bool valid=size>=16u && src<=size-16u && dst<=size-16u &&
                        (!aligned || ((src|dst)&15u)==0u);
                    if (valid)
                    {
                        for (std::size_t j=0u;j<16u;++j)
                        {
                            expected[16u+dst+j]=data[16u+src+j];
                        }
                    }
                    const auto got=ee_copy_quad(data.data()+16u,size,src,dst,aligned);
                    const bool ok=got==unsigned(valid)&&data==expected;
                    passed=passed&&ok;
                    ++copy_count;
                    std::cout << "{\"case\":\"copy\",\"size\":" << size
                        << ",\"src\":\"" << src << "\",\"dst\":\"" << dst
                        << "\",\"aligned\":" << aligned << ",\"valid\":" << got
                        << ",\"bytes\":\"";
                    print_bytes(data);
                    std::cout << "\",\"passed\":" << (ok?"true":"false") << "}\n";
                }
            }
            for (const auto width:{0u,1u,2u,3u,4u,8u})
            {
                for (unsigned sign=0u;sign<2u;++sign)
                {
                    const auto data=initial();
                    const bool valid=(width==1u||width==2u||width==4u) &&
                        size>=width && src<=size-width;
                    s_load_result expected{unsigned(valid),0u};
                    if (valid)
                    {
                        for (unsigned j=0u;j<width;++j)
                        {
                            expected.value|=std::uint64_t{data[16u+src+j]}<<(8u*j);
                        }
                        if (sign && (expected.value&(std::uint64_t{1}<<(width*8u-1u))))
                        {
                            expected.value|=max<<(width*8u);
                        }
                    }
                    const auto got=ee_load_scalar(data.data()+16u,size,src,width,sign);
                    const bool ok=got==expected;
                    passed=passed&&ok;
                    ++load_count;
                    std::cout << "{\"case\":\"load\",\"size\":" << size
                        << ",\"src\":\"" << src << "\",\"width\":" << width
                        << ",\"signed\":" << sign << ",\"valid\":" << got.valid
                        << ",\"value\":\"" << std::hex << std::setw(16)
                        << std::setfill('0') << got.value << std::dec
                        << "\",\"passed\":" << (ok?"true":"false") << "}\n";
                }
            }
        }
    }
    std::cout << "{\"case\":\"summary\",\"copies\":" << copy_count
        << ",\"loads\":" << load_count << ",\"passed\":" << (passed?"true":"false") << "}\n";
    return passed?0:1;
}
