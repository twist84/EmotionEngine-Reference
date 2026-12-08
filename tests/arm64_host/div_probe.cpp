#include <array>
#include <bit>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string_view>

struct s_result
{
    std::uint64_t lo,hi;
    bool operator==(const s_result&) const = default;
};

extern "C" s_result ee_div_words(std::uint32_t,std::uint32_t,std::uint32_t);
extern "C" s_result ee_div_pow2(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t);

constexpr std::uint64_t extend(std::uint32_t word)
{
    return std::uint64_t{word} | ((word&0x80000000u)!=0u?0xffffffff00000000ULL:0u);
}

// The zero case is an explicit compared implementation policy.
// Widen BEFORE divide so INT_MIN/-1 is defined in the oracle.
s_result oracle(std::uint32_t x,std::uint32_t y,bool signed_mode)
{
    if (y==0u)
    {
        return {extend(signed_mode && (x&0x80000000u)?1u:0xffffffffu),extend(x)};
    }
    if (signed_mode)
    {
        const auto a=static_cast<std::int64_t>(std::bit_cast<std::int32_t>(x));
        const auto b=static_cast<std::int64_t>(std::bit_cast<std::int32_t>(y));
        return {extend(static_cast<std::uint32_t>(a/b)),extend(static_cast<std::uint32_t>(a%b))};
    }
    return {extend(x/y),extend(x%y)};
}

bool record(std::string_view kind,std::uint32_t x,std::uint32_t y,bool signed_mode,s_result got)
{
    const auto expected=oracle(x,y,signed_mode);
    const bool ok=expected==got;
    std::cout << "{\"case\":\"" << kind << "\",\"signed\":" << (signed_mode?"true":"false")
        << ",\"x\":\"" << std::hex << std::setw(8) << std::setfill('0') << x
        << "\",\"y\":\"" << std::setw(8) << y
        << "\",\"expected_lo\":\"" << std::setw(16) << expected.lo
        << "\",\"expected_hi\":\"" << std::setw(16) << expected.hi
        << "\",\"observed_lo\":\"" << std::setw(16) << got.lo
        << "\",\"observed_hi\":\"" << std::setw(16) << got.hi
        << "\",\"passed\":" << (ok?"true":"false") << "}\n" << std::dec;
    return ok;
}

std::uint32_t next(std::uint32_t& state)
{
    state^=state<<13u;
    state^=state>>17u;
    state^=state<<5u;
    return state;
}

int main()
{
    constexpr std::array words{0u,1u,2u,3u,7u,0x7ffffffeu,0x7fffffffu,
        0x80000000u,0x80000001u,0x80000002u,0xfffffff9u,0xfffffffeu,0xffffffffu};
    bool passed=true;
    std::size_t count=0u;
    for (const auto x:words)
    {
        for (const auto y:words)
        {
            for (unsigned mode=0u;mode<2u;++mode)
            {
                passed=record("general_boundary",x,y,mode!=0u,ee_div_words(x,y,mode))&&passed;
                ++count;
            }
        }
        for (unsigned k=0u;k<32u;++k)
        {
            const auto d=std::uint32_t{1}<<k;
            passed=record("pow2",x,d,false,ee_div_pow2(x,k,0u,0u))&&passed;
            ++count;
            if (k<31u)
            {
                passed=record("pow2",x,d,true,ee_div_pow2(x,k,0u,1u))&&passed;
                ++count;
            }
            passed=record("pow2",x,0u-d,true,ee_div_pow2(x,k,1u,1u))&&passed;
            ++count;
        }
    }
    std::uint32_t seed=0x5ad24b17u;
    for (unsigned i=0u;i<4096u;++i)
    {
        const auto x=next(seed),y=next(seed);
        for (unsigned mode=0u;mode<2u;++mode)
        {
            passed=record("general_random",x,y,mode!=0u,ee_div_words(x,y,mode))&&passed;
            ++count;
        }
    }
    std::cout << "{\"case\":\"summary\",\"checks\":" << count
        << ",\"passed\":" << (passed?"true":"false") << "}\n";
    return passed?0:1;
}
