#include <ee_reference/mwo_header.hpp>

#include <array>

namespace elf = ee_reference::elf;
using extent = elf::e_mwo_payload_extent;

int main()
{
    std::array<std::uint8_t,76> bytes{};
    bytes[0]='M'; bytes[1]='W'; bytes[2]='o';
    bytes[12]=8u; bytes[16]=4u; bytes[24]=0x10u; bytes[28]=0x20u;
    bytes[32]=0xffu;
    for (unsigned version = 0u; version < 256u; ++version)
    {
        bytes[3]=static_cast<std::uint8_t>(version);
        const auto h = elf::observe_mwo_header(bytes);
        if (!h || h->version_raw != version || h->word_18 != 16u ||
            h->word_1c != 32u || h->initializer_extent() != 16u ||
            h->raw_name()[0] != 0xffu || h->raw_header.size() != 64u ||
            h->file_size != 76u || h->candidate_file_size != 76u ||
            h->extent != extent::equal ||
            static_cast<bool>(elf::read_mwo3(bytes)) != (version == '3'))
        {
            return 1;
        }
    }
    const auto short_payload = elf::observe_mwo_header(std::span(bytes).first(64u));
    if (!short_payload || short_payload->extent != extent::shorter)
    {
        return 2;
    }
    bytes[12]=0u; bytes[16]=0u; bytes[28]=0u;
    const auto extra = elf::observe_mwo_header(bytes);
    if (!extra || extra->extent != extent::longer || extra->initializer_ordered() ||
        extra->initializer_extent())
    {
        return 3;
    }
    for (unsigned i=12u;i<20u;++i)
    {
        bytes[i]=0xffu;
    }
    const auto large = elf::observe_mwo_header(bytes);
    if (!large || large->candidate_file_size != 8589934654ULL ||
        large->extent != extent::shorter)
    {
        return 4;
    }
    for (std::size_t n=0u;n<64u;++n)
    {
        const auto result = elf::observe_mwo_header(std::span(bytes).first(n));
        if (result || result.error() != elf::e_mwo_header_error::short_header)
        {
            return 5;
        }
    }
    bytes[0]='X';
    const auto bad = elf::observe_mwo_header(bytes);
    if (bad || bad.error() != elf::e_mwo_header_error::bad_identifier)
    {
        return 6;
    }
    return 0;
}
