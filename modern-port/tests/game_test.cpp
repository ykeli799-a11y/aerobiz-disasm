#include "aerobiz/game.hpp"
#include "aerobiz/original_map_data.hpp"

#include <cassert>

int main() {
    using namespace aerobiz;
    const auto menu_selection = decode_scenario_menu_selection(0x050BU);
    assert(menu_selection.has_value());
    assert(menu_selection->stat_type_index == 11U);
    assert(menu_selection->display_variant == 5U);
    assert(!decode_scenario_menu_selection(0xFFFFU).has_value());
    assert(!decode_scenario_menu_selection(0xFFFEU).has_value());
    assert(!decode_scenario_menu_selection(0x080BU).has_value());

    // GetCharStat: descriptor byte selects a field in the player's 0x39-byte record.
    CharacterStatLookupData character_stats{};
    character_stats.descriptor_field_offsets[0] = 0x12U;
    character_stats.descriptor_field_offsets[88] = 0x38U;
    character_stats.player_character_records[0][0x12] = 73U;
    character_stats.player_character_records[3][0x38] = 91U;
    assert(get_character_stat(character_stats, 0U, 0U).value() == 73U);
    assert(get_character_stat(character_stats, 3U, 88U).value() == 91U);
    assert(!get_character_stat(character_stats, 4U, 0U).has_value());
    assert(!get_character_stat(character_stats, 0U, 89U).has_value());
    character_stats.descriptor_field_offsets[1] = 0x39U;
    assert(!get_character_stat(character_stats, 0U, 1U).has_value());

    // CharPairIndex uses upper*(upper-1)/2 + lower after sorting the pair.
    assert(calculate_char_pair_index(0U, 1U, 32U).value() == 0U);
    assert(calculate_char_pair_index(3U, 7U, 32U).value() == 24U);
    assert(calculate_char_pair_index(7U, 3U, 32U).value() == 24U);
    assert(!calculate_char_pair_index(4U, 4U, 32U).has_value());
    assert(!calculate_char_pair_index(32U, 1U, 32U).has_value());
    assert(get_route_revenue_class_index(0xA3U) == 10U);
    assert(get_route_revenue_class_index(0x0FU) == 0U);

    // CalcRevenue mode 2: sum active city descriptor products, then cap by
    // the descriptor selected by the player's +$01 field.
    CalcRevenueMode2Inputs mode2_inputs{};
    mode2_inputs.player_descriptor_index = 2U;
    mode2_inputs.city_flags[0] = true;
    mode2_inputs.city_flags[1] = true;
    mode2_inputs.city_flags[2] = false;
    mode2_inputs.descriptors[0] = {2U, 3U};
    mode2_inputs.descriptors[1] = {4U, 5U};
    mode2_inputs.descriptors[2] = {8U, 9U};
    assert(calculate_calc_revenue_mode2_accumulator(mode2_inputs).value() == 26U);
    mode2_inputs.descriptors[2] = {3U, 4U};
    assert(calculate_calc_revenue_mode2_accumulator(mode2_inputs).value() == 12U);
    mode2_inputs.player_descriptor_index = 89U;
    assert(!calculate_calc_revenue_mode2_accumulator(mode2_inputs).has_value());

    // CalcRevenue common tail: /50, flight factor /100, then
    // (signed frame_counter / 3 + 30) /100.
    assert(finalize_calc_revenue(5000U, 50U, 100U, 0) == 30U);
    assert(finalize_calc_revenue(5000U, 50U, 200U, 300) == 260U);
    assert(finalize_calc_revenue(4999U, 50U, 100U, 0) == 29U);
    assert(finalize_calc_revenue(0U, 50U, 255U, 0) == 0U);

    // CalcRevenue mode 0/1: each mode reads a different byte from the same
    // 16 x 12-byte runtime lookup records at $FFA6B9.
    CalcRevenueMode01Inputs revenue_inputs{};
    revenue_inputs.route_slot_count_a = 1U;
    revenue_inputs.flight_parameter = 100U;
    revenue_inputs.frame_counter = 0;
    revenue_inputs.route_records[0].set_origin_index(0U);
    revenue_inputs.route_records[0].set_destination_index(7U);
    revenue_inputs.route_records[0].set_parameter_03(255U);
    revenue_inputs.route_records[0].bytes[2] = 0x00U; // category 0
    revenue_inputs.lookup_records[0].bytes[1] = 255U; // mode 1: $FFA6B9 = record +1
    revenue_inputs.lookup_records[0].bytes[9] = 255U; // mode 0: $FFA6C1 = record +9
    assert(calculate_calc_revenue_mode01(
        revenue_inputs, CalcRevenueRouteMode::Mode0).value() == 4U);
    assert(calculate_calc_revenue_mode01(
        revenue_inputs, CalcRevenueRouteMode::Mode1).value() == 6U);

    revenue_inputs.route_records[0].set_status_flag(kRouteFlagSuspended, true);
    assert(calculate_calc_revenue_mode01(
        revenue_inputs, CalcRevenueRouteMode::Mode0).value() == 0U);
    revenue_inputs.route_records[0].set_status_flag(kRouteFlagSuspended, false);
    revenue_inputs.route_slot_count_a = 40U;
    revenue_inputs.route_slot_count_b = 1U;
    assert(!calculate_calc_revenue_mode01(
        revenue_inputs, CalcRevenueRouteMode::Mode0).has_value());

    assert(classify_route_slot_result(0U) == RouteSlotPath::Interactive);
    assert(classify_route_slot_result(3U) == RouteSlotPath::Interactive);
    assert(classify_route_slot_result(4U) == RouteSlotPath::Alternate);
    assert(classify_route_slot_result(0xFEU) == RouteSlotPath::Alternate);
    assert(classify_route_slot_result(0xFFU) == RouteSlotPath::Finished);

    // AnalyzeRouteProfit phase 3: quality * (stat + 1) / 4, minimum 1.
    assert(calculate_route_slot_cost_contribution(40U, 9U) == 100U);
    assert(calculate_route_slot_cost_contribution(1U, 0U) == 1U);
    assert(calculate_route_slot_cost_contribution(0U, 255U) == 1U);
    assert(calculate_route_slot_cost_contribution(255U, 255U) == 16320U);

    // AnalyzeRouteProfit phase 1 city/stat forecast.
    assert(calculate_city_stat_forecast(100U, 10U, 8U, 0) == 75U);
    assert(calculate_city_stat_forecast(9U, 10U, 8U, 0) == 7U);
    assert(calculate_city_stat_forecast(100U, 0U, 8U, 120) == 0U);
    assert(calculate_city_stat_forecast(100U, 10U, 8U, 300) == 325U);
    assert(calculate_city_stat_forecast(255U, 255U, 255U, 0) == 4913U);

    // AnalyzeRouteProfit phase 2 aircraft-slot forecast.
    assert(calculate_aircraft_slot_forecast(0U, 9U, 0) == 60U);
    assert(calculate_aircraft_slot_forecast(10U, 9U, 0) == 90U);
    assert(calculate_aircraft_slot_forecast(10U, 9U, 300) == 390U);
    assert(calculate_aircraft_slot_forecast(255U, 255U, 0) == 1459U);

    // Combined first three AnalyzeRouteProfit phases for one player.
    PlayerProfitabilityForecastInputs forecast_inputs{};
    forecast_inputs.cities[0] = {true, 100U, 10U, 8U};
    forecast_inputs.cities[1] = {false, 100U, 10U, 8U}; // inactive descriptor
    forecast_inputs.cities[2] = {true, 100U, 0U, 8U};   // inactive city/player pair
    forecast_inputs.aircraft_slots[0] = {true, 10U, 9U};
    forecast_inputs.aircraft_slots[1] = {false, 10U, 9U};
    forecast_inputs.route_entries[0] = {true, 40U, 9U, 10U};
    forecast_inputs.route_entries[1] = {false, 40U, 9U, 20U};
    forecast_inputs.route_entries[2] = {true, 1U, 0U, 0U};
    const PlayerProfitabilityForecast forecast =
        calculate_player_profitability_forecast(forecast_inputs, 0);
    assert(forecast.expense_tab_a[0] == 75U);
    assert(forecast.expense_tab_a[1] == 90U);
    assert(forecast.expense_tab_a[2] == 101U);
    assert(forecast.route_entry_values[0] == 110U);
    assert(forecast.route_entry_values[1] == 20U);
    assert(forecast.route_entry_values[2] == 1U);

    PlayerProfitabilityForecastInputs overflow_inputs{};
    for (CityProfitabilityEntry& city : overflow_inputs.cities)
        city = {true, 255U, 255U, 255U};
    overflow_inputs.route_entries[0] = {true, 40U, 9U, 65530U};
    const PlayerProfitabilityForecast overflow_forecast =
        calculate_player_profitability_forecast(overflow_inputs, 0);
    assert(overflow_forecast.expense_tab_a[0] ==
           static_cast<std::uint16_t>(89U * 4913U));
    assert(overflow_forecast.route_entry_values[0] == 94U);
    assert(overflow_forecast.expense_tab_a[2] == 100U);

    OriginalRouteRecord original_record{};
    original_record.bytes[0x04] = 0xA5U; // Unmapped byte must survive edits.
    original_record.set_origin_index(12U);
    original_record.set_destination_index(27U);
    original_record.bytes[kOriginalRoutePackedAircraftOffset] = 0x43U;
    original_record.set_parameter_03(8U);
    original_record.bytes[kOriginalRouteStatusOffset] =
        static_cast<std::uint8_t>(kRouteFlagSuspended | kRouteFlagPendingUpdate);
    assert(original_record.origin_index() == 12U);
    assert(original_record.destination_index() == 27U);
    assert(original_record.packed_aircraft_type() == 0x43U);
    assert(original_record.aircraft_class_a() == 3U);
    assert(original_record.aircraft_class_b() == 4U);
    assert(original_record.parameter_03() == 8U);
    assert(original_record.suspended());
    assert(original_record.pending_update());
    original_record.set_status_flag(kRouteFlagSuspended, false);
    assert(!original_record.suspended());
    assert(original_record.pending_update());
    assert(original_record.bytes[0x04] == 0xA5U);
    assert(sizeof(original_record.bytes) == 0x14U);
    assert(kOriginalRouteRecordsPerPlayer == 40U);
    assert(kOriginalRoutePlayerStride == 0x320U);

    OriginalAircraftAssignmentRecord aircraft_assignment{};
    aircraft_assignment.bytes = {0xA5U, 2U, 5U, 7U};
    assert(aircraft_assignment.aircraft_class_a_count() == 2U);
    assert(aircraft_assignment.aircraft_class_b_count() == 5U);
    assert(aircraft_assignment.aircraft_class_c_count() == 7U);
    assert(aircraft_assignment.bytes[0] == 0xA5U); // Unknown byte is preserved.

    // Original route-map city coordinates ($05E948), packed X:Y bytes.
    assert(original_map::kCityCount == 89U);
    assert(original_map::kRomTableAddress == 0x05E948U);
    assert(original_map::city_name(12U) == "Tokyo");
    assert(original_map::city_name(63U) == "Taipei");
    assert(original_map::city_name(89U).empty());
    assert(original_map::kAsiaCityCodes.size() == 25U);
    assert(original_map::city_route_position(0U)->x == 0x21U);
    assert(original_map::city_route_position(0U)->y == 0x30U);
    assert(original_map::city_route_position(88U)->x == 0xD1U);
    assert(original_map::city_route_position(88U)->y == 0x6FU);
    for (const original_map::MapPoint point : original_map::kCityRoutePositions) {
        assert(point.x != 0U);
        assert(point.y != 0U);
    }
    assert(!original_map::city_route_position(89U).has_value());
    const auto route_line = original_map::make_route_line(0U, 88U, 10U, 10U);
    assert(route_line.has_value());
    assert(route_line->origin.x == 0x21U);
    assert(route_line->destination.x == 0xD1U);
    assert(route_line->color_code == 1U);
    assert(original_map::make_route_line(0U, 88U, 11U, 10U)->color_code == 2U);
    assert(!original_map::make_route_line(0U, 0U, 1U, 1U).has_value());
    assert(!original_map::make_route_line(0U, 89U, 1U, 1U).has_value());

    GameState state{};
    state.cities = {{1, "A"}, {2, "B"}};
    state.aircraft = {{7, "Test aircraft", 500}};
    state.players[0] = Player{};
    state.players[0]->active = true;
    state.players[0]->cash = 1000;

    const Route route{1, 2, 7, 4, 250, 700, 0, kRouteFlagEstablished};
    assert(try_add_route(state, 0, route) == Result::Ok);
    assert(state.players[0]->routes.size() == 1U);
    assert(set_route_suspended(state, 0, 0, true) == Result::Ok);
    assert(state.players[0]->routes[0].suspended());
    assert(set_route_suspended(state, 0, 0, false) == Result::Ok);
    assert(!state.players[0]->routes[0].suspended());
    assert(remove_route(state, 0, 0) == Result::Ok);
    assert(state.players[0]->routes.empty());

    assert(try_add_route(state, 0, Route{1, 2, 7, 15}) == Result::InvalidFrequency);
    assert(try_add_route(state, 0, Route{1, 9, 7, 1}) == Result::InvalidCity);
    assert(try_add_route(state, 0, Route{1, 2, 99, 1}) == Result::InvalidAircraft);
    assert(purchase_aircraft(state, 0, 7) == Result::Ok);
    assert(state.players[0]->cash == 500);
    assert(purchase_aircraft(state, 0, 7) == Result::InsufficientFunds);

    Player& player = *state.players[0];
    player.current_quarter.revenue = 800;
    player.finance_inputs.expense_accumulators_ff0290 = {100, 50, 25};
    player.finance_inputs.expense_accumulators_ff03f0 = {10, 20, 30};
    player.finance_inputs.additional_finance_words_ff09a2 = {200, 0x1111, 65, 0x2222};
    const FinancialBreakdown finances = calculate_player_finances(player);
    assert(finances.income == 1000);
    assert(finances.expenses == 300);
    assert(finances.profit == 700);

    // AnalyzeRouteProfit's six precomputed word values debit cash immediately.
    const ProfitabilityCostInputs frame_costs{{1U, 2U, 3U}, {4U, 5U, 6U}};
    player.cash = 1000;
    const std::int64_t frame_cost_total = apply_profitability_costs(player, frame_costs);
    assert(frame_cost_total == 21);
    assert(player.cash == 979);
    assert(player.finance_inputs.expense_accumulators_ff0290[0] == 1U);
    assert(player.finance_inputs.expense_accumulators_ff0290[2] == 3U);
    assert(player.finance_inputs.expense_accumulators_ff03f0[0] == 4U);
    assert(player.finance_inputs.expense_accumulators_ff03f0[2] == 6U);
    assert(player.current_quarter.expenses == 0); // Not a quarterly ledger posting.

    player.cash = 50000;
    player.current_quarter = {900, 120, 8};
    player.previous_quarter = {700, 80, 4};
    player.finance_inputs.persistent_ai_parameters = {3, 4, 5};
    player.finance_inputs.transient_ai_parameters = {6, 7, 8};
    initialize_quarter(player, true, true);
    assert(player.cash == 250000);
    assert(player.current_quarter.revenue == 0);
    assert(player.previous_quarter.revenue == 700);
    assert(player.previous_quarter.expenses == 80);
    assert(player.approval == 100);
    assert(player.finance_inputs.persistent_ai_parameters[0] == 3);
    assert(player.finance_inputs.transient_ai_parameters[0] == 0);
    assert(player.finance_inputs.additional_finance_words_ff09a2[0] == 0);
    assert(player.finance_inputs.additional_finance_words_ff09a2[2] == 0);

    player.cash = 0;
    initialize_quarter(player, false, false);
    assert(player.cash == kMinimumCashBalance);

    record_financials(player, 100, 20, 5);
    close_quarter(player);
    assert(player.previous_quarter.revenue == 100);
    assert(player.previous_quarter.expenses == 20);
    assert(player.current_quarter.revenue == 0);
    assert(player.approval == 100);

    advance_month(state);
    assert(state.month == 1U && state.quarter == 0U);
    state.month = 11U;
    advance_month(state);
    assert(state.month == 0U && state.quarter == 0U && state.year == 1991U);

    // RangeLookup ($00D648): thresholds come from the original $05ECBC table.
    assert(lookup_character_range(0U) == 0U);
    assert(lookup_character_range(6U) == 0U);
    assert(lookup_character_range(7U) == 1U);
    assert(lookup_character_range(9U) == 2U);
    assert(lookup_character_range(31U) == 6U);
    assert(lookup_character_range(32U) == 0U);
    assert(lookup_character_range(48U) == 0U);
    assert(lookup_character_range(49U) == 1U);
    assert(lookup_character_range(89U) == 7U);
    assert(lookup_character_range(90U) == 0xFFU);

    // CharCodeCompare ($006F42): identical, low/low table, and cross-range table.
    assert(compare_character_codes(5U, 5U) == 0U);
    assert(compare_character_codes(0U, 1U) == 0U);
    assert(compare_character_codes(0U, 7U) == 2U);
    assert(compare_character_codes(7U, 50U) == 2U);
    assert(compare_character_codes(50U, 7U) == 2U);
    assert(compare_character_codes(7U, 49U) == 0U);
    assert(compare_character_codes(6U, 50U) == 0xFFFFU);
    assert(compare_character_codes(50U, 51U) == 0xFFFFU);
    assert(compare_character_codes(7U, 90U) == 0xFFFFU);

    // SortAircraftByMetric ($00C540): exact source-table selection order for
    // all four scenario regions, plus the two CalcRevenue lookup bytes.
    const auto aircraft_sort_region_0 = sort_aircraft_by_metric(0U);
    assert(aircraft_sort_region_0.has_value());
    const std::array<std::uint8_t, 16> expected_region_0{
        2U, 6U, 8U, 13U, 14U, 5U, 12U, 10U,
        15U, 3U, 7U, 1U, 4U, 9U, 0U, 11U
    };
    assert(aircraft_sort_region_0->sorted_indices == expected_region_0);
    assert(aircraft_sort_region_0->lookup_records[0].bytes[1] == 8U);
    assert(aircraft_sort_region_0->lookup_records[0].bytes[9] == 15U);

    const auto aircraft_sort_region_1 = sort_aircraft_by_metric(1U);
    const std::array<std::uint8_t, 16> expected_region_1{
        13U, 14U, 20U, 12U, 16U, 15U, 17U, 27U,
        21U, 24U, 23U, 19U, 22U, 25U, 18U, 26U
    };
    assert(aircraft_sort_region_1.has_value());
    assert(aircraft_sort_region_1->sorted_indices == expected_region_1);

    const auto aircraft_sort_region_2 = sort_aircraft_by_metric(2U);
    const std::array<std::uint8_t, 16> expected_region_2{
        28U, 40U, 27U, 29U, 30U, 31U, 39U, 36U,
        32U, 33U, 41U, 34U, 38U, 35U, 26U, 37U
    };
    assert(aircraft_sort_region_2.has_value());
    assert(aircraft_sort_region_2->sorted_indices == expected_region_2);

    const auto aircraft_sort_region_3 = sort_aircraft_by_metric(3U);
    const std::array<std::uint8_t, 16> expected_region_3{
        40U, 43U, 46U, 47U, 39U, 42U, 45U, 49U,
        50U, 41U, 44U, 48U, 51U, 52U, 38U, 37U
    };
    assert(aircraft_sort_region_3.has_value());
    assert(aircraft_sort_region_3->sorted_indices == expected_region_3);
    assert(!sort_aircraft_by_metric(4U).has_value());


    // End-to-end data path: SortAircraftByMetric fills the exact runtime
    // lookup records consumed by CalcRevenue modes 0 and 1.
    CalcRevenueMode01Inputs integrated_revenue_inputs{};
    integrated_revenue_inputs.lookup_records =
        aircraft_sort_region_0->lookup_records;
    integrated_revenue_inputs.route_slot_count_a = 1U;
    integrated_revenue_inputs.flight_parameter = 100U;
    integrated_revenue_inputs.route_records[0].set_origin_index(0U);
    integrated_revenue_inputs.route_records[0].set_destination_index(7U);
    integrated_revenue_inputs.route_records[0].set_parameter_03(255U);
    integrated_revenue_inputs.route_records[0].bytes[2] = 0x00U;
    assert(calculate_calc_revenue_mode01(
        integrated_revenue_inputs, CalcRevenueRouteMode::Mode0).value() == 4U);
    assert(calculate_calc_revenue_mode01(
        integrated_revenue_inputs, CalcRevenueRouteMode::Mode1).value() == 6U);

    return 0;
}
