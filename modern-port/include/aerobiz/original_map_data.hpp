#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace aerobiz::original_map {

// Coordinates consumed by DrawRouteLines ($0098D2) from ROM table $05E948.
// Each word packs X in its high byte and Y in its low byte.
// Extracted from the US disassembly; verify against the user's Traditional
// Chinese ROM before claiming byte identity.
struct MapPoint {
    std::uint8_t x{};
    std::uint8_t y{};
};

inline constexpr std::size_t kCityCount = 89;
inline constexpr std::uint32_t kRomTableAddress = 0x05E948U;
inline constexpr std::array<std::string_view, kCityCount> kCityNames{{
    "London",
    "Paris",
    "Frankfurt",
    "Amsterdam",
    "Rome",
    "Berlin",
    "Moscow",
    "Cairo",
    "Tunis",
    "Tehran",
    "Baghdad",
    "New Delhi",
    "Tokyo",
    "Beijing",
    "Seoul",
    "Hong Kong",
    "Singapore",
    "Bangkok",
    "Manila",
    "Sydney",
    "Perth",
    "Auckland",
    "Washington",
    "New York",
    "Chicago",
    "Los Angeles",
    "Dallas",
    "Atlanta",
    "Vancouver",
    "Mexico City",
    "Sao Paulo",
    "Havana",
    "Manchester",
    "Nice",
    "Munich",
    "Brussels",
    "Milan",
    "Copenhagen",
    "Athens",
    "Zurich",
    "Madrid",
    "Barcelona",
    "Helsinki",
    "Stockholm",
    "Oslo",
    "Vienna",
    "Rostov",
    "Kiev",
    "Minsk",
    "Algiers",
    "Lagos",
    "Nairobi",
    "Addis Ababa",
    "Tripoli",
    "Islamabad",
    "Karachi",
    "Calcutta",
    "Bombay",
    "Tashkent",
    "Osaka",
    "Sapporo",
    "Fukuoka",
    "Shanghai",
    "Taipei",
    "Kuala Lumpur",
    "Cebu",
    "Guam",
    "Saipan",
    "Khabarovsk",
    "Brisbane",
    "Melbourne",
    "Adelaide",
    "Nandi",
    "Noumea",
    "Papeete",
    "San Francisco",
    "Seattle",
    "Denver",
    "Phoenix",
    "Philadelphia",
    "Houston",
    "Miami",
    "Toronto",
    "Honolulu",
    "Rio de Janeiro",
    "Kingston",
    "Lima",
    "Buenos Aires",
    "Santiago"
}};

inline constexpr std::array<std::uint8_t, 25> kAsiaCityCodes{{
    9U, 10U, 11U, 12U, 13U, 14U, 15U, 16U, 17U, 18U,
    54U, 55U, 56U, 57U, 58U, 59U, 60U, 61U, 62U, 63U,
    64U, 65U, 66U, 67U, 68U
}};

[[nodiscard]] constexpr std::string_view city_name(std::size_t city_code) noexcept {
    return city_code < kCityNames.size() ? kCityNames[city_code] : std::string_view{};
}

inline constexpr std::array<MapPoint, kCityCount> kCityRoutePositions{{
    MapPoint{33U, 48U},
    MapPoint{35U, 54U},
    MapPoint{42U, 53U},
    MapPoint{39U, 51U},
    MapPoint{46U, 64U},
    MapPoint{45U, 50U},
    MapPoint{60U, 46U},
    MapPoint{57U, 76U},
    MapPoint{42U, 69U},
    MapPoint{71U, 66U},
    MapPoint{66U, 70U},
    MapPoint{83U, 77U},
    MapPoint{118U, 69U},
    MapPoint{101U, 61U},
    MapPoint{109U, 64U},
    MapPoint{101U, 77U},
    MapPoint{101U, 91U},
    MapPoint{95U, 81U},
    MapPoint{112U, 82U},
    MapPoint{131U, 128U},
    MapPoint{100U, 128U},
    MapPoint{147U, 122U},
    MapPoint{199U, 59U},
    MapPoint{201U, 57U},
    MapPoint{194U, 55U},
    MapPoint{174U, 62U},
    MapPoint{190U, 63U},
    MapPoint{196U, 62U},
    MapPoint{169U, 52U},
    MapPoint{188U, 72U},
    MapPoint{229U, 101U},
    MapPoint{202U, 72U},
    MapPoint{32U, 46U},
    MapPoint{40U, 59U},
    MapPoint{44U, 54U},
    MapPoint{38U, 53U},
    MapPoint{42U, 58U},
    MapPoint{43U, 46U},
    MapPoint{54U, 65U},
    MapPoint{39U, 56U},
    MapPoint{28U, 63U},
    MapPoint{35U, 62U},
    MapPoint{51U, 43U},
    MapPoint{46U, 43U},
    MapPoint{42U, 42U},
    MapPoint{47U, 54U},
    MapPoint{55U, 43U},
    MapPoint{55U, 52U},
    MapPoint{54U, 49U},
    MapPoint{35U, 70U},
    MapPoint{32U, 93U},
    MapPoint{57U, 100U},
    MapPoint{61U, 91U},
    MapPoint{45U, 74U},
    MapPoint{80U, 73U},
    MapPoint{77U, 79U},
    MapPoint{87U, 80U},
    MapPoint{80U, 85U},
    MapPoint{78U, 64U},
    MapPoint{115U, 69U},
    MapPoint{119U, 62U},
    MapPoint{110U, 70U},
    MapPoint{105U, 70U},
    MapPoint{108U, 77U},
    MapPoint{98U, 90U},
    MapPoint{114U, 85U},
    MapPoint{122U, 84U},
    MapPoint{123U, 82U},
    MapPoint{111U, 57U},
    MapPoint{133U, 120U},
    MapPoint{126U, 132U},
    MapPoint{122U, 130U},
    MapPoint{149U, 106U},
    MapPoint{142U, 112U},
    MapPoint{162U, 106U},
    MapPoint{172U, 60U},
    MapPoint{171U, 53U},
    MapPoint{181U, 58U},
    MapPoint{178U, 63U},
    MapPoint{200U, 58U},
    MapPoint{190U, 65U},
    MapPoint{200U, 68U},
    MapPoint{199U, 53U},
    MapPoint{154U, 67U},
    MapPoint{232U, 99U},
    MapPoint{203U, 75U},
    MapPoint{203U, 96U},
    MapPoint{220U, 111U},
    MapPoint{209U, 111U}
}};

[[nodiscard]] constexpr std::optional<MapPoint> city_route_position(
    std::size_t city_code) noexcept {
    if (city_code >= kCityRoutePositions.size()) {
        return std::nullopt;
    }
    return kCityRoutePositions[city_code];
}


struct RouteLine {
    MapPoint origin{};
    MapPoint destination{};
    // DrawRouteLines selects the original palette branch: 1 when route[$0E]
    // is >= route[$06], otherwise 2. Keep this as a raw code until the
    // corresponding palette colors are verified against the Chinese ROM.
    std::uint8_t color_code{};
};

[[nodiscard]] constexpr std::optional<RouteLine> make_route_line(
    std::uint8_t origin_city_code, std::uint8_t destination_city_code,
    std::uint16_t route_metric_06, std::uint16_t route_metric_0e) noexcept {
    const auto origin = city_route_position(origin_city_code);
    const auto destination = city_route_position(destination_city_code);
    if (!origin || !destination || origin_city_code == destination_city_code) {
        return std::nullopt;
    }
    return RouteLine{*origin, *destination,
                     static_cast<std::uint8_t>(
                         route_metric_0e >= route_metric_06 ? 1U : 2U)};
}

}  // namespace aerobiz::original_map
