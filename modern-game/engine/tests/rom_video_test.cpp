#include "aerobiz_game/rom_video.hpp"

#include <cstdint>
#include <stdexcept>

using aerobiz_game::video::Frame;
using aerobiz_game::video::Rgb;
using aerobiz_game::video::VdpMemory;
using aerobiz_game::video::render_vdp;

namespace {

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void set_word(VdpMemory& memory, std::uint32_t address, std::uint16_t value) {
    memory.vram[address & 0xFFFF] = static_cast<std::uint8_t>(value >> 8);
    memory.vram[(address + 1) & 0xFFFF] = static_cast<std::uint8_t>(value & 0xFF);
}

void fill_tile(VdpMemory& memory, std::uint16_t tile, std::uint8_t packed_pixel) {
    const std::uint32_t base = static_cast<std::uint32_t>(tile) * 32;
    for (std::uint32_t i = 0; i < 32; ++i) memory.vram[base + i] = packed_pixel;
}

void fill_plane(VdpMemory& memory, std::uint32_t base, std::uint16_t entry) {
    for (int y = 0; y < 32; ++y) {
        for (int x = 0; x < 32; ++x) {
            set_word(memory, base + static_cast<std::uint32_t>((y * 32 + x) * 2), entry);
        }
    }
}

VdpMemory base_memory() {
    VdpMemory memory{};
    memory.registers[1] = 0x40; // Display enabled, 224 lines.
    memory.registers[2] = 0x30; // Plane A at $C000.
    memory.registers[3] = 0x3E; // Window at $F800.
    memory.registers[4] = 0x07; // Plane B at $E000.
    memory.registers[5] = 0x7C; // Sprite table at $F800.
    memory.registers[7] = 0x00; // Backdrop colour 0.
    memory.registers[13] = 0x3F; // H-scroll table at $FC00.
    memory.registers[16] = 0x00; // 32x32 plane.
    memory.cram[0] = 0x0000;
    memory.cram[1] = 0x000E; // Full-intensity red.
    memory.cram[2] = 0x00E0; // Full-intensity green.
    return memory;
}

void test_plane_a_renders_packed_4bpp_tiles() {
    VdpMemory memory = base_memory();
    fill_tile(memory, 1, 0x11);
    fill_plane(memory, 0xC000, 0x8001);
    const Frame frame = render_vdp(memory);
    require(frame.width == 256, "H32 frame width must be 256");
    require(frame.height == 224, "224-line mode must be 224 pixels high");
    require(frame.pixels.size() == 256u * 224u, "framebuffer pixel count is wrong");
    for (const Rgb& pixel : frame.pixels)
        require(pixel == Rgb{255, 0, 0}, "plane A tile did not render as red");
}

void test_transparent_plane_a_reveals_plane_b() {
    VdpMemory memory = base_memory();
    fill_tile(memory, 1, 0x00);
    fill_tile(memory, 2, 0x22);
    fill_plane(memory, 0xC000, 0x8001);
    fill_plane(memory, 0xE000, 0x0002);
    const Frame frame = render_vdp(memory);
    for (const Rgb& pixel : frame.pixels)
        require(pixel == Rgb{0, 255, 0}, "transparent plane A did not reveal plane B");
}

} // namespace

int main() {
    test_plane_a_renders_packed_4bpp_tiles();
    test_transparent_plane_a_reveals_plane_b();
    return 0;
}
