#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace aerobiz {

inline constexpr std::size_t kPlayerCount = 4;
inline constexpr std::size_t kRouteSlotsPerPlayer = 40;
inline constexpr std::uint8_t kMaxFlightFrequency = 14;

struct City {
    std::uint16_t id{};
    std::string name;
};

struct Aircraft {
    std::uint16_t id{};
    std::string name;
    std::uint32_t purchase_price{};
};

struct Route {
    std::uint16_t origin_city_id{};
    std::uint16_t destination_city_id{};
    std::uint16_t aircraft_id{};
    std::uint8_t weekly_frequency{};
    bool suspended{};
};

struct QuarterLedger {
    std::int64_t revenue{};
    std::int64_t expenses{};
    std::int64_t other{};
};

struct Player {
    bool active{};
    std::uint16_t hub_city_id{};
    std::int64_t cash{};
    std::uint8_t approval{100};
    QuarterLedger current_quarter{};
    QuarterLedger previous_quarter{};
    std::vector<Route> routes;
};

struct GameState {
    std::uint16_t year{1990};
    std::uint8_t month{};
    std::uint8_t quarter{};
    std::uint8_t current_player{};
    std::vector<City> cities;
    std::vector<Aircraft> aircraft;
    std::array<std::optional<Player>, kPlayerCount> players;
};

enum class Result {
    Ok,
    InvalidPlayer,
    InactivePlayer,
    InvalidCity,
    InvalidAircraft,
    InvalidFrequency,
    RouteLimitReached,
    InsufficientFunds,
    RouteNotFound
};

bool add_route(GameState& state, std::size_t player_index, const Route& route);
Result try_add_route(GameState& state, std::size_t player_index, const Route& route);
Result set_route_suspended(GameState& state, std::size_t player_index,
                           std::size_t route_index, bool suspended);
Result remove_route(GameState& state, std::size_t player_index, std::size_t route_index);
Result purchase_aircraft(GameState& state, std::size_t player_index, std::uint16_t aircraft_id);
void record_financials(Player& player, std::int64_t revenue,
                       std::int64_t expenses, std::int64_t other);
void close_quarter(Player& player);
void advance_month(GameState& state);

} // namespace aerobiz
