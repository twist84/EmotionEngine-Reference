#include <ee_reference/vu_micro_execution.hpp>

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

// Observe the result through encoded MFP instructions rather than
// directly returning the evaluator's numeric word. Domain remains the
// candidate's explicit mathematical domain classification.
std::optional<ee::s_vu_efu_result> integrated_result(unsigned op,
    const ee::s_vu_vector& lanes, unsigned component)
{
    constexpr std::array<unsigned, 13> encoding{
        0x800007fdu, 0x8000077cu, 0x8000077du, 0x800007feu,
        0x8000073eu, 0x800007beu, 0x8000073fu, 0x8000073du,
        0x800007bdu, 0x8000073cu, 0x800007fcu, 0x800007bcu, 0x8000077eu};
    constexpr std::array<bool, 13> scalar{
        true,false,false,true,false,true,false,false,true,false,true,true,false};
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector,1024> memory{};
    state.timed.registers.vf[1] = lanes;
    constexpr std::uint32_t previous = 0x11223344u;
    state.timed.clock.external.p.p = previous;
    const auto issue = [&](unsigned lower)
    {
        return ee::execute_vu_micro_pair(state,memory,ee::e_vu_unit::vu1,lower,0x2ffu,true);
    };
    const auto operation = issue(encoding[op] | (1u << 11u) |
        (scalar[op] ? component << 21u : 0u));
    const auto early = issue(0x8000067cu | (15u << 21u) | (2u << 16u));
    const auto wait = issue(0x800007bfu);
    const auto late = issue(0x8000067cu | (15u << 21u) | (3u << 16u));
    if (!operation || operation->stall != 0 || !early || early->stall != 0 ||
        early->p != previous || !wait || !late || late->stall != 0)
    {
        return {};
    }
    ee::advance_vu_timed(state.timed,3);
    const auto first = state.timed.registers.read_vf(2);
    const auto last = state.timed.registers.read_vf(3);
    const auto p = state.timed.clock.external.p.p;
    if (first != ee::s_vu_vector{previous,previous,previous,previous} ||
        last != ee::s_vu_vector{p,p,p,p} || late->p != p ||
        state.timed.clock.external.p.pending)
    {
        return {};
    }
    const auto candidate = ee::evaluate_vu_efu_observed_candidate(
        static_cast<ee::e_vu_efu_op>(op),lanes,component,true);
    if (!candidate)
    {
        return {};
    }
    return ee::s_vu_efu_result{last[0], 3u + wait->stall, candidate->in_domain};
}

int main(int argc, char** argv)
{
    const bool observed = argc == 2 && std::string_view(argv[1]) == "--observed";
    const bool integrated = argc == 2 && std::string_view(argv[1]) == "--integrated";
    if (argc != 1 && !observed && !integrated)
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
        const auto result = integrated ? integrated_result(op, lanes, component) :
            observed ? ee::evaluate_vu_efu_observed_candidate(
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
