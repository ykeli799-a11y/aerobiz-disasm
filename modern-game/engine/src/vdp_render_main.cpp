#include "aerobiz_game/rom_video.hpp"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    std::string dump_path;
    std::string output_path;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--dump" && index + 1 < argc) {
            dump_path = argv[++index];
        } else if (argument == "--out" && index + 1 < argc) {
            output_path = argv[++index];
        } else {
            std::cerr << "usage: aerobiz_vdp_render --dump FILE --out FILE.ppm\n";
            return 2;
        }
    }
    if (dump_path.empty() || output_path.empty()) {
        std::cerr << "usage: aerobiz_vdp_render --dump FILE --out FILE.ppm\n";
        return 2;
    }

    try {
        const auto memory = aerobiz_game::video::load_vdp1(dump_path);
        const auto frame = aerobiz_game::video::render_vdp(memory);
        aerobiz_game::video::write_ppm(frame, output_path);
        std::cout << "Rendered " << frame.width << "x" << frame.height
                  << " Mega Drive frame to " << output_path << "\n";
    } catch (const std::exception& error) {
        std::cerr << "VDP render failed: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
