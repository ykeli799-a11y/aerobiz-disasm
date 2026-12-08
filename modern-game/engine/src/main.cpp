#include "aerobiz_game/catalog.hpp"
#include "aerobiz_game/game.hpp"

#include <exception>
#include <iostream>

int main() {
    using namespace aerobiz_game;
    try {
        Game game{};
        game.cities = load_cities_csv("data/cities.csv");
        game.aircraft = load_aircraft_csv("data/aircraft.csv");
        game.airlines.push_back({1, "玩家航空", 12000000, {}, {}, 0, 0, 0});

        std::cout << "航空公司經營模擬核心\n";
        std::cout << "城市資料：" << game.cities.size()
                  << " 個，飛機型號：" << game.aircraft.size() << " 種\n";
        std::cout << "目前資金：" << game.airlines.front().cash << "\n";
        std::cout << "下一步：購買飛機並開設第一條航線。\n";
    } catch (const std::exception& error) {
        std::cerr << "載入遊戲資料失敗：" << error.what() << "\n";
        return 1;
    }
    return 0;
}
