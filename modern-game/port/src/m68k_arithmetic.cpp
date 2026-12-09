#include "aerobiz_port/m68k_arithmetic.hpp"

#include <bit>
#include <stdexcept>

namespace aerobiz_port::m68k {
namespace {

[[nodiscard]] std::uint32_t magnitude(std::int32_t value) noexcept {
    const std::uint32_t bits = std::bit_cast<std::uint32_t>(value);
    return value < 0 ? (0U - bits) : bits;
}

[[nodiscard]] std::int32_t signed_bits(std::uint32_t bits) noexcept {
    return std::bit_cast<std::int32_t>(bits);
}

} // namespace

std::uint32_t multiply32(const std::uint32_t lhs,
                        const std::uint32_t rhs) noexcept {
    const std::uint64_t product =
        static_cast<std::uint64_t>(lhs) * static_cast<std::uint64_t>(rhs);
    return static_cast<std::uint32_t>(product & 0xFFFFFFFFULL);
}

DivisionResult unsigned_divide(const std::uint32_t dividend,
                               const std::uint32_t divisor) {
    if (divisor == 0U) {
        throw std::domain_error("68000 unsigned division by zero");
    }
    return {dividend / divisor, dividend % divisor};
}

std::int32_t signed_divide(const std::int32_t dividend,
                           const std::int32_t divisor) {
    if (divisor == 0) {
        throw std::domain_error("68000 signed division by zero");
    }

    const bool negative_result = (dividend < 0) != (divisor < 0);
    const std::uint32_t quotient =
        unsigned_divide(magnitude(dividend), magnitude(divisor)).quotient;
    const std::uint32_t result_bits =
        negative_result ? (0U - quotient) : quotient;
    return signed_bits(result_bits);
}

std::int32_t signed_modulo(const std::int32_t dividend,
                           const std::int32_t divisor) {
    if (divisor == 0) {
        throw std::domain_error("68000 signed modulo by zero");
    }

    const std::uint32_t remainder =
        unsigned_divide(magnitude(dividend), magnitude(divisor)).remainder;
    const std::uint32_t result_bits =
        dividend < 0 ? (0U - remainder) : remainder;
    return signed_bits(result_bits);
}

} // namespace aerobiz_port::m68k
