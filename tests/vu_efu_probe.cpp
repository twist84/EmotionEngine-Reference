#include <ee_reference/vu_state.hpp>

#include <charconv>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

namespace ee = ee_reference;

constexpr std::array<std::string_view, 13> names{
    "EATAN", "EATANxy", "EATANxz", "EEXP", "ELENG", "ERCPR",
    "ERLENG", "ERSADD", "ERSQRT", "ESADD", "ESIN", "ESQRT", "ESUM"};

bool parse_word(const std::string& token, std::uint32_t& word, int base)
{
    const auto result = std::from_chars(token.data(), token.data() + token.size(), word, base);
    return result.ec == std::errc{} && result.ptr == token.data() + token.size();
}

int main(int argc, char** argv)
{
    const bool observed = argc == 2 && std::string_view(argv[1]) == "--observed";
    if (argc != 1 && !observed)
    {
        return 1;
    }
    std::string line;
    for (; std::getline(std::cin, line);)
    {
        std::istringstream input(line);
        std::string name, token;
        std::uint32_t component = 0;
        if (!(input >> name >> token) || !parse_word(token, component, 10) || component >= 4)
        {
            return 1;
        }
        unsigned op = 0;
        for (; op < names.size() && names[op] != name; ++op)
        {
        }
        ee::s_vu_vector lanes{};
        for (auto& lane : lanes)
        {
            if (!(input >> token) || !parse_word(token, lane, 16))
            {
                return 1;
            }
        }
        if (op == names.size() || (input >> token))
        {
            return 1;
        }
        const auto result = observed ? ee::evaluate_vu_efu_observed_candidate(
            static_cast<ee::e_vu_efu_op>(op), lanes, component, true) :
            ee::evaluate_vu_efu_candidate(static_cast<ee::e_vu_efu_op>(op), lanes, component, true);
        if (!result)
        {
            return 1;
        }
        std::cout << std::hex << std::setfill('0') << std::setw(8) << result->bits
            << ' ' << std::dec << result->latency << ' ' << result->in_domain << '\n';
    }
    return std::cin.bad() || !std::cout ? 1 : 0;
}
