#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace aerobiz_game::video {

struct VdpMemory {
    std::array<std::uint8_t, 0x10000> vram{};
    std::array<std::uint16_t, 64> cram{};
    std::array<std::uint16_t, 40> vsram{};
    std::array<std::uint8_t, 24> registers{};
};

struct Rgb {
    std::uint8_t r{};
    std::uint8_t g{};
    std::uint8_t b{};

    [[nodiscard]] bool operator==(const Rgb&) const noexcept = default;
};

struct Frame {
    int width{};
    int height{};
    std::vector<Rgb> pixels;
};

[[nodiscard]] VdpMemory load_vdp1(const std::filesystem::path& path);
[[nodiscard]] Frame render_vdp(const VdpMemory& memory);
void write_ppm(const Frame& frame, const std::filesystem::path& path);

} // namespace aerobiz_game::video
