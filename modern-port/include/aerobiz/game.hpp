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
inline constexpr std::uint8_t kRouteFlagSuspended = 0x02;
inline constexpr std::uint8_t kRouteFlagEstablished = 0x04;
inline constexpr std::uint8_t kRouteFlagPendingUpdate = 0x80;
inline constexpr std::int64_t kQuarterFullStipend = 200000;
inline constexpr std::int64_t kQuarterStandardStipend = 100000;
inline constexpr std::int64_t kMinimumCashBalance = 100000;

// Decoded from the packed menu word at $FF0A32 in RunScenarioMenu.
// Low byte is the character/stat index; high byte is the menu display variant.
struct ScenarioMenuSelection {
    std::uint8_t stat_type_index{};
    std::uint8_t display_variant{};
};

[[nodiscard]] std::optional<ScenarioMenuSelection>
decode_scenario_menu_selection(std::uint16_t packed_word) noexcept;

// ManageRouteSlots ($0112EE) returns a selected slot index or 0xFF on cancel.
// RunPlayerTurn ($00D6BE) routes slots 0-3 to purchase/action handling and
// slot 4+ to the alternate slot handler.
enum class RouteSlotPath {
    Interactive,
    Alternate,
    Finished
};

[[nodiscard]] RouteSlotPath classify_route_slot_result(std::uint8_t action_code) noexcept;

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
    std::uint16_t ticket_price{};
    std::uint16_t revenue_target{};
    std::uint16_t gross_revenue{};
    std::uint8_t status_flags{kRouteFlagEstablished};
    std::uint8_t service_quality{};
    std::uint16_t actual_revenue{};
    std::uint16_t passenger_count{};
    std::uint16_t previous_revenue{};

    [[nodiscard]] bool suspended() const noexcept {
        return (status_flags & kRouteFlagSuspended) != 0U;
    }
};

struct QuarterLedger {
    std::int64_t revenue{};
    std::int64_t expenses{};
    std::int64_t other{};
};

// The persistent AI bytes survive quarter initialization; transient bytes do not.
struct FinanceInputs {
    std::array<std::uint16_t, 3> expense_table{};
    std::array<std::uint16_t, 3> ai_expense_table{};
    std::array<std::uint8_t, 3> persistent_ai_parameters{};
    std::array<std::uint8_t, 3> transient_ai_parameters{};
    std::uint32_t route_income{};
    std::uint32_t route_expense{};
};

struct FinancialBreakdown {
    std::int64_t income{};
    std::int64_t expenses{};
    std::int64_t profit{};
};

struct Player {
    bool active{};
    std::uint16_t hub_city_id{};
    std::int64_t cash{};
    std::uint8_t approval{100};
    QuarterLedger current_quarter{};
    QuarterLedger previous_quarter{};
    FinanceInputs finance_inputs{};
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
[[nodiscard]] FinancialBreakdown calculate_player_finances(const Player& player) noexcept;
void record_financials(Player& player, std::int64_t revenue,
                       std::int64_t expenses, std::int64_t other);
void initialize_quarter(Player& player, bool first_quarter,
                        bool receives_full_stipend);
void close_quarter(Player& player);
void advance_month(GameState& state);

} // namespace aerobiz
