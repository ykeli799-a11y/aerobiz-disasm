#include "aerobiz/game.hpp"

#include <cassert>

int main() {
    using namespace aerobiz;
    GameState state{};
    state.cities = {{1, "A"}, {2, "B"}};
    state.aircraft = {{7, "Test aircraft", 500}};
    state.players[0] = Player{};
    state.players[0]->active = true;
    state.players[0]->cash = 1000;

    const Route route{1, 2, 7, 4, false};
    assert(try_add_route(state, 0, route) == Result::Ok);
    assert(state.players[0]->routes.size() == 1U);
    assert(set_route_suspended(state, 0, 0, true) == Result::Ok);
    assert(state.players[0]->routes[0].suspended);
    assert(set_route_suspended(state, 0, 0, false) == Result::Ok);
    assert(remove_route(state, 0, 0) == Result::Ok);
    assert(state.players[0]->routes.empty());

    assert(try_add_route(state, 0, Route{1, 2, 7, 15, false}) == Result::InvalidFrequency);
    assert(try_add_route(state, 0, Route{1, 9, 7, 1, false}) == Result::InvalidCity);
    assert(try_add_route(state, 0, Route{1, 2, 99, 1, false}) == Result::InvalidAircraft);
    assert(purchase_aircraft(state, 0, 7) == Result::Ok);
    assert(state.players[0]->cash == 500);
    assert(purchase_aircraft(state, 0, 7) == Result::InsufficientFunds);

    record_financials(*state.players[0], 800, 300, 20);
    close_quarter(*state.players[0]);
    assert(state.players[0]->previous_quarter.revenue == 800);
    assert(state.players[0]->previous_quarter.expenses == 300);
    assert(state.players[0]->current_quarter.revenue == 0);

    advance_month(state);
    assert(state.month == 1U && state.quarter == 0U);
    state.month = 11U;
    advance_month(state);
    assert(state.month == 0U && state.quarter == 0U && state.year == 1991U);
    return 0;
}
