#include "aerobiz/game.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace aerobiz {
namespace {

[[nodiscard]] std::uint32_t multiply_low_32(const std::uint32_t lhs,
                                             const std::uint32_t rhs) noexcept {
    return lhs * rhs;
}

} // namespace

std::optional<std::uint32_t> calculate_calc_revenue_mode01(
    const CalcRevenueMode01Inputs& inputs, const CalcRevenueRouteMode mode) noexcept {
    const std::uint16_t route_limit = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(inputs.route_slot_count_a) +
        static_cast<std::uint16_t>(inputs.route_slot_count_b));
    if (route_limit > kOriginalRouteRecordsPerPlayer) return std::nullopt;

    const std::size_t lookup_byte_offset =
        mode == CalcRevenueRouteMode::Mode0 ? 8U : 0U;
    std::uint32_t accumulator = 0U;

    for (std::size_t index = 0U; index < route_limit; ++index) {
        const OriginalRouteRecord& route = inputs.route_records[index];
        if ((route.status_flags() & kRouteFlagSuspended) != 0U) continue;

        // D2 receives the 16-bit CharCodeCompare result. It is zero-extended
        // when moved into D0 before SignedDiv by 800.
        const std::uint16_t compatibility =
            compare_character_codes(route.origin_index(), route.destination_index());
        const std::uint32_t compatibility_scaled =
            static_cast<std::uint32_t>(compatibility) / 800U;
        const std::uint32_t route_factor = compatibility_scaled + 4U;

        const std::uint8_t class_index =
            get_route_revenue_class_index(route.packed_aircraft_type());
        const std::uint8_t lookup_weight =
            inputs.lookup_records[class_index].bytes[lookup_byte_offset];

        // Multiply32 retains the low 32 bits after each multiplication.
        const std::uint32_t route_product = multiply_low_32(
            route_factor, static_cast<std::uint32_t>(route.parameter_03()));
        const std::uint32_t weighted_product = multiply_low_32(
            route_product, static_cast<std::uint32_t>(lookup_weight));

        if (mode == CalcRevenueRouteMode::Mode0) {
            // Mode 0 adds the route product directly to D4.
            accumulator += weighted_product;
        } else {
            // Exact mode 1 sequence: LSL #2, ADD original, ADD doubled,
            // logical shift right #5, then add to D4. uint32_t wraps at
            // each 68000 longword operation.
            const std::uint32_t times_five =
                (weighted_product << 2U) + weighted_product;
            const std::uint32_t times_ten = times_five << 1U;
            accumulator += times_ten >> 5U;
        }
    }

    if (mode == CalcRevenueRouteMode::Mode0) {
        const std::uint32_t capped = std::min(accumulator / 50U, 10U);
        const std::uint32_t multiplied = multiply_low_32(capped, 5000U);
        const std::uint32_t pre_tail_numerator =
            multiply_low_32(multiplied, 3U);
        return finalize_calc_revenue(pre_tail_numerator, 10000U,
                                     inputs.flight_parameter, inputs.frame_counter);
    }

    const std::uint32_t capped = std::min(accumulator / 20U, 10U);
    const std::uint32_t multiplied = multiply_low_32(capped, 7500U);
    const std::uint32_t pre_tail_numerator = multiply_low_32(multiplied, 3U);
    return finalize_calc_revenue(pre_tail_numerator, 10000U,
                                 inputs.flight_parameter, inputs.frame_counter);
}

} // namespace aerobiz
