#pragma once

#include <SDL.h>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace dre::chamber {
struct Preview {
    std::string status;
    std::vector<std::string> rows;
};

Preview run_preview(unsigned id, std::uint32_t seed);
void draw_menu(SDL_Surface& dst, int selected);
void draw_preview(SDL_Surface& dst, unsigned id, const Preview& preview);
std::optional<int> menu_hit(int width, int height, int x, int y);
}
