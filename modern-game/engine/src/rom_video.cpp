#include "aerobiz_game/rom_video.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace aerobiz_game::video {
namespace {

constexpr std::array<int, 4> kPlaneCells{32, 64, 32, 128};

struct Cell {
    std::uint8_t color{};
    bool priority{};
    std::uint16_t tile{};
};

enum class Shade {
    Normal,
    Shadow,
    Highlight
};

[[nodiscard]] std::uint16_t read_be16(const std::array<std::uint8_t, 0x10000>& data,
                                      std::uint32_t address) noexcept {
    const std::uint32_t at = address & 0xFFFF;
    const std::uint32_t next = (at + 1) & 0xFFFF;
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(data[at]) << 8) | data[next]);
}

[[nodiscard]] Rgb color_rgb(std::uint16_t word, Shade shade) noexcept {
    const std::array<int, 3> components{
        (word >> 1) & 7,
        (word >> 5) & 7,
        (word >> 9) & 7
    };
    std::array<std::uint8_t, 3> output{};
    for (std::size_t i = 0; i < components.size(); ++i) {
        int level = components[i] * 2;
        if (shade == Shade::Shadow) level = components[i];
        if (shade == Shade::Highlight) level = components[i] + 7;
        output[i] = static_cast<std::uint8_t>((level * 255) / 14);
    }
    return {output[0], output[1], output[2]};
}

[[nodiscard]] Cell fetch_cell(const VdpMemory& memory,
                              std::uint32_t name_address,
                              int px, int py,
                              int tile_rows, bool im2) noexcept {
    const std::uint16_t entry = read_be16(memory.vram, name_address);
    const std::uint16_t tile = entry & 0x07FF;
    int tx = px & 7;
    int ty = py % tile_rows;
    if ((entry & 0x0800) != 0) tx = 7 - tx;
    if ((entry & 0x1000) != 0) ty = tile_rows - 1 - ty;
    const std::uint32_t pattern = im2
        ? (static_cast<std::uint32_t>(tile & 0x03FF) << 6)
        : (static_cast<std::uint32_t>(tile) << 5);
    const std::uint32_t byte_address =
        (pattern + static_cast<std::uint32_t>(ty * 4 + tx / 2)) & 0xFFFF;
    const std::uint8_t byte = memory.vram[byte_address];
    const int index = (tx & 1) != 0 ? (byte & 0x0F) : (byte >> 4);
    const int palette = (entry >> 13) & 3;
    return {
        static_cast<std::uint8_t>(palette * 16 + index),
        (entry & 0x8000) != 0,
        tile
    };
}

struct PlaneLine {
    std::vector<Cell> cells;
    std::vector<bool> is_window;
};

[[nodiscard]] PlaneLine draw_plane_line(const VdpMemory& memory,
                                        int line, bool plane_a,
                                        int width, bool im2) {
    const auto& regs = memory.registers;
    const int tile_rows = im2 ? 16 : 8;
    const int cells_w = kPlaneCells[regs[16] & 3];
    const int cells_h = kPlaneCells[(regs[16] >> 4) & 3];
    const int plane_w = cells_w * 8;
    const int plane_h = cells_h * tile_rows;
    const std::uint32_t base = plane_a
        ? (static_cast<std::uint32_t>(regs[2] & 0x38) << 10)
        : (static_cast<std::uint32_t>(regs[4] & 0x07) << 13);

    const std::uint32_t hscroll_base =
        static_cast<std::uint32_t>(regs[13] & 0x3F) << 10;
    const int hscroll_mode = regs[11] & 3;
    const int hscroll_offset = hscroll_mode == 0 ? 0
        : hscroll_mode == 1 ? (line & 7) * 4
        : hscroll_mode == 2 ? (line & ~7) * 4
        : line * 4;
    const std::uint32_t hscroll_address = (hscroll_base +
        static_cast<std::uint32_t>(hscroll_offset) + (plane_a ? 0u : 2u)) & 0xFFFE;
    const int hscroll = read_be16(memory.vram, hscroll_address) & 0x03FF;
    const bool column_scroll = (regs[11] & 0x04) != 0;

    bool line_in_window = false;
    int window_left = 0;
    int window_right = 0;
    std::uint32_t window_base = 0;
    int window_cells = 0;
    const bool h40 = (regs[12] & 0x01) != 0;
    if (plane_a) {
        const int vpos = (regs[18] & 0x1F) * 8;
        line_in_window = (regs[18] & 0x80) != 0 ? line >= vpos : line < vpos;
        const int hpos = (regs[17] & 0x1F) * 16;
        if ((regs[17] & 0x80) != 0) {
            window_left = hpos;
            window_right = width;
        } else {
            window_left = 0;
            window_right = hpos;
        }
        window_base = static_cast<std::uint32_t>(
            regs[3] & (h40 ? 0x3C : 0x3E)) << 10;
        window_cells = h40 ? 64 : 32;
    }

    PlaneLine output{};
    output.cells.reserve(static_cast<std::size_t>(width));
    output.is_window.reserve(static_cast<std::size_t>(width));
    for (int x = 0; x < width; ++x) {
        if (plane_a && (line_in_window || (x >= window_left && x < window_right))) {
            const int cell = (x >> 3) & (window_cells - 1);
            const std::uint32_t address = window_base +
                static_cast<std::uint32_t>(((line / tile_rows) * window_cells + cell) * 2);
            output.cells.push_back(fetch_cell(memory, address, x, line, tile_rows, im2));
            output.is_window.push_back(true);
            continue;
        }

        const int column = std::clamp(x >> 4, 0, 19);
        int vs = column_scroll
            ? memory.vsram[static_cast<std::size_t>(column * 2 + (plane_a ? 0 : 1))]
            : memory.vsram[plane_a ? 0u : 1u];
        vs &= im2 ? 0x07FF : 0x03FF;
        const int py = (line + vs) & (plane_h - 1);
        const int px = (x - hscroll) & (plane_w - 1);
        const std::uint32_t address = base + static_cast<std::uint32_t>(
            ((py / tile_rows) * cells_w + px / 8) * 2);
        output.cells.push_back(fetch_cell(memory, address, px, py, tile_rows, im2));
        output.is_window.push_back(false);
    }
    return output;
}

[[nodiscard]] std::vector<Cell> draw_sprites_line(const VdpMemory& memory,
                                                  int line, int width, bool im2) {
    const auto& regs = memory.registers;
    const bool h40 = (regs[12] & 0x01) != 0;
    const int max_sprites = h40 ? 80 : 64;
    const int tile_rows = im2 ? 16 : 8;
    const std::uint32_t sat_base = static_cast<std::uint32_t>(
        regs[5] & (h40 ? 0x7E : 0x7F)) << 9;
    const int y_line = im2 ? line * 2 + 256 : line + 128;

    struct FoundSprite {
        int x{};
        int y{};
        int hcells{};
        int vcells{};
        std::uint16_t attr{};
    };
    std::vector<FoundSprite> found;
    found.reserve(16);
    int link = 0;
    for (int n = 0; n < max_sprites; ++n) {
        const int entry = h40 ? link : (link & 63);
        const std::uint32_t address =
            (sat_base + static_cast<std::uint32_t>(entry * 8)) & 0xFFFF;
        const int sy = read_be16(memory.vram, address) & (im2 ? 0x03FF : 0x01FF);
        const std::uint8_t size = memory.vram[(address + 2) & 0xFFFF];
        const int next = memory.vram[(address + 3) & 0xFFFF] & 0x7F;
        const int hcells = ((size >> 2) & 3) + 1;
        const int vcells = (size & 3) + 1;
        if (y_line >= sy && y_line < sy + vcells * tile_rows) {
            const std::uint16_t attr = read_be16(memory.vram, address + 4);
            const int sx = read_be16(memory.vram, address + 6) & 0x01FF;
            found.push_back({sx, sy, hcells, vcells, attr});
        }
        if (next == 0 || (h40 && next >= max_sprites)) break;
        link = next;
    }

    std::vector<Cell> output(static_cast<std::size_t>(width));
    for (const FoundSprite& sprite : found) {
        const bool hflip = (sprite.attr & 0x0800) != 0;
        const bool vflip = (sprite.attr & 0x1000) != 0;
        const int sprite_height = sprite.vcells * tile_rows;
        int row = y_line - sprite.y;
        if (vflip) row = sprite_height - 1 - row;
        for (int cx = 0; cx < sprite.hcells; ++cx) {
            const int col = hflip ? sprite.hcells - 1 - cx : cx;
            const std::uint32_t tile = static_cast<std::uint32_t>(
                (sprite.attr & 0x07FF) + col * sprite.vcells + row / tile_rows) & 0x07FF;
            const std::uint32_t pattern = im2
                ? ((tile & 0x03FF) << 6)
                : (tile << 5);
            const int ty = row % tile_rows;
            for (int pixel_x = 0; pixel_x < 8; ++pixel_x) {
                const int x = sprite.x - 128 + cx * 8 + pixel_x;
                if (x < 0 || x >= width) continue;
                const int tx = hflip ? 7 - pixel_x : pixel_x;
                const std::uint32_t address =
                    (pattern + static_cast<std::uint32_t>(ty * 4 + tx / 2)) & 0xFFFF;
                const std::uint8_t byte = memory.vram[address];
                const int index = (tx & 1) != 0 ? (byte & 0x0F) : (byte >> 4);
                Cell& cell = output[static_cast<std::size_t>(x)];
                if (index == 0 || (cell.color & 15) != 0) continue;
                cell.color = static_cast<std::uint8_t>(((sprite.attr >> 13) & 3) * 16 + index);
                cell.priority = (sprite.attr & 0x8000) != 0;
                cell.tile = static_cast<std::uint16_t>(tile);
            }
        }
    }
    return output;
}

} // namespace

VdpMemory load_vdp1(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("cannot open VDP1 dump: " + path.string());

    std::array<char, 4> magic{};
    input.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    if (!input || magic != std::array<char, 4>{'V', 'D', 'P', '1'})
        throw std::runtime_error("invalid VDP1 dump magic");

    std::array<std::uint8_t, 4> version{};
    input.read(reinterpret_cast<char*>(version.data()), static_cast<std::streamsize>(version.size()));
    if (!input || version[0] != 1)
        throw std::runtime_error("unsupported VDP1 dump version");

    VdpMemory memory{};
    input.read(reinterpret_cast<char*>(memory.vram.data()),
               static_cast<std::streamsize>(memory.vram.size()));
    if (!input) throw std::runtime_error("truncated VDP1 VRAM");

    std::array<std::uint8_t, 128> cram_bytes{};
    input.read(reinterpret_cast<char*>(cram_bytes.data()),
               static_cast<std::streamsize>(cram_bytes.size()));
    if (!input) throw std::runtime_error("truncated VDP1 CRAM");
    for (std::size_t i = 0; i < memory.cram.size(); ++i) {
        memory.cram[i] = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(cram_bytes[i * 2]) << 8) |
            cram_bytes[i * 2 + 1]);
    }

    std::array<std::uint8_t, 80> vsram_bytes{};
    input.read(reinterpret_cast<char*>(vsram_bytes.data()),
               static_cast<std::streamsize>(vsram_bytes.size()));
    if (!input) throw std::runtime_error("truncated VDP1 VSRAM");
    for (std::size_t i = 0; i < memory.vsram.size(); ++i) {
        memory.vsram[i] = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(vsram_bytes[i * 2]) << 8) |
            vsram_bytes[i * 2 + 1]);
    }

    input.read(reinterpret_cast<char*>(memory.registers.data()),
               static_cast<std::streamsize>(memory.registers.size()));
    if (!input) throw std::runtime_error("truncated VDP1 registers");
    char extra{};
    if (input.read(&extra, 1)) throw std::runtime_error("unexpected trailing data in VDP1 dump");
    return memory;
}

Frame render_vdp(const VdpMemory& memory) {
    const auto& regs = memory.registers;
    const bool h40 = (regs[12] & 0x01) != 0;
    const int width = h40 ? 320 : 256;
    const int height = (regs[1] & 0x08) != 0 ? 240 : 224;
    const bool im2 = (regs[12] & 0x06) == 0x06;
    if (im2) throw std::runtime_error("VDP interlace mode 2 is not supported");
    const bool display_enabled = (regs[1] & 0x40) != 0;
    const bool shadow_highlight = (regs[12] & 0x08) != 0;
    const int backdrop_index = regs[7] & 0x3F;

    Frame frame{};
    frame.width = width;
    frame.height = height;
    frame.pixels.resize(static_cast<std::size_t>(width * height));

    for (int y = 0; y < height; ++y) {
        if (!display_enabled) {
            const Rgb backdrop = color_rgb(memory.cram[static_cast<std::size_t>(backdrop_index)],
                                           Shade::Normal);
            std::fill_n(frame.pixels.begin() + static_cast<std::ptrdiff_t>(y * width),
                        width, backdrop);
            continue;
        }

        const PlaneLine plane_b = draw_plane_line(memory, y, false, width, im2);
        const PlaneLine plane_a = draw_plane_line(memory, y, true, width, im2);
        const std::vector<Cell> sprites = draw_sprites_line(memory, y, width, im2);

        for (int x = 0; x < width; ++x) {
            const Cell& b = plane_b.cells[static_cast<std::size_t>(x)];
            const Cell& a = plane_a.cells[static_cast<std::size_t>(x)];
            const Cell& s = sprites[static_cast<std::size_t>(x)];
            const bool b_opaque = (b.color & 15) != 0;
            const bool a_opaque = (a.color & 15) != 0;
            const bool s_opaque = (s.color & 15) != 0;
            const bool shadowed = shadow_highlight && !b.priority && !a.priority;
            const bool sprite_operator = shadow_highlight && s_opaque &&
                (s.color == 0x3E || s.color == 0x3F);

            enum class Pick { Sprite, PlaneA, PlaneB, Backdrop };
            Pick pick = Pick::Backdrop;
            if (s_opaque && s.priority) pick = Pick::Sprite;
            else if (a_opaque && a.priority) pick = Pick::PlaneA;
            else if (b_opaque && b.priority) pick = Pick::PlaneB;
            else if (s_opaque) pick = Pick::Sprite;
            else if (a_opaque) pick = Pick::PlaneA;
            else if (b_opaque) pick = Pick::PlaneB;

            Shade shade = shadowed ? Shade::Shadow : Shade::Normal;
            if (pick == Pick::Sprite) {
                if (sprite_operator) {
                    if (a_opaque && a.priority) pick = Pick::PlaneA;
                    else if (b_opaque && b.priority) pick = Pick::PlaneB;
                    else if (a_opaque) pick = Pick::PlaneA;
                    else if (b_opaque) pick = Pick::PlaneB;
                    else pick = Pick::Backdrop;
                    shade = s.color == 0x3F ? Shade::Shadow
                        : (shadowed ? Shade::Normal : Shade::Highlight);
                } else if (s.priority) {
                    shade = Shade::Normal;
                }
            }

            std::uint8_t color_index = static_cast<std::uint8_t>(backdrop_index);
            if (pick == Pick::Sprite) {
                color_index = s.color;
                shade = (s.priority || !shadowed) ? Shade::Normal : Shade::Shadow;
            } else if (pick == Pick::PlaneA) {
                color_index = a.color;
            } else if (pick == Pick::PlaneB) {
                color_index = b.color;
            } else if (shadow_highlight && !b.priority && !a.priority) {
                shade = Shade::Shadow;
            }
            frame.pixels[static_cast<std::size_t>(y * width + x)] =
                color_rgb(memory.cram[color_index], shade);
        }
    }
    return frame;
}

void write_ppm(const Frame& frame, const std::filesystem::path& path) {
    if (frame.width <= 0 || frame.height <= 0 ||
        frame.pixels.size() != static_cast<std::size_t>(frame.width * frame.height)) {
        throw std::runtime_error("invalid framebuffer dimensions");
    }
    std::ofstream output(path, std::ios::binary);
    if (!output) throw std::runtime_error("cannot write PPM: " + path.string());
    output << "P6\n" << frame.width << ' ' << frame.height << "\n255\n";
    for (const Rgb& pixel : frame.pixels) {
        const std::array<char, 3> bytes{
            static_cast<char>(pixel.r),
            static_cast<char>(pixel.g),
            static_cast<char>(pixel.b)
        };
        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    if (!output) throw std::runtime_error("failed while writing PPM: " + path.string());
}

} // namespace aerobiz_game::video
