#include "aerobiz_game/game.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace aerobiz_game {
namespace {

Airline* find_airline(Game& game, int id) {
    const auto found = std::find_if(game.airlines.begin(), game.airlines.end(),
        [id](const Airline& airline) { return airline.id == id; });
    return found == game.airlines.end() ? nullptr : &*found;
}

const City* find_city(const Game& game, int id) {
    const auto found = std::find_if(game.cities.begin(), game.cities.end(),
        [id](const City& city) { return city.id == id; });
    return found == game.cities.end() ? nullptr : &*found;
}

const AircraftModel* find_aircraft(const Game& game, int id) {
    const auto found = std::find_if(game.aircraft.begin(), game.aircraft.end(),
        [id](const AircraftModel& model) { return model.id == id; });
    return found == game.aircraft.end() ? nullptr : &*found;
}

int estimate_quarterly_demand(const City& origin, const City& destination,
                              int ticket_price, int service_level,
                              int competing_routes) {
    const int combined_market = origin.passenger_demand + destination.passenger_demand;
    const int economic_factor = (origin.economy + destination.economy) / 20;
    const int base_demand = combined_market * 8 + economic_factor;
    const int price_factor = std::clamp(140 - ticket_price / 10, 20, 140);
    const int service_factor = 80 + std::clamp(service_level, 0, 5) * 8;
    const int competition_factor = std::max(35, 100 - competing_routes * 18);
    const std::int64_t demand = static_cast<std::int64_t>(base_demand) *
        price_factor * service_factor * competition_factor / 1000000;
    return static_cast<int>(std::clamp<std::int64_t>(demand, 0, 100000));
}

} // namespace

double calculate_distance_km(const City& a, const City& b) noexcept {
    const double dx = a.map_x - b.map_x;
    const double dy = a.map_y - b.map_y;
    // The map coordinate system is normalized; 1.0 unit represents 10,000 km.
    return std::sqrt(dx * dx + dy * dy) * 10000.0;
}

Result purchase_aircraft(Game& game, int airline_id, int aircraft_id) {
    Airline* airline = find_airline(game, airline_id);
    if (airline == nullptr) return Result::InvalidAirline;
    const AircraftModel* model = find_aircraft(game, aircraft_id);
    if (model == nullptr) return Result::InvalidAircraft;
    if (airline->cash < model->purchase_price) return Result::InsufficientFunds;
    airline->cash -= model->purchase_price;
    airline->owned_aircraft_ids.push_back(aircraft_id);
    return Result::Ok;
}

Result open_route(Game& game, int airline_id, const Route& route) {
    Airline* airline = find_airline(game, airline_id);
    if (airline == nullptr) return Result::InvalidAirline;
    const City* origin = find_city(game, route.origin_city_id);
    const City* destination = find_city(game, route.destination_city_id);
    if (origin == nullptr || destination == nullptr ||
        origin->id == destination->id) return Result::InvalidCity;
    const AircraftModel* model = find_aircraft(game, route.aircraft_id);
    if (model == nullptr) return Result::InvalidAircraft;
    if (std::find(airline->owned_aircraft_ids.begin(),
                  airline->owned_aircraft_ids.end(), route.aircraft_id) ==
        airline->owned_aircraft_ids.end()) return Result::AircraftNotOwned;
    const int owned_count = static_cast<int>(std::count(
        airline->owned_aircraft_ids.begin(), airline->owned_aircraft_ids.end(),
        route.aircraft_id));
    const int assigned_count = static_cast<int>(std::count_if(
        airline->routes.begin(), airline->routes.end(),
        [&route](const Route& existing) {
            return existing.active && existing.aircraft_id == route.aircraft_id;
        }));
    if (assigned_count >= owned_count) return Result::AircraftUnavailable;
    if (std::any_of(airline->routes.begin(), airline->routes.end(),
        [&route](const Route& existing) { return existing.id == route.id; }))
        return Result::DuplicateRouteId;
    if (route.weekly_flights < 1 || route.weekly_flights > 28)
        return Result::InvalidFrequency;
    if (route.ticket_price < 20 || route.ticket_price > 5000)
        return Result::InvalidPrice;
    if (calculate_distance_km(*origin, *destination) > model->range_km)
        return Result::InvalidAircraft;
    const bool duplicate = std::any_of(airline->routes.begin(), airline->routes.end(),
        [&route](const Route& existing) {
            return existing.active &&
                ((existing.origin_city_id == route.origin_city_id &&
                  existing.destination_city_id == route.destination_city_id) ||
                 (existing.origin_city_id == route.destination_city_id &&
                  existing.destination_city_id == route.origin_city_id));
        });
    if (duplicate) return Result::DuplicateRoute;
    airline->routes.push_back(route);
    return Result::Ok;
}

Result close_route(Game& game, int airline_id, int route_id) {
    Airline* airline = find_airline(game, airline_id);
    if (airline == nullptr) return Result::InvalidAirline;
    const auto found = std::find_if(airline->routes.begin(), airline->routes.end(),
        [route_id](const Route& route) { return route.id == route_id && route.active; });
    if (found == airline->routes.end()) return Result::RouteNotFound;
    found->active = false;
    return Result::Ok;
}

QuarterReport settle_quarter(Game& game, int airline_id) {
    QuarterReport report{};
    Airline* airline = find_airline(game, airline_id);
    if (airline == nullptr) return report;

    for (const Route& route : airline->routes) {
        if (!route.active) continue;
        const City* origin = find_city(game, route.origin_city_id);
        const City* destination = find_city(game, route.destination_city_id);
        const AircraftModel* model = find_aircraft(game, route.aircraft_id);
        if (origin == nullptr || destination == nullptr || model == nullptr) continue;

        const int competitors = static_cast<int>(std::count_if(
            game.airlines.begin(), game.airlines.end(), [&route, airline_id](const Airline& other) {
                if (other.id == airline_id) return false;
                return std::any_of(other.routes.begin(), other.routes.end(),
                    [&route](const Route& rival) {
                        return rival.active &&
                            ((rival.origin_city_id == route.origin_city_id &&
                              rival.destination_city_id == route.destination_city_id) ||
                             (rival.origin_city_id == route.destination_city_id &&
                              rival.destination_city_id == route.origin_city_id));
                    });
            }));

        const int capacity = model->seats * route.weekly_flights * 13;
        const int demand = estimate_quarterly_demand(*origin, *destination,
            route.ticket_price, route.service_level, competitors);
        const int passengers = std::min(capacity, demand);
        const std::int64_t revenue =
            static_cast<std::int64_t>(passengers) * route.ticket_price;
        const std::int64_t flights = static_cast<std::int64_t>(route.weekly_flights) * 13;
        const std::int64_t operating_cost =
            flights * model->operating_cost_per_flight;

        report.routes.push_back({route.id, passengers, capacity, revenue,
                                 operating_cost, revenue - operating_cost});
        report.revenue += revenue;
        report.operating_cost += operating_cost;
    }

    for (const int aircraft_id : airline->owned_aircraft_ids) {
        const AircraftModel* model = find_aircraft(game, aircraft_id);
        if (model != nullptr) report.maintenance += model->quarterly_maintenance;
    }

    report.profit = report.revenue - report.operating_cost - report.maintenance;
    airline->cash += report.profit;
    airline->last_quarter_revenue = report.revenue;
    airline->last_quarter_expenses = report.operating_cost + report.maintenance;
    airline->last_quarter_profit = report.profit;

    ++game.quarter;
    if (game.quarter > 4) {
        game.quarter = 1;
        ++game.year;
    }
    return report;
}

} // namespace aerobiz_game
