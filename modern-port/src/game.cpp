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

std::optional<ScenarioMenuSelection>
decode_scenario_menu_selection(std::uint16_t packed_word) noexcept {
    // $FFFF means the menu has not started; $FFFE means it has just exited.
    if (packed_word == 0xFFFFU || packed_word == 0xFFFEU) return std::nullopt;
    const std::uint8_t stat_index = static_cast<std::uint8_t>(packed_word & 0x00FFU);
    const std::uint8_t variant = static_cast<std::uint8_t>((packed_word >> 8U) & 0x00FFU);
    if (stat_index > 88U || variant > 7U) return std::nullopt;
    return ScenarioMenuSelection{stat_index, variant};
}

TurnActionPath classify_player_turn_action(std::uint8_t action_code) noexcept {
    if (action_code == 0xFFU) return TurnActionPath::Finished;
    if (action_code < 4U) return TurnActionPath::Interactive;
    return TurnActionPath::Alternate;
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

FinancialBreakdown calculate_player_finances(const Player& player) noexcept {
    // Mirrors the verified CalcPlayerFinances accumulator inputs.
    std::int64_t expenses = player.current_quarter.expenses +
                           player.finance_inputs.route_expense;
    for (const std::uint16_t value : player.finance_inputs.expense_table)
        expenses += value;
    for (const std::uint16_t value : player.finance_inputs.ai_expense_table)
        expenses += value;

    const std::int64_t income =
        player.current_quarter.revenue + player.finance_inputs.route_income;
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

    // InitQuarterStart ($027D66) clears both current and previous accumulators.
    player.current_quarter = {};
    player.previous_quarter = {};
    player.approval = 100;

    player.finance_inputs.expense_table = {};
    player.finance_inputs.ai_expense_table = {};
    player.finance_inputs.transient_ai_parameters = {};
    player.finance_inputs.route_income = 0;
    player.finance_inputs.route_expense = 0;
    // persistent_ai_parameters deliberately survive this reset.
}

void close_quarter(Player& player) {
    // A neutral snapshot helper; the original quarter-start routine is
    // modeled separately by initialize_quarter().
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
