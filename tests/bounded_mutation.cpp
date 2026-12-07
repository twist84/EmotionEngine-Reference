#include <ee_reference/device_streams.hpp>
#include <ee_reference/elf.hpp>

#include <array>
#include <cstdint>
#include <span>

namespace d = ee_reference::devices;
namespace elf = ee_reference::elf;

template<std::size_t t_size>
void put(std::array<std::uint8_t,t_size>& bytes, std::size_t offset, std::uint32_t value)
{
    for (unsigned i = 0; i < 4u; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

int main()
{
    // Independent GIF framing oracle: PACKED has one qword per item,
    // REGLIST pairs items, and IMAGE/IMAGE2 ignore NREG.
    std::array<std::uint8_t,2064> gif{};
    for (unsigned format = 0; format < 4u; ++format)
    {
        for (unsigned nreg = 0; nreg < 16u; ++nreg)
        {
            for (unsigned loops = 0; loops <= 8u; ++loops)
            {
                for (unsigned eop = 0; eop < 2u; ++eop)
                {
                    put(gif,0u,loops | (eop << 15u));
                    put(gif,4u,(format << 26u) | (nreg << 28u));
                    const unsigned items = loops * (nreg == 0u ? 16u : nreg);
                    const unsigned qwc = format == 0u ? items : format == 1u ? (items + 1u) / 2u : loops;
                    const std::size_t extent = 16u + 16u * qwc;
                    for (std::size_t size = 0; size <= extent; ++size)
                    {
                        const auto result = d::read_gif_entry(std::span(gif).first(size),0u);
                        if (size == extent)
                        {
                            if (!result || result->next_offset != extent || result->payload_qwords != qwc ||
                                result->tag.eop != (eop != 0u))
                            {
                                return 1;
                            }
                        }
                        else
                        {
                            using e = d::e_stream_error;
                            const auto expected = size == 0u ? e::end : size < 16u ? e::truncated_tag : e::truncated_payload;
                            if (result || result.error() != expected)
                            {
                                return 2;
                            }
                        }
                    }
                }
            }
        }
    }
    // Small valid ELF32/MIPS with one file-backed PT_LOAD. Exhaustive
    // single-bit flips and prefix lengths; accepted parses must stay in range.
    std::array<std::uint8_t,100> image{};
    image[0] = 0x7fu;
    image[1] = 'E';
    image[2] = 'L';
    image[3] = 'F';
    image[4] = 1u;
    image[5] = 1u;
    image[6] = 1u;
    put(image,16u,0x00080002u);
    put(image,20u,1u);
    put(image,28u,52u);
    put(image,40u,0x00200034u);
    put(image,44u,1u);
    put(image,52u,1u);
    put(image,56u,84u);
    put(image,60u,0x1000u);
    put(image,68u,16u);
    put(image,72u,16u);
    put(image,76u,5u);
    put(image,80u,4u);
    for (std::size_t size = 0; size <= image.size(); ++size)
    {
        if (elf::c_file::open(std::span(image).first(size)).has_value() != (size == image.size()))
        {
            return 3;
        }
    }
    for (std::size_t bit = 0; bit < image.size() * 8u; ++bit)
    {
        auto mutated = image;
        mutated[bit / 8u] ^= static_cast<std::uint8_t>(1u << (bit % 8u));
        const auto result = elf::c_file::open(mutated);
        if (!result)
        {
            continue;
        }
        for (std::size_t i = 0; i < result->header().phnum; ++i)
        {
            const auto program = result->program(i);
            const auto bytes = result->program_bytes(i);
            if (!program || !bytes || program->offset > mutated.size() ||
                program->filesz > mutated.size() - program->offset ||
                bytes->size() != program->filesz || bytes->data() != mutated.data() + program->offset)
            {
                return 4;
            }
        }
        if (result->program(result->header().phnum) || result->section(result->header().shnum))
        {
            return 5;
        }
    }
    return 0;
}
