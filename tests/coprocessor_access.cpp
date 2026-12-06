#include <ee_reference/coprocessor_access.hpp>
#include <ee_reference/cop0_transfer.hpp>

namespace ee = ee_reference;

static_assert(!ee::observe_cop0_write(1, 0xffffffffu).register_value);
static_assert(!ee::observe_cop0_write(8, 0xffffffffu).register_value);
static_assert(!ee::observe_cop0_write(13, 0xffffffffu).register_value);
static_assert(!ee::observe_cop0_write(15, 0xffffffffu).register_value);
static_assert(!ee::observe_cop0_write(32, 0xffffffffu).register_value);
static_assert(ee::observe_cop0_write(11, 0).register_value == 0u);
static_assert(ee::observe_cop0_write(11, 0).cause_clear_mask == 0x8000u);
static_assert(ee::observe_cop0_write(6, 47).random_value == 47u);
static_assert(!ee::observe_cop0_write(6, 48).random_value);
static_assert(ee::observe_cop0_write(6, 48).register_value == 48u);
static_assert(ee::observe_cfc1(0, 1, 0xffffffffu, 0x1234u) == 0x1234u);
static_assert(ee::observe_cfc1(15, 1, 0xffffffffu, 0x1234u) == 0x1234u);
static_assert(ee::observe_cfc1(16, 1, 0xffffffffu, 0) == 0x0183c079u);
static_assert(ee::observe_cfc1(31, 1, 0, 0) == 0x01000001u);
static_assert(!ee::observe_cfc1(31, 0, 0xffffffffu, 0));
static_assert(!ee::observe_cfc1(32, 1, 0, 0));
static_assert(!ee::observe_ctc1(0, 0xffffffffu));
static_assert(!ee::observe_ctc1(30, 0xffffffffu));
static_assert(ee::observe_ctc1(31, 0xffffffffu) == 0xffffffffu);

int main()
{
    for (unsigned index = 0; index < 32; ++index)
    {
        const auto read = ee::observe_cfc1(index, 1, 0xffffffffu, 0x1234u);
        if (read != (index < 16 ? 0x1234u : 0x0183c079u) ||
            ee::observe_ctc1(index, 0).has_value() != (index == 31))
        {
            return 1;
        }
        const auto write = ee::observe_cop0_write(index, 0x12345678u);
        const bool ignored = index == 1 || index == 8 || index == 13 || index == 15;
        if (write.register_value.has_value() == ignored ||
            write.cause_clear_mask != (index == 11 ? 0x8000u : 0u) ||
            write.random_value.has_value())
        {
            return 2;
        }
    }
    using status = ee::e_cop0_transfer_status;
    using bank = ee::e_cop0_transfer_bank;
    using value_status = ee::e_cop0_transfer_value_status;
    // Exhaust all low fields and register numbers in both directions.
    unsigned recognized = 0u;
    for (unsigned direction = 0u; direction < 2u; ++direction)
    {
        for (unsigned rd = 0u; rd < 32u; ++rd)
        {
            for (unsigned low = 0u; low < 2048u; ++low)
            {
                const auto word = 0x40010000u | (direction << 23u) | (rd << 11u) | low;
                const auto transfer = ee::classify_cop0_transfer(word);
                const bool expected = rd == 24u ? (low == 0u || (low >= 2u && low <= 7u)) :
                    rd == 25u ? (low == 0u || low == 1u || low == 3u) : low == 0u;
                if (transfer.status != (expected ? status::recognized : status::outside_fields) ||
                    transfer.rt != 1u || transfer.write != (direction != 0u))
                {
                    return 3;
                }
                recognized += expected ? 1u : 0u;
                if (expected)
                {
                    const auto projection = ee::project_cop0_transfer_value(
                        word, true, 0x80000001u, 0x12345678abcdef01ull, false);
                    if (projection.status != (direction == 0u ? value_status::read_low64 : value_status::write_low32) ||
                        projection.value != (direction == 0u ? 0xffffffff80000001ull : 0xabcdef01ull) ||
                        projection.sync_p_for_guaranteed_update != (direction != 0u))
                    {
                        return 4;
                    }
                }
            }
        }
    }
    if (recognized != 80u)
    {
        return 5;
    }
    for (unsigned rs = 0u; rs < 32u; ++rs)
    {
        if (rs != 0u && rs != 4u &&
            ee::classify_cop0_transfer(0x40000000u | (rs << 21u)).status != status::outside_family)
        {
            return 6;
        }
    }
    const auto bpc = ee::classify_cop0_transfer(0x4001c000u);
    const auto counter = ee::classify_cop0_transfer(0x4081c803u);
    const auto control = ee::classify_cop0_transfer(0x4001c800u);
    if (bpc.bank != bank::debug || bpc.index != 0u ||
        counter.bank != bank::performance_counter || counter.index != 1u ||
        control.bank != bank::performance_control || control.index != 0u ||
        ee::project_cop0_transfer_value(0x4081c803u, true, 0u, 1u, true).status !=
            value_status::counter_value_undefined ||
        ee::project_cop0_transfer_value(0x4000c000u, true, 0xffffffffu, 0u, false).status !=
            value_status::suppressed ||
        ee::project_cop0_transfer_value(0x4080c000u, true, 0u, 0xffffffffffffffffull, false).value != 0u ||
        ee::project_cop0_transfer_value(0x4000c000u, false, 0u, 0u, false).status !=
            value_status::unavailable)
    {
        return 7;
    }
    return 0;
}
