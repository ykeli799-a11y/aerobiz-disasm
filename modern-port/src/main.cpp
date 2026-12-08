#include "aerobiz/game.hpp"

#include <iostream>

int main() {
    aerobiz::GameState game{};
    game.cities = {{1, "New York"}, {2, "London"}, {3, "Tokyo"}};
    game.aircraft = {{1, "Boeing 747", 25000000U}, {2, "DC-10", 18000000U}};
    game.players[0] = aerobiz::Player{};
    game.players[0]->active = true;
    game.players[0]->hub_city_id = 1;
    game.players[0]->cash = 100000000;

    std::cout << "航空產業2｜現代化重建核心\n";
    std::cout << "年份：" << game.year << "  月份：" << static_cast<int>(game.month + 1U)
              << "  玩家資金：" << game.players[0]->cash << "\n";
    std::cout << "城市資料：" << game.cities.size()
              << "  機型資料：" << game.aircraft.size() << "\n";
    std::cout << "此執行檔目前是核心驗證入口，尚非完整遊戲介面。\n";
    return 0;
}
