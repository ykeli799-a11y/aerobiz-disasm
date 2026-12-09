#include "aerobiz_game/game.hpp"

#include <cassert>

int main() {
    using namespace aerobiz_game;
    Game game{};
    game.cities = {
        {1, "台北", 0.10, 0.20, 7000, 90, 90, 5},
        {2, "東京", 0.18, 0.22, 14000, 100, 100, 5},
        {3, "香港", 0.12, 0.28, 7500, 95, 85, 5}
    };
    game.aircraft = {
        {10, "短程客機", 180, 4500, 3000000, 18000, 90000, 7},
        {11, "長程客機", 280, 11000, 9000000, 42000, 180000, 9}
    };
    game.airlines.push_back({1, "玩家航空", 12000000, {}, {}, 0, 0, 0});

    assert(purchase_aircraft(game, 1, 10) == Result::Ok);
    assert(game.airlines[0].cash == 9000000);
    assert(open_route(game, 1, Route{1, 1, 2, 10, 7, 800, 2, true}) == Result::Ok);
    assert(open_route(game, 1, Route{2, 2, 1, 10, 7, 800, 2, true}) == Result::DuplicateRoute);
    assert(open_route(game, 1, Route{3, 1, 3, 11, 5, 900, 2, true}) == Result::AircraftNotOwned);
    assert(open_route(game, 1, Route{4, 1, 3, 10, 0, 900, 2, true}) == Result::InvalidPrice);

    // One purchased aircraft can only be assigned to one active route.
    assert(open_route(game, 1, Route{5, 1, 3, 10, 5, 900, 2, true}) ==
           Result::AircraftUnavailable);
    assert(open_route(game, 1, Route{1, 1, 3, 10, 5, 900, 2, true}) ==
           Result::DuplicateRouteId);
    assert(purchase_aircraft(game, 1, 10) == Result::Ok);
    assert(open_route(game, 1, Route{5, 1, 3, 10, 5, 900, 2, true}) == Result::Ok);
    assert(close_route(game, 1, 5) == Result::Ok);

    const double distance = calculate_distance_km(game.cities[0], game.cities[1]);
    assert(distance > 0.0 && distance < 4500.0);

    const QuarterReport first = settle_quarter(game, 1);
    assert(first.routes.size() == 1U);
    assert(first.routes[0].available_seats == 180 * 7 * 13);
    assert(first.routes[0].passengers >= 0);
    assert(first.revenue == first.routes[0].revenue);
    assert(first.operating_cost == first.routes[0].operating_cost);
    assert(first.maintenance == 180000);
    assert(first.profit == first.revenue - first.operating_cost - first.maintenance);
    assert(game.airlines[0].cash == 6000000 + first.profit);
    assert(game.airlines[0].last_quarter_profit == first.profit);
    assert(game.year == 1990 && game.quarter == 2);

    // A competing airline on the same city pair reduces the estimated market.
    Game solo_market = game;
    Game contested_market = game;
    contested_market.airlines.push_back({2, "競爭航空", 12000000, {}, {}, 0, 0, 0});
    assert(purchase_aircraft(contested_market, 2, 10) == Result::Ok);
    assert(open_route(contested_market, 2,
                      Route{22, 1, 2, 10, 7, 800, 2, true}) == Result::Ok);
    const QuarterReport solo_report = settle_quarter(solo_market, 1);
    const QuarterReport contested_report = settle_quarter(contested_market, 1);
    assert(solo_report.routes.size() == 1U);
    assert(contested_report.routes.size() == 1U);
    assert(contested_report.routes[0].passengers < solo_report.routes[0].passengers);

    assert(close_route(game, 1, 1) == Result::Ok);
    assert(close_route(game, 1, 1) == Result::RouteNotFound);
    const QuarterReport second = settle_quarter(game, 1);
    assert(second.routes.empty());
    assert(second.revenue == 0);
    assert(second.maintenance == 180000);
    assert(game.quarter == 3);

    assert(purchase_aircraft(game, 999, 10) == Result::InvalidAirline);
    assert(purchase_aircraft(game, 1, 999) == Result::InvalidAircraft);
    return 0;
}
