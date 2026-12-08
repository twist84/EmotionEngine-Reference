#include "../src/function_comparison_structure.hpp"

#include <cstdlib>
#include <iostream>

namespace
{
using comparison_structure::t_key;
using comparison_structure::project;

void check(bool condition, const char* label)
{
    if (!condition)
    {
        std::cerr << label << '\n';
        std::exit(1);
    }
}
}

int main()
{
    // Two nodes: an ordinary transfer with a delay and a terminal node.
    const t_key original{0x10000000u, 1u, 1u, 0x24840001u, 1u, 2u, 1u, 1u,
        0x03e00008u, 3u, 0u, 0u};
    const t_key expected{1u, 1u, 1u, 2u, 1u, 1u, 3u, 0u, 0u};
    check(project(original) == expected, "exact structural coordinates");
    auto changed = original;
    changed[0] ^= 0x100u;
    changed[3] ^= 1u;
    changed[8] ^= 0x100u;
    check(project(changed) == expected, "instruction differences only");
    for (const auto index : {1u, 5u, 6u, 7u, 9u})
    {
        changed = original;
        changed[index] ^= 1u;
        const auto result = project(changed);
        check(result && *result != expected, "structural difference retained");
    }
    changed = original;
    changed[7] = 0xffffffffu;
    check(project(changed).has_value() && project(changed) != expected, "external placeholder retained");
    changed[7] = 2u;
    check(!project(changed), "invalid internal ordinal");
    changed = original;
    changed[2] = 2u;
    check(!project(changed), "invalid delay flag");
    changed = original;
    changed[6] = 2u;
    check(!project(changed), "invalid executes-delay flag");
    changed = original;
    changed[4] = 0xffffffffu;
    check(!project(changed), "excess edge count");
    check(!project(t_key{}), "empty shape");
    for (std::size_t size = 1u; size < original.size(); ++size)
    {
        // The first node alone has an invalid internal target; all other prefixes truncate a node.
        check(!project(std::span(original).first(size)), "truncated shape");
    }
    for (unsigned i = 0u; i < 32u; ++i)
    {
        check(project(original) == expected, "deterministic repeat");
    }
    return 0;
}
