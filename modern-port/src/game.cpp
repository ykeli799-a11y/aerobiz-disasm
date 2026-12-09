#include "aerobiz/game.hpp"

#include <algorithm>
#include <cstddef>

namespace aerobiz {
namespace {
Player* get_player(GameState& state, std::size_t index) {
    if (index >= state.players.size() || !state.players[index].has_value()) return nullptr;
    return &state.players[index].value();
}
bool city_exists(const GameState& state, std::uint16_t id) {
    return std::any_of(state.cities.begin(), state.cities.end(),
                       [id](const City& city) { return city.id == id; });
}
bool aircraft_exists(const GameState& state, std::uint16_t id) {
    return std::any_of(state.aircraft.begin(), state.aircraft.end(),
                       [id](const Aircraft& aircraft) { return aircraft.id == id; });
}
}

std::optional<std::uint8_t> get_character_stat(
    const CharacterStatLookupData& data, std::size_t player_index,
    std::size_t stat_type_index) noexcept {
    if (player_index >= kPlayerCount || stat_type_index >= kCharacterStatCount)
        return std::nullopt;
    const std::uint8_t field_offset = data.descriptor_field_offsets[stat_type_index];
    if (field_offset >= kCharacterRecordSize) return std::nullopt;
    return data.player_character_records[player_index][field_offset];
}

std::optional<std::uint16_t> calculate_char_pair_index(
    std::uint8_t code_a, std::uint8_t code_b, std::uint8_t limit) noexcept {
    if (code_a >= limit || code_b >= limit || code_a == code_b)
        return std::nullopt;
    const std::uint16_t lower = std::min(code_a, code_b);
    const std::uint16_t upper = std::max(code_a, code_b);
    const std::uint16_t triangular = static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(upper * static_cast<std::uint16_t>(upper - 1U)) / 2U);
    return static_cast<std::uint16_t>(triangular + lower);
}

std::uint8_t get_route_revenue_class_index(std::uint8_t packed_route_byte) noexcept {
    return static_cast<std::uint8_t>((packed_route_byte >> 4U) & 0x0FU);
}

std::optional<std::uint32_t> calculate_calc_revenue_mode2_accumulator(
    const CalcRevenueMode2Inputs& inputs) noexcept {
    if (inputs.player_descriptor_index >= kCharacterStatCount) return std::nullopt;

    std::uint32_t city_total = 0U;
    for (std::size_t index = 0; index < inputs.city_flags.size(); ++index) {
        if (!inputs.city_flags[index]) continue;
        const CalcRevenueDescriptor& descriptor = inputs.descriptors[index];
        city_total += static_cast<std::uint32_t>(descriptor.lower_scale) *
                      static_cast<std::uint32_t>(descriptor.upper_scale);
    }

    const CalcRevenueDescriptor& player_limit =
        inputs.descriptors[inputs.player_descriptor_index];
    const std::uint32_t descriptor_limit =
        static_cast<std::uint32_t>(player_limit.lower_scale) *
        static_cast<std::uint32_t>(player_limit.upper_scale);
    return std::min(city_total, descriptor_limit);
}

std::uint32_t finalize_calc_revenue(
    std::uint32_t pre_tail_numerator, std::uint32_t pre_tail_divisor,
    std::uint16_t flight_parameter, std::int16_t frame_counter) noexcept {
    // CalcRevenue at $009530 divides D0 by the mode-prepared D1. Mode 2
    // supplies 50; modes 0 and 1 supply 10000 after their own scaling.
    const std::uint32_t divided_accumulator = pre_tail_numerator / pre_tail_divisor;
    const std::uint32_t flight_product = static_cast<std::uint32_t>(
        divided_accumulator * static_cast<std::uint32_t>(flight_parameter));
    const std::uint32_t flight_scaled = flight_product / 100U;

    // The frame counter is sign-extended and divided by 3 with truncation
    // toward zero, then biased by 30 before the final unsigned multiply/divide.
    const std::int32_t time_ramp =
        static_cast<std::int32_t>(frame_counter) / 3 + 30;
    const std::uint32_t time_product = static_cast<std::uint32_t>(
        flight_scaled * static_cast<std::uint32_t>(time_ramp));
    return time_product / 100U;
}

std::optional<ScenarioMenuSelection>
decode_scenario_menu_selection(std::uint16_t packed_word) noexcept {
    if (packed_word == 0xFFFFU || packed_word == 0xFFFEU) return std::nullopt;
    const std::uint8_t stat_index = static_cast<std::uint8_t>(packed_word & 0x00FFU);
    const std::uint8_t variant = static_cast<std::uint8_t>((packed_word >> 8U) & 0x00FFU);
    if (stat_index > 88U || variant > 7U) return std::nullopt;
    return ScenarioMenuSelection{stat_index, variant};
}

RouteSlotPath classify_route_slot_result(std::uint8_t slot_result) noexcept {
    if (slot_result == 0xFFU) return RouteSlotPath::Finished;
    if (slot_result < 4U) return RouteSlotPath::Interactive;
    return RouteSlotPath::Alternate;
}

std::uint16_t calculate_route_slot_cost_contribution(
    std::uint8_t descriptor_quality, std::uint8_t stat_value) noexcept {
    const std::uint32_t product =
        static_cast<std::uint32_t>(descriptor_quality) *
        (static_cast<std::uint32_t>(stat_value) + 1U);
    const std::uint32_t contribution = product / 4U;
    return static_cast<std::uint16_t>(contribution < 1U ? 1U : contribution);
}

std::uint16_t calculate_city_stat_forecast(
    std::uint8_t descriptor_quality, std::uint8_t city_popularity,
    std::uint8_t stat_value, std::int16_t frame_counter) noexcept {
    // The original loop skips inactive cities before calling this formula.
    if (city_popularity == 0U) return 0U;

    const std::int64_t quality_factor =
        std::max<std::int64_t>(1, static_cast<std::int64_t>(descriptor_quality) / 10);
    const std::int64_t stat_bias = static_cast<std::int64_t>(stat_value) + 2;
    const std::int64_t wide_product =
        (quality_factor * static_cast<std::int64_t>(city_popularity) * stat_bias) >> 2;
    // The original moves the shifted longword into a word register before
    // Multiply32, so only the low 16 bits participate in the time scaling.
    const std::uint16_t scaled_product = static_cast<std::uint16_t>(wide_product);
    const std::int64_t time_ramp = static_cast<std::int64_t>(frame_counter) / 3 + 30;
    const std::int64_t forecast = (time_ramp * scaled_product) / 100;
    return static_cast<std::uint16_t>(std::max<std::int64_t>(1, forecast));
}

std::uint16_t calculate_aircraft_slot_forecast(
    std::uint8_t descriptor_scale, std::uint8_t stat_value,
    std::int16_t frame_counter) noexcept {
    const std::int64_t stat_bias = static_cast<std::int64_t>(stat_value) + 1;
    const std::int64_t aircraft_scale = static_cast<std::int64_t>(descriptor_scale) + 20;
    // The original stores the MULU.W result's low word before Multiply32.
    const std::uint16_t slot_product = static_cast<std::uint16_t>(
        stat_bias * aircraft_scale);
    const std::int64_t time_ramp = static_cast<std::int64_t>(frame_counter) / 3 + 30;
    const std::int64_t forecast = time_ramp * slot_product / 100;
    return static_cast<std::uint16_t>(forecast);
}

PlayerProfitabilityForecast calculate_player_profitability_forecast(
    const PlayerProfitabilityForecastInputs& inputs,
    std::int16_t frame_counter) noexcept {
    PlayerProfitabilityForecast result{};

    // Phase 1: 89 stat/city rows; disabled rows and zero-popularity cities skip.
    for (const CityProfitabilityEntry& city : inputs.cities) {
        if (!city.enabled || city.city_popularity == 0U) continue;
        const std::uint16_t contribution = calculate_city_stat_forecast(
            city.descriptor_quality, city.city_popularity, city.stat_value, frame_counter);
        result.expense_tab_a[0] = static_cast<std::uint16_t>(
            result.expense_tab_a[0] + contribution);
    }

    // Phase 2: up to seven occupied aircraft slots; no minimum clamp in the original.
    for (const AircraftProfitabilitySlot& slot : inputs.aircraft_slots) {
        if (!slot.occupied) continue;
        const std::uint16_t contribution = calculate_aircraft_slot_forecast(
            slot.descriptor_scale, slot.stat_value, frame_counter);
        result.expense_tab_a[1] = static_cast<std::uint16_t>(
            result.expense_tab_a[1] + contribution);
    }

    // Phase 3: four active $FF0338 entries. Their +$04 word is incremented,
    // and the same contribution is accumulated in $FF0290[player]+$04.
    for (std::size_t index = 0; index < inputs.route_entries.size(); ++index) {
        const RouteProfitabilityEntry& entry = inputs.route_entries[index];
        result.route_entry_values[index] = entry.accumulated_value;
        if (!entry.active) continue;
        const std::uint16_t contribution = calculate_route_slot_cost_contribution(
            entry.descriptor_quality, entry.stat_value);
        result.route_entry_values[index] = static_cast<std::uint16_t>(
            result.route_entry_values[index] + contribution);
        result.expense_tab_a[2] = static_cast<std::uint16_t>(
            result.expense_tab_a[2] + contribution);
    }

    return result;
}

bool add_route(GameState& state, std::size_t player_index, const Route& route) {
    return try_add_route(state, player_index, route) == Result::Ok;
}

Result try_add_route(GameState& state, std::size_t player_index, const Route& route) {
    if (player_index >= state.players.size()) return Result::InvalidPlayer;
    Player* player = get_player(state, player_index);
    if (player == nullptr || !player->active) return Result::InactivePlayer;
    if (!city_exists(state, route.origin_city_id) ||
        !city_exists(state, route.destination_city_id) ||
        route.origin_city_id == route.destination_city_id) return Result::InvalidCity;
    if (!aircraft_exists(state, route.aircraft_id)) return Result::InvalidAircraft;
    if (route.weekly_frequency > kMaxFlightFrequency) return Result::InvalidFrequency;
    if (player->routes.size() >= kRouteSlotsPerPlayer) return Result::RouteLimitReached;
    player->routes.push_back(route);
    return Result::Ok;
}

Result set_route_suspended(GameState& state, std::size_t player_index,
                           std::size_t route_index, bool suspended) {
    if (player_index >= state.players.size()) return Result::InvalidPlayer;
    Player* player = get_player(state, player_index);
    if (player == nullptr || !player->active) return Result::InactivePlayer;
    if (route_index >= player->routes.size()) return Result::RouteNotFound;
    Route& route = player->routes[route_index];
    if (suspended) route.status_flags |= kRouteFlagSuspended;
    else route.status_flags &= static_cast<std::uint8_t>(~kRouteFlagSuspended);
    return Result::Ok;
}

Result remove_route(GameState& state, std::size_t player_index, std::size_t route_index) {
    if (player_index >= state.players.size()) return Result::InvalidPlayer;
    Player* player = get_player(state, player_index);
    if (player == nullptr || !player->active) return Result::InactivePlayer;
    if (route_index >= player->routes.size()) return Result::RouteNotFound;
    player->routes.erase(player->routes.begin() + static_cast<std::ptrdiff_t>(route_index));
    return Result::Ok;
}

Result purchase_aircraft(GameState& state, std::size_t player_index, std::uint16_t aircraft_id) {
    if (player_index >= state.players.size()) return Result::InvalidPlayer;
    Player* player = get_player(state, player_index);
    if (player == nullptr || !player->active) return Result::InactivePlayer;
    const auto found = std::find_if(state.aircraft.begin(), state.aircraft.end(),
        [aircraft_id](const Aircraft& aircraft) { return aircraft.id == aircraft_id; });
    if (found == state.aircraft.end()) return Result::InvalidAircraft;
    if (player->cash < static_cast<std::int64_t>(found->purchase_price))
        return Result::InsufficientFunds;
    player->cash -= static_cast<std::int64_t>(found->purchase_price);
    return Result::Ok;
}

std::int64_t apply_profitability_costs(
    Player& player, const ProfitabilityCostInputs& costs) noexcept {
    player.finance_inputs.expense_accumulators_ff0290 = costs.expense_tab_a;
    player.finance_inputs.expense_accumulators_ff03f0 = costs.expense_tab_b;

    std::int64_t total_cost = 0;
    for (const std::uint16_t value : costs.expense_tab_a) total_cost += value;
    for (const std::uint16_t value : costs.expense_tab_b) total_cost += value;

    // AnalyzeRouteProfit subtracts the combined six-word total directly from
    // player record +$06 (cash); it does not write this amount to quarter ledger.
    player.cash -= total_cost;
    return total_cost;
}

FinancialBreakdown calculate_player_finances(const Player& player) noexcept {
    // Exact operand layout read by CalcPlayerFinances ($0103B0):
    // income = player[$0A] + $FF09A2[player * 8 + 0]
    // expenses = player[$0E] + $FF0290[player * 6 + 0..4]
    //          + $FF03F0[player * 12 + 0..4] + $FF09A2[player * 8 + 4].
    std::int64_t expenses = player.current_quarter.expenses +
                            player.finance_inputs.additional_finance_words_ff09a2[2];
    for (const std::uint16_t value : player.finance_inputs.expense_accumulators_ff0290)
        expenses += value;
    for (const std::uint16_t value : player.finance_inputs.expense_accumulators_ff03f0)
        expenses += value;

    const std::int64_t income =
        player.current_quarter.revenue +
        player.finance_inputs.additional_finance_words_ff09a2[0];
    return {income, expenses, income - expenses};
}

void record_financials(Player& player, std::int64_t revenue,
                       std::int64_t expenses, std::int64_t other) {
    player.current_quarter.revenue += revenue;
    player.current_quarter.expenses += expenses;
    player.current_quarter.other += other;
}

void initialize_quarter(Player& player, bool first_quarter,
                        bool receives_full_stipend) {
    const std::int64_t stipend =
        first_quarter && receives_full_stipend
            ? kQuarterFullStipend
            : kQuarterStandardStipend;
    player.cash = std::max(kMinimumCashBalance, player.cash + stipend);
    player.current_quarter = {};
    // InitQuarterStart clears the six current-player accumulators, not the
    // separately modelled previous-quarter snapshot.
    player.approval = 100;
    player.finance_inputs.expense_accumulators_ff0290 = {};
    player.finance_inputs.expense_accumulators_ff03f0 = {};
    player.finance_inputs.transient_ai_parameters = {};
    player.finance_inputs.additional_finance_words_ff09a2 = {};
    // Persistent AI bytes are not cleared by InitQuarterStart.
}

void close_quarter(Player& player) {
    // Generic snapshot helper; not claimed to reproduce the original close routine.
    player.previous_quarter = player.current_quarter;
    player.current_quarter = {};
    player.finance_inputs = {};
    player.approval = 100;
}

void advance_month(GameState& state) {
    state.month = static_cast<std::uint8_t>((state.month + 1U) % 12U);
    if (state.month == 0U) ++state.year;
    state.quarter = static_cast<std::uint8_t>(state.month / 3U);
}

} // namespace aerobiz
