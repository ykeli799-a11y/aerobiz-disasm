#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace aerobiz_game {

struct City {
    int id{};
    std::string name;
    double map_x{};
    double map_y{};
    int population_thousands{};
    int economy{};
    int passenger_demand{};
    int airport_level{};
};

struct AircraftModel {
    int id{};
    std::string name;
    int seats{};
    int range_km{};
    std::int64_t purchase_price{};
    std::int64_t operating_cost_per_flight{};
    std::int64_t quarterly_maintenance{};
    int speed_rating{};
};

struct Route {
    int id{};
    int origin_city_id{};
    int destination_city_id{};
    int aircraft_id{};
    int weekly_flights{};
    int ticket_price{};
    int service_level{1};
    bool active{true};
};

struct Airline {
    int id{};
    std::string name;
    std::int64_t cash{};
    std::vector<int> owned_aircraft_ids;
    std::vector<Route> routes;
    std::int64_t last_quarter_revenue{};
    std::int64_t last_quarter_expenses{};
    std::int64_t last_quarter_profit{};
};

struct RouteResult {
    int route_id{};
    int passengers{};
    int available_seats{};
    std::int64_t revenue{};
    std::int64_t operating_cost{};
    std::int64_t profit{};
};

struct QuarterReport {
    std::vector<RouteResult> routes;
    std::int64_t revenue{};
    std::int64_t operating_cost{};
    std::int64_t maintenance{};
    std::int64_t profit{};
};

enum class Result {
    Ok,
    InvalidAirline,
    InvalidCity,
    InvalidAircraft,
    AircraftNotOwned,
    AircraftUnavailable,
    DuplicateRouteId,
    InvalidFrequency,
    InvalidPrice,
    DuplicateRoute,
    InsufficientFunds,
    RouteNotFound
};

struct Game {
    int year{1990};
    int quarter{1};
    std::vector<City> cities;
    std::vector<AircraftModel> aircraft;
    std::vector<Airline> airlines;
};

[[nodiscard]] double calculate_distance_km(const City& a, const City& b) noexcept;
[[nodiscard]] Result purchase_aircraft(Game& game, int airline_id, int aircraft_id);
[[nodiscard]] Result open_route(Game& game, int airline_id, const Route& route);
[[nodiscard]] Result close_route(Game& game, int airline_id, int route_id);
[[nodiscard]] QuarterReport settle_quarter(Game& game, int airline_id);

} // namespace aerobiz_game
