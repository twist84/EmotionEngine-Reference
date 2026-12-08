#include <ee_reference/vu_micro_execution.hpp>

#include <array>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace ee = ee_reference;

namespace
{
void check(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

enum class e_kernel { copy, add, mul, scale, dot };
struct s_kernel
{
    e_kernel kind;
    const char* name;
    unsigned pairs, end_index;
};
constexpr std::array kernels{
    s_kernel{e_kernel::copy, "copy", 18u, 16u},
    s_kernel{e_kernel::add, "add", 24u, 21u},
    s_kernel{e_kernel::mul, "mul", 24u, 21u},
    s_kernel{e_kernel::scale, "scale", 22u, 19u},
    s_kernel{e_kernel::dot, "dot", 42u, 40u}};

constexpr unsigned output_base(e_kernel kind, unsigned count)
{
    return kind == e_kernel::copy || kind == e_kernel::scale ? 1u + count : 1u + 2u * count;
}
constexpr unsigned output_size(e_kernel kind, unsigned count)
{
    return kind == e_kernel::dot ? 1u : count;
}
constexpr unsigned extent(e_kernel kind, unsigned count)
{
    return output_base(kind, count) + output_size(kind, count);
}
std::uint32_t bits(float value)
{
    return std::bit_cast<std::uint32_t>(value);
}
std::vector<std::uint64_t> read_code(const std::string& path, const s_kernel& kernel)
{
    std::ifstream in(path);
    check(in.good(), "open code inventory");
    std::vector<std::uint64_t> words;
    std::uint64_t word = 0;
    for (; in >> std::hex >> word;)
    {
        words.push_back(word);
    }
    check(in.eof() && words.size() == kernel.pairs, "code inventory length");
    unsigned ends = 0;
    for (unsigned i = 0; i < words.size(); ++i)
    {
        if ((words[i] >> 62u) & 1u)
        {
            ++ends;
            check(i == kernel.end_index && i + 1u < words.size(), "E pair coordinate");
        }
    }
    check(ends == 1u, "single E pair");
    std::cout << "inventory " << kernel.name << ' ' << words.size() << ' '
        << words.size() * 8u << ' ' << kernel.end_index << '\n';
    return words;
}
void layout_controls(const s_kernel& kernel)
{
    for (const unsigned n : {0u, 1u, 13u, 14u, 15u, 16u, 17u, 18u, 19u,
        341u, 342u, 400u, 500u, 511u, 512u})
    {
        const auto dst = output_base(kernel.kind, n);
        const auto count = output_size(kernel.kind, n);
        unsigned debug_input = 0u, debug_output = 0u;
        if (kernel.kind == e_kernel::copy && n)
        {
            for (unsigned q : {16u, 17u, 18u})
            {
                debug_input += q >= 1u && q < 1u + n;
                debug_output += q >= dst && q < dst + count;
            }
        }
        std::cout << "layout " << kernel.name << ' ' << n << ' ' << dst << ' '
            << count << ' ' << extent(kernel.kind, n) << ' '
            << (extent(kernel.kind, n) <= 1024u) << ' ' << (n <= 500u) << ' '
            << debug_input << ' ' << debug_output << '\n';
    }
}
void execute(const s_kernel& kernel, const std::vector<std::uint64_t>& words, unsigned n)
{
    check(n > 0u && extent(kernel.kind, n) <= 1024u, "bounded execution input");
    constexpr auto unit = ee::e_vu_unit::vu1;
    constexpr ee::s_vu_vector sentinel{0xdeadbeefu, 0xa5a5a5a5u, 0x12345678u, 0xabcdef01u};
    ee::s_vu_micro_state state{};
    std::array<ee::s_vu_vector, 1024> memory;
    memory.fill(sentinel);
    const unsigned dst = output_base(kernel.kind, n);
    const bool binary = kernel.kind == e_kernel::add || kernel.kind == e_kernel::mul ||
        kernel.kind == e_kernel::dot;
    memory[0] = {n, 1u, binary ? 1u + n : dst,
        kernel.kind == e_kernel::scale ? bits(2.0f) : binary ? dst : 0u};
    unsigned sum = 0u;
    for (unsigned q = 0; q < n; ++q)
    {
        for (unsigned lane = 0; lane < 4u; ++lane)
        {
            const unsigned a = 1u + (q + lane) % 7u;
            const unsigned b = 1u + (2u * q + lane) % 5u;
            memory[1u + q][lane] = bits(static_cast<float>(a));
            if (binary)
            {
                memory[1u + n + q][lane] = bits(static_cast<float>(b));
            }
            sum += a * b;
        }
    }
    auto expected = memory;
    if (kernel.kind == e_kernel::dot)
    {
        expected[dst].fill(bits(static_cast<float>(sum)));
    }
    else
    {
        for (unsigned q = 0; q < n; ++q)
        {
            for (unsigned lane = 0; lane < 4u; ++lane)
            {
                const auto a = std::bit_cast<float>(memory[1u + q][lane]);
                const auto b = binary ? std::bit_cast<float>(memory[1u + n + q][lane]) : 2.0f;
                expected[dst + q][lane] = kernel.kind == e_kernel::copy ? memory[1u + q][lane] :
                    bits(kernel.kind == e_kernel::add ? a + b : a * b);
            }
        }
    }
    unsigned steps = 0, stalls = 0, refused_pc = 0;
    bool refused = false;
    for (; !state.cursor.stopped && steps < 20000u;)
    {
        const auto pc = state.cursor.pc;
        check(pc % 8u == 0u && pc / 8u < words.size(), "PC outside supplied code");
        const auto word = words[pc / 8u];
        const auto result = ee::execute_vu_micro_pair(state, memory, unit,
            static_cast<std::uint32_t>(word), static_cast<std::uint32_t>(word >> 32u));
        if (!result)
        {
            refused = true;
            refused_pc = pc;
            check(state.cursor.pc == pc, "refusal moved PC");
            break;
        }
        ++steps;
        stalls += result->stall;
    }
    check(refused || state.cursor.stopped, "execution work limit");
    if (state.cursor.stopped)
    {
        check(ee::advance_vu_micro_memory(state, memory, unit, 4u), "bounded final publication");
    }
    unsigned output_mismatches = 0u, outside_mismatches = 0u;
    for (unsigned q = 0; q < memory.size(); ++q)
    {
        for (unsigned lane = 0; lane < 4u; ++lane)
        {
            if (memory[q][lane] != expected[q][lane])
            {
                if (q >= dst && q < dst + output_size(kernel.kind, n))
                {
                    ++output_mismatches;
                }
                else
                {
                    ++outside_mismatches;
                }
            }
        }
    }
    std::cout << "execute " << kernel.name << ' ' << n << ' ' << steps << ' '
        << stalls << ' ' << state.cursor.stopped << ' ' << refused << ' '
        << refused_pc << ' ' << output_mismatches << ' ' << outside_mismatches << '\n';
    // Copy has an immediate decrement/conditional-branch dependency.
    // Preserve the native refusal rather than modifying upstream words.
    if (kernel.kind == e_kernel::copy)
    {
        check(refused && refused_pc == 14u * 8u && steps == 14u, "copy branch-gap discriminator");
    }
    else
    {
        check(state.cursor.stopped && !refused && output_mismatches == 0u &&
            outside_mismatches == 0u, "complete arithmetic and sentinel match");
    }
}
}

int main(int argc, char** argv)
{
    check(argc == 2, "usage: probe extracted-word-directory");
    for (const auto& kernel : kernels)
    {
        const auto words = read_code(std::string(argv[1]) + "/" + kernel.name + ".hex", kernel);
        layout_controls(kernel);
        for (unsigned n : {1u, 4u, 14u, 15u, 16u, 17u, 18u, 19u})
        {
            execute(kernel, words, n);
        }
        execute(kernel, words, 341u);
        if (kernel.kind == e_kernel::copy || kernel.kind == e_kernel::scale)
        {
            execute(kernel, words, 500u);
        }
        if (kernel.kind == e_kernel::dot)
        {
            execute(kernel, words, 400u);
        }
    }
}
