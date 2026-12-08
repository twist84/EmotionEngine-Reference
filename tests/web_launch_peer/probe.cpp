#include <algorithm>
#include <array>
#include <bit>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

// Original bounded adapter. Only the extracted peer loader is executed;
// disc, registry, patching and kernel callbacks are explicit fixture policies.
static_assert(std::endian::native == std::endian::little);
constexpr unsigned kRamSize = 65536u, kScratchpadSize = 16384u;
constexpr std::uint32_t kScratchpadBase = 0x70000000u, kUnwind = 0x80000000u;
std::uint8_t g_ram[kRamSize], g_spr[kScratchpadSize];
struct Cpu
{
    std::uint32_t pc;
    std::int64_t budget;
};
Cpu g_cpu;
std::string events, active, requested_path, requested_name;
std::vector<std::uint8_t> image;
bool handler, present, directory, translated, readable, boot_alias;
unsigned resets, argc_seen, argv_seen, gp_seen;
constexpr std::uint8_t sentinel = 0xa5u;
constexpr std::uint32_t entry_point = 0x2000u, old_pc = 0x1234u;

void check(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

std::uint32_t physical(std::uint32_t address)
{
    return address;
}

template<typename t_value>
void store(std::uint8_t* destination, t_value value)
{
    std::memcpy(destination, &value, sizeof value);
}

void watch_span(std::uint32_t address, std::size_t size, const char* label)
{
    check(std::string_view(label) == "boot:load_exec", "watch label");
    if (address == 0x2000u)
    {
        check(size == 4u && g_ram[address] == 0x11u &&
            g_ram[address + 4u] == sentinel, "copy before watch, zero fill after watch");
    }
    else
    {
        check(address == 0x3000u && size == 0u, "zero-only segment watch");
    }
    events += 'W';
}

namespace disc
{
constexpr std::uint32_t kSector = 2048u;
struct s_file
{
    std::uint32_t size, sector;
    bool directory;
};

std::optional<s_file> find(const std::string& path)
{
    events += 'F';
    requested_path = path;
    if (!present)
    {
        return std::nullopt;
    }
    return s_file{static_cast<std::uint32_t>(image.size()), 7u, directory};
}

bool read(std::uint32_t sector, std::uint32_t count, std::uint8_t* destination)
{
    events += 'D';
    check(sector == 7u && count == 2u, "sector rounding");
    if (readable)
    {
        std::fill_n(destination, count * kSector, std::uint8_t{0});
        std::copy(image.begin(), image.end(), destination);
    }
    return readable;
}
}

bool select_program(const std::string& name)
{
    events += 'S';
    requested_name = name;
    if (translated)
    {
        active = boot_alias ? "" : name;
    }
    return translated;
}

const std::string& active_program()
{
    return active;
}

void apply_patches(bool boot)
{
    check(boot && active.empty(), "boot patch policy");
    events += 'P';
}

namespace kernel
{
bool in_handler()
{
    events += 'H';
    return handler;
}

void reset()
{
    events += 'R';
    ++resets;
}

void start_main_thread(std::uint32_t entry, std::uint32_t gp,
    std::uint32_t argc, std::uint32_t argv)
{
    events += 'T';
    argc_seen = argc;
    argv_seen = argv;
    gp_seen = gp;
    g_cpu = {entry, -777};
}
}

#include "loader.inc"

namespace
{
void put(std::size_t offset, std::uint32_t value, unsigned width = 4u)
{
    for (unsigned i = 0u; i < width; ++i)
    {
        image[offset + i] = static_cast<std::uint8_t>(value >> (i * 8u));
    }
}

void segment(unsigned index, unsigned offset, std::uint32_t address,
    unsigned filesz, unsigned memsz)
{
    const auto at = 52u + index * 32u;
    put(at, 1u);
    put(at + 4u, offset);
    put(at + 8u, address);
    put(at + 16u, filesz);
    put(at + 20u, memsz);
}

void prepare(std::int64_t budget)
{
    events.clear();
    requested_path.clear();
    requested_name.clear();
    active = "PREVIOUS";
    handler = directory = boot_alias = false;
    present = translated = readable = true;
    resets = argc_seen = argv_seen = gp_seen = 0u;
    g_cpu = {old_pc, budget};
    std::fill_n(g_ram, kRamSize, sentinel);
    std::fill_n(g_spr, kScratchpadSize, sentinel);
    image.assign(2300u, 0u);
    put(0u, 0x464c457fu);
    image[4] = image[5] = image[6] = 1u;
    put(16u, 2u, 2u);
    put(18u, 8u, 2u);
    put(20u, 1u);
    put(24u, entry_point);
    put(28u, 52u);
    put(40u, 52u, 2u);
    put(42u, 32u, 2u);
    put(44u, 3u, 2u);
    segment(0u, 0x200u, entry_point, 4u, 8u);
    segment(1u, 0x210u, kScratchpadBase + 16u, 4u, 8u);
    segment(2u, 0x220u, 0x3000u, 0u, 8u);
    for (unsigned i = 0; i < 4u; ++i)
    {
        image[0x200u + i] = static_cast<std::uint8_t>(0x11u + i);
        image[0x210u + i] = static_cast<std::uint8_t>(0x21u + i);
    }
}

void run_case(unsigned id, const char* name, const std::string& path,
    const std::string& expected_name, std::vector<std::string> args,
    std::int64_t budget, const std::string& order)
{
    prepare(budget);
    switch (id)
    {
    case 0: handler = true; break;
    case 1: present = false; break;
    case 2: directory = true; break;
    case 3: translated = false; break;
    case 4: readable = false; break;
    case 5: image[0] = 0u; break;
    case 6: segment(2u, 0x220u, 0x3000u, 8u, 4u); break;
    case 8: boot_alias = true; break;
    default: break;
    }
    const bool success = id >= 7u;
    check(load_exec(g_cpu, path, args) == success, "return status");
    check(events == order, "callback order");
    check(requested_path == (id == 0u ? "" : path), "original disc path");
    check(requested_name == (id < 3u ? "" : expected_name), "normalized registry name");
    check(active == (id < 4u ? "PREVIOUS" : id == 8u ? "" : expected_name), "active registry");
    check(resets == (id >= 5u ? 1u : 0u), "reset count");
    check(g_cpu.pc == (success ? entry_point | kUnwind : old_pc), "entry/unwind");
    check(g_cpu.budget == budget, "budget preservation");
    std::array<std::uint8_t, kRamSize> ram;
    std::array<std::uint8_t, kScratchpadSize> spr;
    ram.fill(sentinel);
    spr.fill(sentinel);
    if (id >= 6u)
    {
        for (unsigned i = 0; i < 4u; ++i)
        {
            ram[entry_point + i] = static_cast<std::uint8_t>(0x11u + i);
            spr[16u + i] = static_cast<std::uint8_t>(0x21u + i);
        }
        std::fill_n(ram.begin() + entry_point + 4u, 4u, std::uint8_t{0});
        std::fill_n(spr.begin() + 20u, 4u, std::uint8_t{0});
    }
    if (success)
    {
        std::fill_n(ram.begin() + 0x3000u, 8u, std::uint8_t{0});
        args.insert(args.begin(), path);
        check(argc_seen == args.size() && argv_seen == 0x800u && gp_seen == 0u, "thread arguments");
        auto payload = 0x800u + static_cast<unsigned>(4u * (args.size() + 1u));
        const auto word = [&](unsigned at, unsigned value)
        {
            for (unsigned i = 0u; i < 4u; ++i)
            {
                ram[at + i] = static_cast<std::uint8_t>(value >> (8u * i));
            }
        };
        for (unsigned i = 0u; i < args.size(); ++i)
        {
            word(0x800u + i * 4u, payload);
            for (const char ch : args[i])
            {
                ram[payload++] = static_cast<std::uint8_t>(ch);
            }
            ram[payload++] = 0u;
        }
        word(0x800u + static_cast<unsigned>(args.size()) * 4u, 0u);
    }
    else
    {
        check(argc_seen == 0u && argv_seen == 0u, "no thread publication");
    }
    check(std::equal(ram.begin(), ram.end(), g_ram), "complete RAM sentinel/segment/argv");
    check(std::equal(spr.begin(), spr.end(), g_spr), "complete scratchpad sentinel/segment");
    std::cout << name << ' ' << success << ' ' << events << ' ' << resets << ' '
        << g_cpu.pc << ' ' << argc_seen << ' ' << g_cpu.budget << '\n';
}
}

int main()
{
    const std::string path = "cdrom0:\\DIR\\next.elf;1";
    const std::string key = "NEXT.ELF";
    run_case(0u, "handler", path, key, {}, 42, "H");
    run_case(1u, "missing", path, key, {}, 42, "HF");
    run_case(2u, "directory", path, key, {}, 42, "HF");
    run_case(3u, "untranslated", path, key, {}, 42, "HFS");
    run_case(4u, "read-failure", path, key, {}, 42, "HFSD");
    run_case(5u, "invalid-magic", path, key, {}, 42, "HFSDR");
    run_case(6u, "later-rejected-segment", path, key, {}, 42, "HFSDRW");
    run_case(7u, "secondary", path, key, {"", "arg"}, 42, "HFSDRWWT");
    run_case(8u, "boot-alias", "cdrom0:/boot.elf;1", "BOOT.ELF", {}, 0, "HFSDRWWTP");
    run_case(9u, "argument-boundary", "next.elf", key,
        std::vector<std::string>(16u, std::string(256u, 'a')), -17, "HFSDRWWT");
}
