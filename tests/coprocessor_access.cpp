#include <ee_reference/coprocessor_access.hpp>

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
    return 0;
}
