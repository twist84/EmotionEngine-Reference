#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// Original adapter: controlled key, reachable pairs and JIT result.
// Neither callable is executed; this tests lookup and feedback only.
using ProgramFn = void (*)();
void pretranslated() { std::abort(); }
void compiled() { std::abort(); }

std::uint8_t g_vu1_code[16384]{};
std::uint32_t g_generation[2]{1, 1};
std::uint64_t g_last_key = 0, supplied_key = 0;
unsigned reach_calls = 0, jit_calls = 0, supplied_mode = 0;
bool jit_available = false;
std::string sink_path;
struct s_options
{
    std::function<void(const std::string&, const std::uint8_t*, std::size_t)> on_vu_program;
} g_options;

void check(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

#include "candidate.inc"
EntryCache g_entries[2048];

std::vector<std::uint32_t> reachable(const std::uint8_t* code,
    std::uint32_t mask, std::uint32_t address)
{
    check(code == g_vu1_code && mask == 16383u, "reachability adapter");
    ++reach_calls;
    const auto pc = address & mask;
    return {pc + 8u, pc};
}

std::uint64_t program_key(const std::uint8_t* code,
    const std::vector<std::uint32_t>& pcs, std::uint32_t address)
{
    check(code == g_vu1_code && pcs.size() == 2u &&
        pcs[0] == address + 8u && pcs[1] == address, "key adapter");
    return supplied_key;
}

namespace jit
{
int mode()
{
    return static_cast<int>(supplied_mode);
}
}

ProgramFn jit_program(std::uint64_t key, std::uint32_t)
{
    check(key == supplied_key, "JIT key");
    ++jit_calls;
    return jit_available ? compiled : nullptr;
}

std::string record_dir()
{
    return sink_path;
}

#include "lookup.inc"

namespace
{
std::unordered_map<std::string, std::vector<std::uint8_t>> captures;

unsigned callable(ProgramFn fn)
{
    check(fn == nullptr || fn == pretranslated || fn == compiled, "callable identity");
    return fn == nullptr ? 0u : fn == pretranslated ? 1u : 2u;
}

std::string capture_name(std::uint64_t key, unsigned address)
{
    char name[64];
    std::snprintf(name, sizeof name, "%016llX_%04X.bin",
        static_cast<unsigned long long>(key), address & 16383u);
    return name;
}

std::size_t record_count()
{
    if (sink_path.empty())
    {
        return captures.size();
    }
    if (!std::filesystem::exists(sink_path))
    {
        return 0u;
    }
    return static_cast<std::size_t>(std::distance(
        std::filesystem::directory_iterator(sink_path),
        std::filesystem::directory_iterator{}));
}

std::vector<std::uint8_t> captured(const std::string& name)
{
    if (sink_path.empty())
    {
        return captures.at(name);
    }
    std::ifstream file(std::filesystem::path(sink_path) / name, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

void observe(std::string_view label, unsigned address, unsigned expected_fn,
    unsigned expected_jit, unsigned expected_reach, unsigned expected_compile,
    bool expected_record, std::uint64_t expected_key, unsigned expected_candidates)
{
    const auto old_count = record_count();
    const auto old_reach = reach_calls, old_jit = jit_calls;
    const auto fn = lookup(address);
    const auto& cache = g_entries[(address & 16383u) >> 3u];
    check(callable(fn) == expected_fn && callable(cache.jit) == expected_jit, "lookup callable");
    check(reach_calls - old_reach == expected_reach &&
        jit_calls - old_jit == expected_compile, "lookup adapter calls");
    check(cache.generation == g_generation[1] && cache.key == expected_key &&
        cache.candidates.size() == expected_candidates, "cache state");
    check(g_last_key == (expected_reach ? expected_key : 0u), "last-key observation");
    check(record_count() == old_count + (expected_record ? 1u : 0u), "record count");
    if (expected_record)
    {
        const auto bytes = captured(capture_name(expected_key, address));
        check(bytes.size() == sizeof g_vu1_code &&
            std::equal(bytes.begin(), bytes.end(), g_vu1_code), "exact resident capture");
    }
    std::cout << label << ' ' << callable(fn) << ' ' << callable(cache.jit) << ' '
        << reach_calls - old_reach << ' ' << jit_calls - old_jit << ' '
        << (record_count() - old_count) << ' ' << cache.candidates.size() << '\n';
}

void matrix(bool updated, bool enabled)
{
    unsigned index = 0;
    for (bool translated : {false, true})
    {
        for (unsigned mode = 0u; mode < 4u; ++mode)
        {
            for (bool available : {false, true})
            {
                const unsigned address = 0x100u + index * 16u;
                supplied_key = 0x1000u + index;
                supplied_mode = mode;
                jit_available = available;
                if (translated)
                {
                    g_programs.emplace(supplied_key, pretranslated);
                }
                const bool replace = mode == 2u || (mode == 1u && !translated);
                const bool compare = mode == 3u;
                const unsigned fn = replace ? (available ? 2u : 0u) : (translated ? 1u : 0u);
                const unsigned jit_fn = compare && available ? 2u : 0u;
                const bool record = enabled && (updated ? !translated : fn == 0u);
                const auto label = "matrix-" + std::to_string(index);
                observe(label, address, fn, jit_fn, 1u, replace || compare ? 1u : 0u,
                    record, supplied_key, 1u);
                ++index;
            }
        }
    }
}

void cache_controls(bool enabled, bool updated)
{
    constexpr unsigned address = 0x400u;
    constexpr std::uint64_t first_key = 0x2000u, next_key = 0x2001u;
    supplied_key = first_key;
    supplied_mode = 1u;
    jit_available = true;
    g_vu1_code[address] = 1u;
    observe("fresh", address, 2u, 0u, 1u, 1u, enabled && updated, first_key, 1u);
    observe("same-generation", address, 2u, 0u, 0u, 0u, false, first_key, 1u);
    ++g_generation[1];
    g_vu1_code[0x700u] = 7u;
    observe("outside-candidate", address, 2u, 0u, 0u, 0u, false, first_key, 1u);
    ++g_generation[1];
    g_vu1_code[address] = 2u;
    observe("same-key-new-bytes", address, 2u, 0u, 1u, 1u, false, first_key, 2u);
    if (enabled && updated)
    {
        const auto bytes = captured(capture_name(first_key, address));
        check(bytes.size() == sizeof g_vu1_code && bytes[address] == 1u &&
            bytes[0x700u] == 0u, "dedup preserves original capture");
    }
    ++g_generation[1];
    supplied_key = next_key;
    g_vu1_code[address] = 3u;
    observe("new-key", address, 2u, 0u, 1u, 1u, enabled && updated, next_key, 3u);
    observe("masked-entry-alias", address + 16384u, 2u, 0u, 0u, 0u, false, next_key, 3u);
    observe("distinct-entry", address + 32u, 2u, 0u, 1u, 1u, enabled && updated, next_key, 1u);
    ++g_generation[1];
    g_vu1_code[address] = 1u;
    observe("prior-candidate", address, 2u, 0u, 0u, 0u, false, first_key, 3u);
}
}

int main(int argc, char** argv)
{
    check(argc == 4, "usage: probe old|new callback|file|disabled directory");
    const std::string_view revision(argv[1]), sink(argv[2]);
    check(revision == "old" || revision == "new", "revision");
    check(sink == "callback" || sink == "file" || sink == "disabled", "sink");
    if (sink == "callback")
    {
        g_options.on_vu_program = [](const std::string& name,
            const std::uint8_t* data, std::size_t size)
        {
            check(size == sizeof g_vu1_code, "callback size");
            check(captures.emplace(name, std::vector<std::uint8_t>(data, data + size)).second,
                "duplicate callback");
        };
    }
    else if (sink == "file")
    {
        sink_path = argv[3];
        check(!std::filesystem::exists(sink_path), "fresh output directory");
    }
    matrix(revision == "new", sink != "disabled");
    cache_controls(sink != "disabled", revision == "new");
}
