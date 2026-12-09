#include "candidate_browser.hpp"

#include <array>
#include <iostream>

namespace
{
void put(std::span<std::uint8_t> data, std::size_t offset, std::uint32_t value, unsigned width = 4)
{
    for (unsigned i = 0; i < width; ++i)
    {
        data[offset + i] = static_cast<std::uint8_t>(value >> (i * 8u));
    }
}

std::array<std::uint8_t, 320> fixture()
{
    std::array<std::uint8_t, 320> data{};
    data[0] = 0x7f; data[1] = 'E'; data[2] = 'L'; data[3] = 'F';
    data[4] = 1; data[5] = 1; data[6] = 1;
    put(data, 16, 2, 2); put(data, 18, 8, 2); put(data, 20, 1);
    put(data, 24, 0x1000); put(data, 28, 52); put(data, 32, 84);
    put(data, 36, 0x00920000); put(data, 40, 52, 2);
    put(data, 42, 32, 2); put(data, 44, 1, 2);
    put(data, 46, 40, 2); put(data, 48, 2, 2);
    put(data, 52, 1); put(data, 56, 256); put(data, 60, 0x1000);
    put(data, 68, 16); put(data, 72, 16); put(data, 76, 5); put(data, 80, 4);
    put(data, 128, 1); put(data, 132, 6); put(data, 136, 0x1000);
    put(data, 140, 256); put(data, 144, 16);
    put(data, 256, 0x0c000402); // JAL 0x1008
    put(data, 264, 0x03e00008); // JR RA
    return data;
}
}

int main()
{
    const auto bytes = fixture();
    const auto scan = ee_ida::scan(bytes);
    if (!scan || scan->rows.empty() || scan->retained == 0 ||
        scan->rows.front().evidence.address != 0x1000 ||
        scan->rows.front().evidence.first_word != 0x0c000402 ||
        scan->rows.front().instruction.empty())
    {
        return 1;
    }
    if (ee_ida::scan(std::span<const std::uint8_t>{}) ||
        ee_ida::scan(std::span<const std::uint8_t>(bytes).first(10)))
    {
        return 2;
    }
    const auto& row = scan->rows.front();
    const auto to_ea = [](std::uint64_t offset) -> std::optional<std::uint64_t>
    {
        return offset + 0x8000;
    };
    const auto to_offset = [](std::uint64_t ea) -> std::optional<std::uint64_t>
    {
        return ea - 0x8000;
    };
    const auto read = [&](std::uint64_t ea) -> std::optional<std::uint8_t>
    {
        if (ea < 0x8000 || ea - 0x8000 >= bytes.size())
        {
            return std::nullopt;
        }
        return bytes[static_cast<std::size_t>(ea - 0x8000)];
    };
    if (ee_ida::mapped_word(row, to_ea, to_offset, read) != 0x8100)
    {
        return 3;
    }
    const auto patched = [&](std::uint64_t ea) -> std::optional<std::uint8_t>
    {
        return ea == 0x8101 ? std::optional<std::uint8_t>(0xff) : read(ea);
    };
    const auto unloaded = [&](std::uint64_t ea) -> std::optional<std::uint8_t>
    {
        return ea == 0x8102 ? std::nullopt : read(ea);
    };
    const auto alias = [](std::uint64_t ea) -> std::optional<std::uint64_t>
    {
        return ea - 0x8000 + 4;
    };
    if (ee_ida::mapped_word(row, to_ea, to_offset, patched) ||
        ee_ida::mapped_word(row, to_ea, to_offset, unloaded) ||
        ee_ida::mapped_word(row, to_ea, alias, read))
    {
        return 4;
    }
    auto missing = row;
    missing.evidence.file_offset.reset();
    if (ee_ida::mapped_word(missing, to_ea, to_offset, read))
    {
        return 5;
    }
    std::cout << "Native entry audit and mapped-word refusal controls passed\n";
    const auto hex_digest = [](std::span<const std::uint8_t> data)
    {
        constexpr char digits[] = "0123456789abcdef";
        std::string result;
        for (const auto byte : ee_ida::sha256(data))
        {
            result += digits[byte >> 4];
            result += digits[byte & 15];
        }
        return result;
    };
    const std::array<std::uint8_t, 3> abc{'a', 'b', 'c'};
    const std::array<std::uint8_t, 56> zeros{};
    std::vector<std::uint8_t> million(1000000, 'a');
    if (hex_digest({}) != "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855" ||
        hex_digest(abc) != "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" ||
        hex_digest(zeros) != "d4817aa5497628e7c77e6b606107042bbba3130888c5f47a375e6179be789fbb" ||
        hex_digest(million) != "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0")
    {
        return 6;
    }
    const auto digest = ee_ida::sha256(bytes);
    auto changed = bytes;
    changed.back() ^= 1u;
    using ee_ida::e_identity;
    if (ee_ida::verify_identity(bytes, bytes.size(), digest) != e_identity::match ||
        ee_ida::verify_identity(changed, bytes.size(), digest) != e_identity::digest_mismatch ||
        ee_ida::verify_identity(bytes, bytes.size() - 1, digest) != e_identity::size_mismatch ||
        ee_ida::verify_identity(bytes, bytes.size(), std::nullopt) != e_identity::unavailable ||
        ee_ida::verify_identity(bytes, bytes.size(), ee_ida::t_digest{}) != e_identity::unavailable)
    {
        return 7;
    }
    using ee_ida::e_database_item;
    using ee_ida::e_database_relation;
    if (ee_ida::observe_database(0x8100, 0x8100, 0x8100, e_database_item::code).relation !=
            e_database_relation::existing_entry ||
        ee_ida::observe_database(0x8100, 0x8000, 0x8100, e_database_item::code).relation !=
            e_database_relation::within_function ||
        ee_ida::observe_database(0x8100, std::nullopt, 0x8100, e_database_item::tail).relation !=
            e_database_relation::chunk_only ||
        ee_ida::observe_database(0x8100, std::nullopt, std::nullopt, e_database_item::data).relation !=
            e_database_relation::unowned ||
        ee_ida::observe_database(std::nullopt, 0x8000, 0x8100, e_database_item::code).relation !=
            e_database_relation::unmapped)
    {
        return 8;
    }
    std::cout << "SHA-256 known-answer, ELF identity and database relationship controls passed\n";
    return 0;
}
