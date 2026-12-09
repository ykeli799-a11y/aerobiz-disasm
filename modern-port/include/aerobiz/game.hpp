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

struct ScenarioMenuSelection {
    std::uint8_t stat_type_index{};
    std::uint8_t display_variant{};
};

[[nodiscard]] std::optional<ScenarioMenuSelection>
decode_scenario_menu_selection(std::uint16_t packed_word) noexcept;

// Exact GetCharStat ($009D92) lookup inputs. Each stat descriptor stores a
// character-record byte offset; each player record is 0x39 bytes.
inline constexpr std::size_t kCharacterStatCount = 89;
inline constexpr std::size_t kCharacterRecordSize = 0x39;
struct CharacterStatLookupData {
    std::array<std::uint8_t, kCharacterStatCount> descriptor_field_offsets{};
    std::array<std::array<std::uint8_t, kCharacterRecordSize>, kPlayerCount>
        player_character_records{};
};
[[nodiscard]] std::optional<std::uint8_t> get_character_stat(
    const CharacterStatLookupData& data, std::size_t player_index,
    std::size_t stat_type_index) noexcept;

// CharPairIndex ($0071DE): triangular index for two distinct codes below limit.
[[nodiscard]] std::optional<std::uint16_t> calculate_char_pair_index(
    std::uint8_t code_a, std::uint8_t code_b, std::uint8_t limit) noexcept;
// GetByteField4 ($0074E0): high nibble of route record byte +$02.
[[nodiscard]] std::uint8_t get_route_revenue_class_index(
    std::uint8_t packed_route_byte) noexcept;
// RangeLookup ($00D648) and CharCodeCompare ($006F42), including original ROM tables.
[[nodiscard]] std::uint8_t lookup_character_range(std::uint8_t code) noexcept;
[[nodiscard]] std::uint16_t compare_character_codes(
    std::uint8_t code_a, std::uint8_t code_b) noexcept;

// CalcRevenue mode 2: city-flag accumulator and player-descriptor cap.
struct CalcRevenueDescriptor {
    std::uint8_t lower_scale{}; // original descriptor byte +1
    std::uint8_t upper_scale{}; // original descriptor byte +3
};
struct CalcRevenueMode2Inputs {
    std::array<bool, kCharacterStatCount> city_flags{};
    std::array<CalcRevenueDescriptor, kCharacterStatCount> descriptors{};
    std::uint8_t player_descriptor_index{};
};
[[nodiscard]] std::optional<std::uint32_t> calculate_calc_revenue_mode2_accumulator(
    const CalcRevenueMode2Inputs& inputs) noexcept;
[[nodiscard]] std::optional<std::uint32_t> calculate_calc_revenue_mode2(
    const CalcRevenueMode2Inputs& inputs, std::uint16_t flight_parameter,
    std::int16_t frame_counter) noexcept;

// CalcRevenue ($0092BC) common tail after its mode-specific accumulator.
// Reproduces unsigned 32-bit multiply/divide stages and signed frame/3.
[[nodiscard]] std::uint32_t finalize_calc_revenue(
    std::uint32_t pre_tail_numerator, std::uint32_t pre_tail_divisor,
    std::uint16_t flight_parameter, std::int16_t frame_counter) noexcept;

// ManageRouteSlots ($0112EE) returns a selected slot index or 0xFF on cancel.
// RunPlayerTurn ($00D6BE) routes slots 0-3 to ProcessPlayerTurnAction and
// slot 4+ to the separate handler at $00E8AA.
enum class RouteSlotPath { Interactive, Alternate, Finished };
[[nodiscard]] RouteSlotPath classify_route_slot_result(std::uint8_t slot_result) noexcept;
// AnalyzeRouteProfit phase 3: descriptor[+1] * (stat + 1), divided by four,
// with a minimum contribution of one.
[[nodiscard]] std::uint16_t calculate_route_slot_cost_contribution(
    std::uint8_t descriptor_quality, std::uint8_t stat_value) noexcept;
// AnalyzeRouteProfit phase 1: city/stat forecast for one player and stat.
[[nodiscard]] std::uint16_t calculate_city_stat_forecast(
    std::uint8_t descriptor_quality, std::uint8_t city_popularity,
    std::uint8_t stat_value, std::int16_t frame_counter) noexcept;
// AnalyzeRouteProfit phase 2: one occupied aircraft-slot forecast.
[[nodiscard]] std::uint16_t calculate_aircraft_slot_forecast(
    std::uint8_t descriptor_scale, std::uint8_t stat_value,
    std::int16_t frame_counter) noexcept;

// Inputs for the first three AnalyzeRouteProfit phases, scoped to one player.
// The arrays mirror the original 89 stat/city rows, seven aircraft slots,
// and four $FF0338 entries. Inactive entries are skipped exactly as in the loop.
struct CityProfitabilityEntry {
    bool enabled{};
    std::uint8_t descriptor_quality{};
    std::uint8_t city_popularity{};
    std::uint8_t stat_value{};
};
struct AircraftProfitabilitySlot {
    bool occupied{};
    std::uint8_t descriptor_scale{};
    std::uint8_t stat_value{};
};
struct RouteProfitabilityEntry {
    bool active{};
    std::uint8_t descriptor_quality{};
    std::uint8_t stat_value{};
    std::uint16_t accumulated_value{};
};
struct PlayerProfitabilityForecastInputs {
    std::array<CityProfitabilityEntry, 89> cities{};
    std::array<AircraftProfitabilitySlot, 7> aircraft_slots{};
    std::array<RouteProfitabilityEntry, 4> route_entries{};
};
struct PlayerProfitabilityForecast {
    // These are the three $FF0290 words for one player.
    std::array<std::uint16_t, 3> expense_tab_a{};
    // Updated +$04 words for the four $FF0338 entries.
    std::array<std::uint16_t, 4> route_entry_values{};
};
[[nodiscard]] PlayerProfitabilityForecast calculate_player_profitability_forecast(
    const PlayerProfitabilityForecastInputs& inputs,
    std::int16_t frame_counter) noexcept;

struct City {
    std::uint16_t id{};
    std::string name;
};

struct Aircraft {
    std::uint16_t id{};
    std::string name;
    std::uint32_t purchase_price{};
};

// Byte-exact shell for the original Mega Drive route record. Only offsets
// verified in the disassembly are exposed; unknown bytes remain untouched.
// Original storage: 40 records/player, 0x14 bytes per record.
inline constexpr std::size_t kOriginalRouteRecordSize = 0x14;
inline constexpr std::size_t kOriginalRouteRecordsPerPlayer = 40;
inline constexpr std::size_t kOriginalRoutePlayerStride = 0x320;
inline constexpr std::size_t kOriginalRouteOriginOffset = 0x00;
inline constexpr std::size_t kOriginalRouteDestinationOffset = 0x01;
inline constexpr std::size_t kOriginalRoutePackedAircraftOffset = 0x02;
inline constexpr std::size_t kOriginalRouteParameter03Offset = 0x03;
inline constexpr std::size_t kOriginalRouteStatusOffset = 0x0A;

struct OriginalRouteRecord {
    std::array<std::uint8_t, kOriginalRouteRecordSize> bytes{};

    [[nodiscard]] std::uint8_t origin_index() const noexcept {
        return bytes[kOriginalRouteOriginOffset];
    }
    [[nodiscard]] std::uint8_t destination_index() const noexcept {
        return bytes[kOriginalRouteDestinationOffset];
    }
    [[nodiscard]] std::uint8_t packed_aircraft_type() const noexcept {
        return bytes[kOriginalRoutePackedAircraftOffset];
    }
    // Offset +$03 is used by multiple original routines; its full semantic
    // meaning is not yet settled, so expose it without renaming it frequency.
    [[nodiscard]] std::uint8_t parameter_03() const noexcept {
        return bytes[kOriginalRouteParameter03Offset];
    }
    // Offset +$02 stores two 4-bit aircraft-class indices.
    [[nodiscard]] std::uint8_t aircraft_class_a() const noexcept {
        return static_cast<std::uint8_t>(packed_aircraft_type() & 0x0FU);
    }
    [[nodiscard]] std::uint8_t aircraft_class_b() const noexcept {
        return static_cast<std::uint8_t>((packed_aircraft_type() >> 4U) & 0x0FU);
    }
    void set_origin_index(std::uint8_t value) noexcept {
        bytes[kOriginalRouteOriginOffset] = value;
    }
    void set_destination_index(std::uint8_t value) noexcept {
        bytes[kOriginalRouteDestinationOffset] = value;
    }
    void set_parameter_03(std::uint8_t value) noexcept {
        bytes[kOriginalRouteParameter03Offset] = value;
    }
    void set_status_flag(std::uint8_t flag, bool enabled) noexcept {
        if (enabled) {
            bytes[kOriginalRouteStatusOffset] = static_cast<std::uint8_t>(
                bytes[kOriginalRouteStatusOffset] | flag);
        } else {
            bytes[kOriginalRouteStatusOffset] = static_cast<std::uint8_t>(
                bytes[kOriginalRouteStatusOffset] & static_cast<std::uint8_t>(~flag));
        }
    }
    [[nodiscard]] std::uint8_t status_flags() const noexcept {
        return bytes[kOriginalRouteStatusOffset];
    }
    [[nodiscard]] bool suspended() const noexcept {
        return (status_flags() & kRouteFlagSuspended) != 0U;
    }
    [[nodiscard]] bool pending_update() const noexcept {
        return (status_flags() & kRouteFlagPendingUpdate) != 0U;
    }
};
static_assert(sizeof(OriginalRouteRecord) == kOriginalRouteRecordSize);
static_assert(kOriginalRouteRecordsPerPlayer * kOriginalRouteRecordSize ==
              kOriginalRoutePlayerStride);

inline constexpr std::size_t kCalcRevenueLookupRecordCount = 16;
inline constexpr std::size_t kCalcRevenueLookupRecordSize = 12;
struct CalcRevenueLookupRecord {
    std::array<std::uint8_t, kCalcRevenueLookupRecordSize> bytes{};
};
enum class CalcRevenueRouteMode : std::uint8_t { Mode0 = 0U, Mode1 = 1U };
struct CalcRevenueMode01Inputs {
    std::array<OriginalRouteRecord, kOriginalRouteRecordsPerPlayer> route_records{};
    std::array<CalcRevenueLookupRecord, kCalcRevenueLookupRecordCount> lookup_records{};
    std::uint8_t route_slot_count_a{};
    std::uint8_t route_slot_count_b{};
    std::uint16_t flight_parameter{};
    std::int16_t frame_counter{};
};
// CalcRevenue ($0092BC) modes 0 and 1. Lookup records mirror the 16 x 12-byte
// runtime block beginning at $FFA6B8: mode 1 reads byte +1, mode 0 reads +9.
[[nodiscard]] std::optional<std::uint32_t> calculate_calc_revenue_mode01(
    const CalcRevenueMode01Inputs& inputs, CalcRevenueRouteMode mode) noexcept;

struct AircraftMetricSortResult {
    std::array<CalcRevenueLookupRecord, kCalcRevenueLookupRecordCount> lookup_records{};
    std::array<std::uint8_t, kCalcRevenueLookupRecordCount> sorted_indices{};
};
// SortAircraftByMetric ($00C540): returns the exact 16 records copied to
// $FFA6B8 and the corresponding source indices written to $FF1278.
[[nodiscard]] std::optional<AircraftMetricSortResult>
sort_aircraft_by_metric(std::uint8_t scenario_region) noexcept;

// Raw four-byte aircraft assignment record at $FF0120 + player*4.
// The first byte is not yet semantically decoded; bytes +1..+3 are the
// three aircraft-class counts consumed by AnalyzeRouteProfit/CalcRevenue.
inline constexpr std::size_t kAircraftAssignmentRecordSize = 4;
inline constexpr std::size_t kAircraftClassACountOffset = 1;
inline constexpr std::size_t kAircraftClassBCountOffset = 2;
inline constexpr std::size_t kAircraftClassCCountOffset = 3;
struct OriginalAircraftAssignmentRecord {
    std::array<std::uint8_t, kAircraftAssignmentRecordSize> bytes{};

    [[nodiscard]] std::uint8_t aircraft_class_a_count() const noexcept {
        return bytes[kAircraftClassACountOffset];
    }
    [[nodiscard]] std::uint8_t aircraft_class_b_count() const noexcept {
        return bytes[kAircraftClassBCountOffset];
    }
    [[nodiscard]] std::uint8_t aircraft_class_c_count() const noexcept {
        return bytes[kAircraftClassCCountOffset];
    }
};
static_assert(sizeof(OriginalAircraftAssignmentRecord) == kAircraftAssignmentRecordSize);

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
    // These two longword accumulators correspond to player record offsets
    // +$0A (income) and +$0E (expenses) used by CalcPlayerFinances.
    std::int64_t revenue{};
    std::int64_t expenses{};
    std::int64_t other{};
};

// CalcPlayerFinances ($0103B0) also reads three words from $FF0290,
// three words from $FF03F0, and a per-player 8-byte block at $FF09A2.
// Names describe the exact inputs without guessing their gameplay origin.
struct FinanceInputs {
    std::array<std::uint16_t, 3> expense_accumulators_ff0290{};
    std::array<std::uint16_t, 3> expense_accumulators_ff03f0{};
    std::array<std::uint8_t, 3> persistent_ai_parameters{};
    std::array<std::uint8_t, 3> transient_ai_parameters{};
    // Four words at $FF09A2 + player*8; only words 0 and 2 are
    // currently consumed by CalcPlayerFinances. Preserve words 1 and 3.
    std::array<std::uint16_t, 4> additional_finance_words_ff09a2{};
};

// The six word-sized values produced by AnalyzeRouteProfit ($029580).
// These are frame-level cash deductions, distinct from quarterly ledger totals.
struct ProfitabilityCostInputs {
    std::array<std::uint16_t, 3> expense_tab_a{};
    std::array<std::uint16_t, 3> expense_tab_b{};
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
    Ok, InvalidPlayer, InactivePlayer, InvalidCity, InvalidAircraft,
    InvalidFrequency, RouteLimitReached, InsufficientFunds, RouteNotFound
};

bool add_route(GameState& state, std::size_t player_index, const Route& route);
Result try_add_route(GameState& state, std::size_t player_index, const Route& route);
Result set_route_suspended(GameState& state, std::size_t player_index,
                           std::size_t route_index, bool suspended);
Result remove_route(GameState& state, std::size_t player_index, std::size_t route_index);
Result purchase_aircraft(GameState& state, std::size_t player_index, std::uint16_t aircraft_id);
[[nodiscard]] FinancialBreakdown calculate_player_finances(const Player& player) noexcept;
// Applies the six precomputed AnalyzeRouteProfit values and its direct cash debit.
[[nodiscard]] std::int64_t apply_profitability_costs(
    Player& player, const ProfitabilityCostInputs& costs) noexcept;
void record_financials(Player& player, std::int64_t revenue,
                       std::int64_t expenses, std::int64_t other);
void initialize_quarter(Player& player, bool first_quarter,
                        bool receives_full_stipend);
void close_quarter(Player& player);
void advance_month(GameState& state);

} // namespace aerobiz
