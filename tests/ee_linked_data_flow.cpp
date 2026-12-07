#include <ee_reference/ee_linked_data_flow.hpp>

namespace a = ee_reference::analysis;
namespace elf = ee_reference::elf;

using t_bytes = std::array<std::uint8_t, 256>;

void put(t_bytes& bytes, std::size_t offset, std::uint32_t value, unsigned size = 4)
{
    for (unsigned i = 0; i < size; ++i)
    {
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
}

t_bytes fixture(bool overlap = false)
{
    t_bytes bytes{};
    bytes[0] = 0x7f;
    bytes[1] = 'E'; bytes[2] = 'L'; bytes[3] = 'F';
    bytes[4] = 1; bytes[5] = 1; bytes[6] = 1;
    put(bytes, 16, 2, 2);
    put(bytes, 18, 8, 2);
    put(bytes, 20, 1);
    put(bytes, 24, 0x1000);
    put(bytes, 28, 52);
    put(bytes, 40, 52, 2);
    put(bytes, 42, 32, 2);
    put(bytes, 44, overlap ? 2u : 1u, 2);
    put(bytes, 52, 1);
    put(bytes, 56, 128);
    put(bytes, 60, 0x1000);
    put(bytes, 68, 12);
    put(bytes, 72, 16);
    put(bytes, 76, 5);
    put(bytes, 80, 4);
    if (overlap)
    {
        // Non-X BSS overlaps only the return's delay word.
        put(bytes, 84, 1);
        put(bytes, 88, 192);
        put(bytes, 92, 0x1008);
        put(bytes, 104, 4);
        put(bytes, 108, 6);
        put(bytes, 112, 4);
    }
    put(bytes, 128, 0x24080007);
    put(bytes, 132, 0x03e00008);
    put(bytes, 136, 0xaf880004);
    return bytes;
}

int main()
{
    using e = a::e_ee_linked_data_flow_error;
    const auto bytes = fixture();
    const auto file = elf::c_file::open(bytes);
    if (!file)
    {
        return 1;
    }
    const auto result = a::inspect_ee_linked_data_flow(*file, 0x1000, 0x8000);
    if (!result || result->mappings.size() != 3 || result->mapping_work != 3 ||
        result->flow.nodes.size() != 2 || result->mappings[2].file_offset != 136 ||
        !result->flow.nodes[1].delay_address || result->flow.nodes[1].delay_address->address != 0x8004)
    {
        return 2;
    }
    const auto check = [&](auto r, e error) { return !r && r.error() == error; };
    if (!check(a::inspect_ee_linked_data_flow(*file, 0x1001), e::invalid_entry) ||
        !check(a::inspect_ee_linked_data_flow(*file, 0x100c), e::unmapped_entry) ||
        !check(a::inspect_ee_linked_data_flow(*file, 0x1000, {}, 1), e::node_limit) ||
        !check(a::inspect_ee_linked_data_flow(*file, 0x1000, {}, 4096, 1), e::work_limit) ||
        !check(a::inspect_ee_linked_data_flow(*file, 0x1000, {}, 4096, 65536, 2), e::mapping_limit) ||
        !check(a::inspect_ee_linked_data_flow(*file, 0x1000, {}, 4096, 65536, 0), e::mapping_limit))
    {
        return 3;
    }
    const auto overlapped = fixture(true);
    const auto overlap = elf::c_file::open(overlapped);
    if (!overlap)
    {
        return 4;
    }
    const auto report = a::inspect_ee_linked_data_flow(*overlap, 0x1000, 0x8000);
    if (!report || report->mapping_work != 6 || report->mappings.size() != 3 ||
        report->mappings[2].error != a::e_mapping_error::ambiguous ||
        report->mappings[2].word || report->flow.graph.nodes[1].boundary != a::e_ee_boundary::missing_delay ||
        report->flow.nodes[1].delay_address)
    {
        return 5;
    }
    auto object = fixture();
    put(object, 16, 1, 2);
    const auto rel = elf::c_file::open(object);
    if (!rel || !check(a::inspect_ee_linked_data_flow(*rel, 0x1000), e::unsupported_file))
    {
        return 6;
    }
    return 0;
}
