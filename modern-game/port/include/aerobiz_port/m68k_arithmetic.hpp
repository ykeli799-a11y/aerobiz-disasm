#pragma once

#include <cstdint>

namespace aerobiz_port::m68k {

struct DivisionResult {
    std::uint32_t quotient{};
    std::uint32_t remainder{};
};

// Mirrors Multiply32: unsigned 32x32 multiplication, retaining the low 32 bits.
[[nodiscard]] std::uint32_t multiply32(std::uint32_t lhs,
                                       std::uint32_t rhs) noexcept;

// Mirrors UnsignedDivide's observable result: unsigned quotient and remainder.
[[nodiscard]] DivisionResult unsigned_divide(std::uint32_t dividend,
                                             std::uint32_t divisor);

// Mirrors SignedDiv: signed quotient, truncated toward zero, represented as
// the original 32-bit D0 bit pattern.
[[nodiscard]] std::int32_t signed_divide(std::int32_t dividend,
                                         std::int32_t divisor);

// Mirrors SignedMod: remainder has the sign of the original dividend.
[[nodiscard]] std::int32_t signed_modulo(std::int32_t dividend,
                                         std::int32_t divisor);

} // namespace aerobiz_port::m68k
