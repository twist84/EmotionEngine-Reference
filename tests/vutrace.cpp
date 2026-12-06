#include <ee_reference/vutrace.hpp>

#include <fstream>
#include <vector>

namespace d = ee_reference::devices;

int main(int argc, char** argv)
{
    std::vector<std::uint8_t> bytes{'V', 'U', 'T', 'R', 3, 0, 0, 0};
    bytes.push_back('R');
    bytes.resize(bytes.size() + d::vutrace_register_count * 16u);
    bytes.push_back('M');
    bytes.resize(bytes.size() + d::vutrace_memory_size);
    bytes.push_back('I');
    bytes.resize(bytes.size() + d::vutrace_memory_size);
    bytes.push_back('P');
    bytes.insert(bytes.end(), {'r', d::vutrace_tpc_index, 8, 0, 0, 0});
    bytes.resize(bytes.size() + 12);
    bytes.insert(bytes.end(), {'m', 0xfc, 0x3f, 1, 2, 3, 4});
    bytes.insert(bytes.end(), {'L', 0xfc, 0x3f, 0, 0, 4, 0, 0, 0});
    bytes.push_back('P');
    auto reader = d::c_vutrace_reader::open(bytes);
    if (!reader || !reader->next().value() || reader->snapshot().pc() != 0 ||
        reader->snapshot().index != 0 || reader->snapshot().load)
    {
        return 1;
    }
    if (!reader->next().value() || reader->snapshot().pc() != 8 ||
        reader->snapshot().index != 1 || reader->snapshot().data[0x3fffu] != 4 ||
        !reader->snapshot().load || reader->snapshot().load->address != 0x3ffcu ||
        reader->next().value())
    {
        return 2;
    }
    auto truncated = d::c_vutrace_reader::open(std::span(bytes).first(bytes.size() - 1));
    if (!truncated || !truncated->next().value())
    {
        return 3;
    }
    const auto missing = truncated->next();
    if (missing || missing.error().code != d::e_vutrace_error::missing_push)
    {
        return 4;
    }
    const std::array<std::uint8_t, 9> incomplete{'V', 'U', 'T', 'R', 3, 0, 0, 0, 'P'};
    auto bad = d::c_vutrace_reader::open(incomplete);
    const auto result = bad->next();
    if (result || result.error().code != d::e_vutrace_error::incomplete_snapshot)
    {
        return 5;
    }
    if (argc == 2)
    {
        std::ofstream output(argv[1], std::ios::binary);
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!output)
        {
            return 6;
        }
    }
    else if (argc != 1)
    {
        return 7;
    }
    bytes[bytes.size() - 16] = 0xfd; // m packet low address byte, now 0x3ffd
    auto outside = d::c_vutrace_reader::open(bytes);
    if (!outside || !outside->next().value())
    {
        return 8;
    }
    const auto overflow = outside->next();
    if (overflow || overflow.error().code != d::e_vutrace_error::memory_range)
    {
        return 9;
    }
    return 0;
}
