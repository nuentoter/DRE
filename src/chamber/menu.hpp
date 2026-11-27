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
inline constexpr int start_item = 16;
struct Selection {
    int focus = 0;
    std::optional<int> room, experiment;
    bool ready() const { return room.has_value() && experiment.has_value(); }
};
void draw_menu(SDL_Surface& dst, const Selection& selection);
void draw_preview(SDL_Surface& dst, unsigned id, const Preview& preview);
std::optional<int> menu_hit(int width, int height, int x, int y);
}
