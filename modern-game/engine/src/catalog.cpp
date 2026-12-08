#include "aerobiz_game/catalog.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace aerobiz_game {
namespace {

std::vector<std::vector<std::string>> read_rows(const std::string& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open catalog: " + path);
    std::vector<std::vector<std::string>> rows;
    std::string line;
    bool first = true;
    while (std::getline(input, line)) {
        if (line.empty()) continue;
        if (first) {
            first = false;
            continue;
        }
        std::vector<std::string> fields;
        std::stringstream stream(line);
        std::string field;
        while (std::getline(stream, field, ',')) fields.push_back(field);
        rows.push_back(std::move(fields));
    }
    return rows;
}

int number(const std::vector<std::string>& row, std::size_t index) {
    if (index >= row.size()) throw std::runtime_error("Missing CSV field");
    return std::stoi(row[index]);
}

std::string field(const std::vector<std::string>& row, std::size_t index) {
    if (index >= row.size()) throw std::runtime_error("Missing CSV field");
    return row[index];
}

} // namespace

std::vector<City> load_cities_csv(const std::string& path) {
    std::vector<City> cities;
    for (const auto& row : read_rows(path)) {
        if (row.size() != 8U) throw std::runtime_error("City CSV must have 8 columns");
        cities.push_back({number(row, 0), field(row, 1),
                          static_cast<double>(number(row, 2)) / 1000.0,
                          static_cast<double>(number(row, 3)) / 1000.0,
                          number(row, 4), number(row, 5), number(row, 6), number(row, 7)});
    }
    return cities;
}

std::vector<AircraftModel> load_aircraft_csv(const std::string& path) {
    std::vector<AircraftModel> aircraft;
    for (const auto& row : read_rows(path)) {
        if (row.size() != 8U) throw std::runtime_error("Aircraft CSV must have 8 columns");
        aircraft.push_back({number(row, 0), field(row, 1), number(row, 2),
                            number(row, 3), number(row, 4), number(row, 5),
                            number(row, 6), number(row, 7)});
    }
    return aircraft;
}

} // namespace aerobiz_game
