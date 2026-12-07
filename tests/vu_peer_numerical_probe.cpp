#include <ee_reference/vu_observed_arithmetic.hpp>

#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>

namespace ee = ee_reference;

namespace
{
bool read_word(std::string_view text,std::uint32_t& value)
{
    const auto parsed = std::from_chars(text.data(),text.data()+text.size(),value,16);
    return text.size() == 8u && parsed.ec == std::errc{} && parsed.ptr == text.data()+text.size();
}
}

int main()
{
    std::string op,a_text,b_text;
    unsigned count = 0u;
    for (; std::cin >> op; )
    {
        std::uint32_t a = 0u,b = 0u,mathematical = 0u,observed = 0u;
        if (++count > 4096u || !(std::cin >> a_text >> b_text) ||
            !read_word(a_text,a) || !read_word(b_text,b))
        {
            return 1;
        }
        if (op == "add" || op == "mul")
        {
            const bool multiply = op == "mul";
            const auto result = ee::evaluate_vu_vector_candidate(multiply ? ee::e_vu_vector_op::mul :
                ee::e_vu_vector_op::add,ee::e_vu_operand::vector,{a,0,0,0},{b,0,0,0},0,{},{},8,1,0,0);
            if (!result)
            {
                return 2;
            }
            mathematical = result->value[0];
            observed = multiply ? ee::vu_observed_fp::multiply_word(a,b).bits :
                ee::vu_observed_fp::add_word(a,b).bits;
        }
        else if (op == "div" || op == "sqrt")
        {
            const auto operation = op == "div" ? ee::e_vu_fdiv_op::div : ee::e_vu_fdiv_op::sqrt;
            const auto math = ee::evaluate_vu_fdiv_candidate(operation,a,b);
            const auto peer = ee::evaluate_vu_observed_fdiv(operation,a,b);
            if (!math || !peer)
            {
                return 3;
            }
            mathematical = math->bits;
            observed = peer->bits;
        }
        else
        {
            return 4;
        }
        std::cout << std::hex << std::setfill('0') << std::setw(8) << mathematical
            << ' ' << std::setw(8) << observed << '\n';
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 5;
}
