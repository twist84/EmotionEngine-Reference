#include <ee_reference/integer_candidate.hpp>
#include <ee_reference/primary_constraints.hpp>

#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>

namespace ee = ee_reference;

bool read_word(const std::string& text,std::uint64_t& value)
{
    const auto parsed = std::from_chars(text.data(),text.data()+text.size(),value,16);
    return text.size() == 16u && parsed.ec == std::errc{} &&
        parsed.ptr == text.data()+text.size();
}

int main()
{
    using status = ee::e_integer_local_status;
    std::array<std::string,7> fields;
    std::size_t count = 0;
    for (; std::cin >> fields[0];)
    {
        std::array<std::uint64_t,7> values{};
        if (++count > 65536u)
        {
            return 1;
        }
        for (std::size_t i = 0u; i < fields.size(); ++i)
        {
            if ((i != 0u && !(std::cin >> fields[i])) || !read_word(fields[i],values[i]))
            {
                return 1;
            }
        }
        if (values[0] > 0xffffffffu)
        {
            return 2;
        }
        const auto word = static_cast<std::uint32_t>(values[0]);
        const auto rd = (word >> 11u) & 31u;
        ee::s_integer_local_state state{};
        for (unsigned reg = 0u; reg < 32u; ++reg)
        {
            state.gpr[reg] = {0xdead000000000000ULL+reg,0xbeef000000000000ULL+reg};
        }
        for (unsigned reg = 1u; reg <= 3u; ++reg)
        {
            state.gpr[reg] = {values[2u*reg-1u],values[2u*reg]};
        }
        const auto before = state;
        const auto result = ee::retire_integer_candidate(state,word);
        if (result == status::completed)
        {
            const auto decoded = ee::decode_ee(word);
            if (!decoded.instruction || decoded.instruction->domain != ee::e_domain::r5900 ||
                ee::specified_encoding_fields(*decoded.instruction,word) != ee::e_spec_constraint::matches)
            {
                return 3;
            }
            auto expected = before;
            if (rd != 0u)
            {
                expected.gpr[rd] = state.gpr[rd];
            }
            if (state.gpr != expected.gpr)
            {
                return 4;
            }
            const auto value = state.read(rd);
            std::cout << decoded.instruction->name << ' ' << std::hex << std::setfill('0')
                << std::setw(16) << value[0] << ' ' << std::setw(16) << value[1] << '\n';
        }
        else
        {
            if (state.gpr != before.gpr)
            {
                return 4;
            }
            std::cout << (result == status::invalid_fields ? "invalid_fields" : "unsupported") << '\n';
        }
    }
    return std::cin.eof() && std::cout && count != 0u ? 0 : 5;
}
