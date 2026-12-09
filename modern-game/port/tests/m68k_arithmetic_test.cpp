#include "aerobiz_port/m68k_arithmetic.hpp"

#include <cassert>
#include <cstdint>
#include <limits>
#include <stdexcept>

int main() {
    using aerobiz_port::m68k::multiply32;
    using aerobiz_port::m68k::signed_divide;
    using aerobiz_port::m68k::signed_modulo;
    using aerobiz_port::m68k::unsigned_divide;

    assert(multiply32(0xFFFFFFFFU, 2U) == 0xFFFFFFFEU);
    assert(multiply32(0x10000U, 0x10000U) == 0U);
    assert(multiply32(123456U, 789U) == 97406784U);

    const auto unsigned_result = unsigned_divide(0xFFFFFFFFU, 65537U);
    assert(unsigned_result.quotient == 65534U);
    assert(unsigned_result.remainder == 1U);

    assert(signed_divide(17, 5) == 3);
    assert(signed_divide(-17, 5) == -3);
    assert(signed_divide(17, -5) == -3);
    assert(signed_divide(-17, -5) == 3);
    assert(signed_divide(std::numeric_limits<std::int32_t>::min(), -1) ==
           std::numeric_limits<std::int32_t>::min());

    assert(signed_modulo(17, 5) == 2);
    assert(signed_modulo(-17, 5) == -2);
    assert(signed_modulo(17, -5) == 2);
    assert(signed_modulo(-17, -5) == -2);
    assert(signed_modulo(std::numeric_limits<std::int32_t>::min(), -1) == 0);

    bool division_by_zero_threw = false;
    try {
        static_cast<void>(signed_divide(1, 0));
    } catch (const std::domain_error&) {
        division_by_zero_threw = true;
    }
    assert(division_by_zero_threw);
    return 0;
}
