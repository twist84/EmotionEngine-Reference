#include <ee_reference/vu_uploads.hpp>

#include <array>
#include <fstream>

namespace ee = ee_reference;
namespace d = ee_reference::devices;

template<std::size_t t_size>
void put(std::array<std::uint8_t, t_size>& bytes, std::size_t offset, std::uint32_t word)
{
    for (unsigned i = 0; i < 4; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(word >> (i * 8u));
    }
}

int main(int argc, char** argv)
{
    std::array<std::uint8_t, 40> bytes{};
    put(bytes, 0, 0x4a0201ffu);
    put(bytes, 4, 0x12345678u);
    put(bytes, 8, 0x800002ffu);
    put(bytes, 12, 0x11111111u);
    put(bytes, 16, 0x000002ffu);
    put(bytes, 20, 0x14000000u);
    put(bytes, 24, 0x4a010000u);
    put(bytes, 28, 0x22222222u);
    put(bytes, 32, 0x800002ffu);
    const auto vu0 = d::reconstruct_mpg(bytes, ee::e_vu_unit::vu0);
    if (!vu0 || vu0->commands != 4 || vu0->uploads != 2 ||
        vu0->written_pairs != 3 || vu0->known_pairs != 2 ||
        vu0->overwritten_pairs != 1 || vu0->launch_markers != 1)
    {
        return 1;
    }
    const auto* first = vu0->at_pc(0);
    const auto* last = vu0->at_pc(0xff8u);
    if (!first || !last || first->lower != 0x22222222u || first->writes != 2 ||
        first->command_offset != 24 || first->payload_offset != 28 ||
        last->lower != 0x12345678u || last->upper != 0x800002ffu ||
        vu0->at_pc(8) || vu0->at_pc(1) || vu0->at_pc(0x1000u))
    {
        return 2;
    }
    const auto vu1 = d::reconstruct_mpg(bytes, ee::e_vu_unit::vu1);
    if (!vu1 || vu1->known_pairs != 3 || vu1->overwritten_pairs != 0 ||
        !vu1->at_pc(0x1000u) || vu1->at_pc(0x1000u)->lower != 0x11111111u)
    {
        return 3;
    }
    const auto truncated = d::reconstruct_mpg(std::span(bytes).first(35), ee::e_vu_unit::vu0);
    if (truncated || truncated.error().offset != 24 ||
        truncated.error().framing_error != d::e_stream_error::truncated_payload)
    {
        return 4;
    }
    const auto limited = d::reconstruct_mpg(bytes, ee::e_vu_unit::vu0, {}, 1);
    if (limited || limited.error().code != d::e_mpg_error::command_limit ||
        limited.error().offset != 20)
    {
        return 5;
    }
    std::array<std::uint8_t, 2052> zero_count{};
    put(zero_count, 0, 0x4a0007ffu);
    const auto full = d::reconstruct_mpg(zero_count, ee::e_vu_unit::vu1);
    if (!full || full->known_pairs != 256 || !full->at_pc(0x3ff8u) ||
        !full->at_pc(0) || !full->at_pc(0x7f0u) || full->at_pc(0x7f8u))
    {
        return 6;
    }
    if (argc == 2)
    {
        std::ofstream output(argv[1], std::ios::binary);
        output.write(reinterpret_cast<const char*>(bytes.data()),
                     static_cast<std::streamsize>(bytes.size()));
        if (!output)
        {
            return 7;
        }
    }
    else if (argc != 1)
    {
        return 8;
    }
    return 0;
}
