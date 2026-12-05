#pragma once

#include "dre/chamber/world_lab.hpp"
#include "dre/chamber/reference.hpp"
#include "dre/chamber/npcs.hpp"

#include <SDL.h>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dre::chamber {
struct Preview {
    std::string status;
    std::vector<std::string> rows;
};

Preview run_preview(unsigned id, std::uint32_t seed);
inline constexpr int passage_item = 10;
inline constexpr int room_count = passage_item+1;
inline constexpr int motion_item = room_count;
inline constexpr int experiment_first = motion_item+1;
inline constexpr int experiment_count = 58;
inline constexpr unsigned hd_experiment = 11;
inline constexpr unsigned fx_experiment = 12;
inline constexpr unsigned hyper_experiment = 38, passage_experiment = 39;
inline constexpr unsigned cmr_perf_first = 40, cmr_fixture_first = 45, geometry_experiment_first = 55;
inline constexpr int start_item = experiment_first+experiment_count;
inline constexpr int motion_previous = start_item+1;
inline constexpr int category_first = motion_previous+1;
inline constexpr int category_count = 7;

enum class MenuMove { tab, left, right, up, down };
Room menu_room(int index);
std::string_view menu_room_name(int index);
std::string_view menu_experiment_name(int index);

inline constexpr std::string_view shading_names[]{"FULL","ADAPTIVE","COARSE"};
inline constexpr std::string_view texture_names[]{"AUTHORED","STONE","FLAT"};
inline constexpr std::string_view shine_names[]{"OFF","GGX","LUT","GGX MUL","REFLECT","SATIN","BAND"};
inline constexpr std::string_view npc_detail_names[]{"LOW","MED","HIGH"};
static_assert(std::size(shine_names) == static_cast<unsigned>(ShineMode::count));

struct LiveSettings {
    Detail detail = Detail::double_density;
    NpcDetail npc_detail = NpcDetail::medium;
    ShadingOptions shading;
    bool paused = false, npcs = false;

    bool adjust(SDL_Keycode key, bool reverse, Room room);
    bool operator==(const LiveSettings&) const = default;
};

enum class LabPipeline { automatic, serial, layered, banded };
struct PerformanceSettings {
    LabPipeline pipeline = LabPipeline::automatic;
    unsigned scale = 100;
    LabRelief relief = LabRelief::high;
    bool reuse = false;
    bool adjust(SDL_Keycode key);
    bool operator==(const PerformanceSettings&) const = default;
};

struct Selection;

inline constexpr SDL_Keycode switch_lab_page = SDLK_TAB;
void draw_lab_view(SDL_Surface& dst, Diagnostic active, bool engine = false);
std::optional<Diagnostic> lab_view_hit(int width,int height,int x,int y, bool engine = false);
void draw_lab_graphics(SDL_Surface& dst, const LiveSettings& live, const PerformanceSettings& performance,
                       Diagnostic diagnostic, const Selection& destination, SDL_Keycode focus);
SDL_Keycode lab_graphics_hit(int width, int height, int x, int y);
SDL_Keycode move_graphics_focus(SDL_Keycode focus, MenuMove move);
bool lab_graphics_tab_hit(int width, int height, int x, int y);

struct Selection {
    int focus = 0;
    int category = 0;
    std::optional<int> room, experiment;
    Scenario motion = Scenario::static_room;
    LiveSettings settings;
    bool rate_set = false, texture_set = false, shine_set = false;

    LiveSettings launch_settings() const;
    void adjust_settings(SDL_Keycode key, bool reverse);
    void cycle_category(int direction);

    bool ready() const { return room && (*room == 0 || experiment); }
    bool has_motion() const { return room && *room >= 3 && *room != passage_item && !environment_id(menu_room(*room)); }
    std::string_view motion_name() const;
    void select_category(int index);
    void navigate(MenuMove move);
    void cycle_motion(int direction);
    bool activate(int item, bool experiment_optional = false);
};

void press_lab_button(Selection& selection, LabButton button);
void draw_menu(SDL_Surface& dst, const Selection& selection, bool lab_console = false);
std::size_t preview_pages(const Preview& preview);
void draw_preview(SDL_Surface& dst, unsigned id, const Preview& preview, std::size_t page);
std::optional<int> menu_hit(int width, int height, int x, int y, const Selection& selection);
}
