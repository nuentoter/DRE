#pragma once

#include "dre/chamber/scene.hpp"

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
inline constexpr int room_count = 3;
inline constexpr int motion_item = room_count;
inline constexpr int experiment_first = motion_item+1;
inline constexpr int experiment_count = 10;
inline constexpr int start_item = experiment_first+experiment_count;
inline constexpr int motion_previous = start_item+1;

enum class MenuMove { tab, left, right, up, down };
Room menu_room(int index);

struct Selection {
    int focus = 0;
    std::optional<int> room, experiment;
    Scenario motion = Scenario::static_room;

    bool ready() const { return room.has_value() && experiment.has_value(); }
    bool has_motion() const { return room == 2; }
    void navigate(MenuMove move);
    void cycle_motion(int direction);
    bool activate(int item);
};

void draw_menu(SDL_Surface& dst, const Selection& selection);
std::size_t preview_pages(const Preview& preview);
void draw_preview(SDL_Surface& dst, unsigned id, const Preview& preview, std::size_t page);
std::optional<int> menu_hit(int width, int height, int x, int y);
}
