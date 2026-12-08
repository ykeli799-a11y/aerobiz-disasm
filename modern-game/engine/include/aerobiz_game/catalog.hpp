#pragma once

#include "aerobiz_game/game.hpp"

#include <string>
#include <vector>

namespace aerobiz_game {

[[nodiscard]] std::vector<City> load_cities_csv(const std::string& path);
[[nodiscard]] std::vector<AircraftModel> load_aircraft_csv(const std::string& path);

} // namespace aerobiz_game
