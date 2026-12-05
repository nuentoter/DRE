#include "menu.hpp"
#include "geometry_lab.hpp"
#include "overlay.hpp"
#include "microscope.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <sstream>
#include <span>
#include <stdexcept>

namespace dre::chamber {
namespace {

constexpr std::array rooms{Room::world_lab,Room::street,Room::forest,Room::chamber,Room::throne,Room::labyrinth,
    Room::neon_district,Room::horizon,Room::chaos_chamber,Room::wilderness,Room::dimensional_passage};
constexpr std::array room_names{"WORLD LAB","CROWDED STREET","APPLELIGHT FOREST","THRONE ROOM V1","THE THRONE ROOM","THE LABYRINTH",
    "TC-04 THE NEON DISTRICT","TC-05 THE HORIZON","TC-06 THE CHAOS CHAMBER","TC-03 THE WILDERNESS","DIMENSIONAL PASSAGE"};
constexpr std::array motion_names{"STATIC","CUBE ONLY","CAMERA ONLY","LIGHT ONLY","CAMERA AND CUBE",
    "CUBE AND LIGHT","FULL DYNAMICS","GEOMETRY STRESS"};
constexpr std::array maze_motion_names{"CENTRAL CHAMBER","ROTORS ONLY","CORRIDOR ROUTE","GATE ONLY",
    "ROUTE AND ROTORS","GATE AND ROTORS","FULL DYNAMICS","GEOMETRY STRESS"};
constexpr std::array experiment_names{"GEN-001 SCALAR MATH", "GEN-002 FLOAT VS FIXED",
    "GEN-003 MEMORY ACCESS", "GEN-004 BRANCHING", "GEN-005 SCALAR VS SSE2",
    "GEN-006 AOS VS SOA", "GEN-007 INCREMENTAL", "GEN-008 MEMOIZATION",
    "MEM-001 BACKDROP COPY", "GFX-001 TILE REPLAY",
    "HD-001 ADAPTIVE SHADE", "FX-001 ROUGHNESS SHINE",
    "LAB-001 WORLD FIXTURE", "GFX-005 VIEW CACHE", "GFX-017 PACKED DEPTH",
    "GFX-019 ROW TIMING", "GFX-016 STONE RAYS", "GFX-011 TILE RESIDENCY",
    "GFX-002 OUTPUT DAMAGE",
    "GFX-003 PROJECTED DAMAGE",
    "GFX-004 REGION REDRAW",
    "GFX-006 SPATIAL INDEX",
    "GFX-007 VIEW ADMISSION",
    "GFX-008 STATIC BACKDROP",
    "GFX-009 LAZY BACKDROP",
    "GFX-010 SHARED BACKDROP",
    "GFX-012 COVERED SPANS",
    "GFX-013 ROW OCCLUSION",
    "GFX-014 BOX OCCLUSION",
    "GFX-015 CELL OCCLUSION",
    "GFX-018 ROUTE TAIL",
    "GFX-020 INCREMENTAL",
    "GFX-021 SPAN ADMISSION",
    "LAB-002 PIPELINES",
    "LAB-003 READOUT REPLAY",
    "LAB-004 PRESETS",
    "LAB-005 FLAT SHADING",
    "HYP-001 EXACT MESH",
    "HYP-SCENE-002 PASSAGE",
    "CMR-PERF-001 PHASE",
    "CMR-PERF-002 DETAIL",
    "CMR-PERF-003 GRAZING",
    "CMR-PERF-004 CONTACT",
    "CMR-PERF-005 TABLE",
    "K-001 COMPACT SPHERE",
    "K-002 HARMONIC CUBE",
    "K-003 THRONE CHAMBER",
    "K-004 INVARIANT HALL",
    "K-005 LIVING MATERIAL",
    "K-006 INFINITE CITY",
    "K-007 METRIC CHAMBER",
    "K-008 DIMENSIONAL LOD",
    "K-009 MATERIAL GALLERY",
    "K-010 RASTER CONTROL",
    "ALT-001 SPHERE ORCHARD",
    "ALT-002 TORUS REEF",
    "ALT-003 POLY NEBULA",
    "ALT-015 APOLLONIUS VAULT"};

struct Category {
    std::string_view tab, title;
    std::span<const int> experiments; // Stable one-based microscope IDs in display order.
};

constexpr int scene_ids[]{13, 55, 56, 57, 58, 34, 38, 39, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 36};
constexpr int kernel_ids[]{5,6,3,4,1,2};
constexpr int projection_ids[]{14, 22, 23, 40, 41, 42, 43, 44};
constexpr int depth_ids[]{16,15, 27, 28, 29, 30, 31, 32, 33};
constexpr int surface_ids[]{17,11,12, 37};
constexpr int reuse_ids[]{18,10,7,8, 20, 21, 24, 25, 26, 35};
constexpr int output_ids[]{19,9};
constexpr std::array<Category,category_count> categories{{
    {"SCENE","SCENE WORKLOAD",scene_ids},
    {"CPU","CPU DATA AND KERNELS",kernel_ids},
    {"VIEW","VIEW SUBMISSION",projection_ids},
    {"DEPTH","COVERAGE AND DEPTH",depth_ids},
    {"SHADE","SURFACE RESOLVE",surface_ids},
    {"REUSE","RETAINED STATE",reuse_ids},
    {"OUTPUT","FRAME DELIVERY",output_ids},
}};

constexpr int category_of(int id) {
    for (int i = 0; i < category_count; ++i)
        if (std::ranges::find(categories[i].experiments,id) != categories[i].experiments.end()) return i;
    return -1;
}

static_assert(experiment_names.size() == experiment_count);
static_assert(experiment_count-geometry_experiment_first+1 == geometry_engines.size());
static_assert([] {
    for (int id = 1; id <= experiment_count; ++id) {
        int matches = 0;
        for (const auto& category : categories)
            matches += std::ranges::count(category.experiments,id);
        if (matches != 1) return false;
    }
    return true;
}());


constexpr std::size_t preview_rows_per_page = 10;
constexpr std::size_t experiment_page_size = 6;

std::size_t experiment_page(const Selection& selection) {
    const auto ids = categories[selection.category].experiments;
    const auto item = std::ranges::find(ids,selection.focus-experiment_first+1);
    if (item != ids.end()) return (item-ids.begin())/experiment_page_size;
    const auto chosen = std::ranges::find(ids,selection.experiment.value_or(-1)+1);
    return chosen == ids.end() ? 0 : (chosen-ids.begin())/experiment_page_size;
}

std::span<const int> visible_experiments(const Selection& selection) {
    const auto rest = categories[selection.category].experiments.subspan(experiment_page(selection)*experiment_page_size);
    return rest.first(std::min(rest.size(),experiment_page_size));
}


struct Layout {
    int scale, x, y;

    Layout(int width, int height) : scale(std::max(1,std::min(width/320,height/240))),
        x(std::max(0,(width-320*scale)/2)), y(std::max(0,(height-240*scale)/2)) {}
    SDL_Rect rect(int left, int top, int w, int h) const {
        return {x+left*scale,y+top*scale,w*scale,h*scale};
    }
    SDL_Rect item(int index, int row = 0) const {
        if (index >= category_first) return rect(8+44*(index-category_first),31,42,12);
        if (index == start_item) return rect(233,202,79,22);
        if (index == motion_item) return rect(8,187,148,17);
        if (index == motion_previous) return rect(8,187,21,17);
        if (index < room_count) return rect(8,57+12*index,148,10);
        return rect(164,57+13*row,148,12);
    }
};

void fill(SDL_Surface& dst, const SDL_Rect* rect, Uint32 color) {
    if (SDL_FillRect(&dst,rect,color) != 0) throw std::runtime_error(SDL_GetError());
}

struct Page {
    SDL_Surface& dst;
    Layout layout;
    Uint32 text, accent;
    explicit Page(SDL_Surface& surface)
        : dst(surface), layout(dst.w,dst.h), text(SDL_MapRGB(dst.format,220,233,239)),
          accent(SDL_MapRGB(dst.format,124,233,222)) {
        fill(dst,nullptr,SDL_MapRGB(dst.format,14,21,29));
    }
    void write(int x, int y, std::string_view value, Uint32 color) {
        const auto rect = layout.rect(x,y,0,0);
        label(dst,rect.x,rect.y,value,color,layout.scale);
    }
};

std::string uppercase(std::string_view value) {
    std::string text(value);
    for (char& ch : text)
        ch = ch == '_' ? ' ' : static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return text;
}
}

Room menu_room(int index) { return rooms.at(index); }

std::string_view menu_room_name(int index) { return room_names.at(index); }
std::string_view menu_experiment_name(int index) { return experiment_names.at(index); }

std::string_view Selection::motion_name() const {
    if (!has_motion()) return "DEFAULT";
    const auto& names = menu_room(*room) == Room::labyrinth ? maze_motion_names : motion_names;
    return names.at(static_cast<unsigned>(motion)-1);
}

void press_lab_button(Selection& selection, LabButton button) {
    const auto direction = static_cast<unsigned>(button)%2 == 0 ? -1 : 1;
    switch (button) {
        case LabButton::graphics:
        case LabButton::cmr: break;
        case LabButton::room_previous:
        case LabButton::room_next: {
            constexpr int destinations = room_count-1;
            const auto current = selection.room.value_or(direction > 0 ? destinations : 1)-1;
            selection.activate(1+(current+direction+destinations)%destinations);
            break;
        }
        case LabButton::scenario_previous:
        case LabButton::scenario_next:
            selection.cycle_motion(direction);
            break;
        case LabButton::experiment_previous:
        case LabButton::experiment_next: {
            const auto current = selection.experiment.value_or(direction > 0 ? experiment_count-1 : 0);
            selection.activate(experiment_first+(current+direction+experiment_count)%experiment_count);
            break;
        }
    }
}

void Selection::cycle_motion(int direction) {
    if (has_motion()) {
        const int zero_based = static_cast<int>(motion)-1;
        motion = static_cast<Scenario>((zero_based+direction+8)%8+1);
    }
}

bool PerformanceSettings::adjust(SDL_Keycode key) {
    switch (key) {
        case SDLK_p: pipeline = static_cast<LabPipeline>((static_cast<unsigned>(pipeline)+1)%4); break;
        case SDLK_u: scale = scale == 100 ? 75 : scale == 75 ? 50 : 100; break;
        case SDLK_y: reuse = !reuse; break;
        case SDLK_k:
            relief = relief == LabRelief::high ? LabRelief::medium :
                relief == LabRelief::medium ? LabRelief::low : LabRelief::high;
            break;
        default: return false;
    }
    return true;
}

namespace {
struct GraphicsControl { SDL_Keycode key; const char* title; const char* hint; };
constexpr GraphicsControl graphics_controls[]{
    {SDLK_F2,"NPCS","F2"}, {SDLK_F10,"DIAGNOSTIC VIEW","F10"},
    {SDLK_F3,"NPC DETAIL","F3"}, {SDLK_u,"RENDER SCALE","U"},
    {SDLK_F4,"DESTINATION MESH","F4"}, {SDLK_p,"RENDER PIPELINE","P"},
    {SDLK_F5,"SHADING RATE","F5"}, {SDLK_y,"EXACT FRAME REUSE","Y"},
    {SDLK_F6,"TEXTURE","F6"}, {SDLK_F7,"SHINE","F7"},
    {SDLK_F8,"SIMULATION TICK","F8"}, {SDLK_k,"LAB STONE RELIEF","K"},
};
SDL_Rect graphics_row(const Layout& layout, std::size_t index) {
    return layout.rect(index%2 == 0 ? 8 : 164, 61+25*static_cast<int>(index/2), 148, 21);
}
SDL_Rect graphics_tab(const Layout& layout) { return layout.rect(226,9,86,16); }
SDL_Rect view_button(int width, int height, unsigned index) {
    return {width-292+48*int(index),height-22,46,18};
}
}

std::optional<Diagnostic> lab_view_hit(int width,int height,int x,int y, bool engine) {
    const SDL_Point point{x,y};
    const auto count = engine ? lab_view_names.size() : lab_scene_view_count;
    for (unsigned i=0;i<count;++i) {
        const auto key=view_button(width,height,i);
        if (SDL_PointInRect(&point,&key)) return static_cast<Diagnostic>(i);
    }
    return {};
}

void draw_lab_view(SDL_Surface& dst, Diagnostic active, bool engine) {
    const auto count = engine ? lab_view_names.size() : lab_scene_view_count;
    const auto panel = SDL_MapRGB(dst.format,14,21,27);
    const auto inactive = SDL_MapRGB(dst.format,41,57,69);
    const auto selected = SDL_MapRGB(dst.format,126,222,214);
    const auto ink = SDL_MapRGB(dst.format,239,244,246);
    SDL_Rect backing{dst.w-298,dst.h-35,298,35};
    SDL_FillRect(&dst,&backing,panel);
    label(dst,backing.x+5,backing.y+3,"F10 VIEW   M MOUSE",ink);
    for (unsigned i=0;i<count;++i) {
        const auto key = view_button(dst.w,dst.h,i);
        const bool current = i==static_cast<unsigned>(active);
        SDL_FillRect(&dst,&key,current ? selected : inactive);
        label(dst,key.x+2,key.y+5,lab_view_names[i],current ? panel : ink);
    }
}

bool lab_graphics_tab_hit(int width, int height, int x, int y) {
    const auto rect = graphics_tab(Layout(width,height));
    const SDL_Point at{x,y};
    return SDL_PointInRect(&at,&rect);
}

SDL_Keycode lab_graphics_hit(int width, int height, int x, int y) {
    const Layout layout(width,height);
    const SDL_Point at{x,y};
    const auto hyper = layout.rect(156,9,66,16);
    if (SDL_PointInRect(&at,&hyper)) return SDLK_h;
    const auto cmr = layout.rect(164,44,148,14);
    if (SDL_PointInRect(&at,&cmr)) return SDLK_c;
    if (lab_graphics_tab_hit(width,height,x,y)) return switch_lab_page;
    for (std::size_t i = 0; i < std::size(graphics_controls); ++i) {
        const auto rect = graphics_row(layout,i);
        if (SDL_PointInRect(&at,&rect)) return graphics_controls[i].key;
    }
    return SDLK_UNKNOWN;
}

SDL_Keycode move_graphics_focus(SDL_Keycode focus, MenuMove move) {
    constexpr auto count = static_cast<int>(std::size(graphics_controls));
    const auto selected = std::ranges::find(graphics_controls,focus,&GraphicsControl::key);
    const int index = selected == std::end(graphics_controls) ? 0 : selected-std::begin(graphics_controls);
    const int next = index+(move == MenuMove::up ? -2 : move == MenuMove::down ? 2 :
        move == MenuMove::left ? -(index%2) : 1-index%2);
    return next >= 0 && next < count ? graphics_controls[next].key : graphics_controls[index].key;
}

void draw_lab_graphics(SDL_Surface& dst, const LiveSettings& live, const PerformanceSettings& performance,
                       Diagnostic diagnostic, const Selection& destination, SDL_Keycode focus) {
    Page page(dst);
    const auto panel = SDL_MapRGB(dst.format,25,40,53);
    const auto selected = SDL_MapRGB(dst.format,36,91,93);
    const auto banner = page.layout.rect(8,9,0,0);
    label(dst,banner.x,banner.y,"LAB GRAPHICS",page.text,page.layout.scale*2);
    const auto tab = graphics_tab(page.layout);
    fill(dst,&tab,panel);
    page.write(234,14,"DESTINATION",page.text);
    const auto hyper = page.layout.rect(156,9,66,16);
    fill(dst,&hyper,selected);
    page.write(160,14,"H HYPER",page.text);
    page.write(12,33,"SCENE AND MATERIALS",page.accent);
    page.write(168,33,"DISPLAY AND PERFORMANCE",page.accent);
    const auto cmr = page.layout.rect(164,44,148,14);
    fill(dst,&cmr,selected);
    page.write(168,47,"C CMR BACKEND",page.text);

    const auto& views = lab_view_names;
    constexpr std::string_view pipelines[]{"AUTO / RETAIN","SERIAL FULL REDRAW","LAYERED FULL REDRAW","PARALLEL ROW BANDS"};
    const auto mesh = destination.room && environment_id(menu_room(*destination.room))
        ? std::to_string(static_cast<unsigned>(destination.settings.detail))+"X" : "SELECT TC-03 TO TC-06";
    const std::string values[]{
        live.npcs ? "ON" : "OFF", std::string(views[static_cast<unsigned>(diagnostic)]),
        std::string(npc_detail_names[static_cast<unsigned>(live.npc_detail)]), std::to_string(performance.scale)+"%",
        mesh, std::string(pipelines[static_cast<unsigned>(performance.pipeline)]),
        std::string(live.shading.texture==TextureMode::flat ? "N/A FOR FLAT TEXTURE" :
                    shading_names[static_cast<unsigned>(live.shading.rate)]), performance.reuse ? "ON / WHEN UNCHANGED" : "OFF",
        std::string(texture_names[static_cast<unsigned>(live.shading.texture)]),
        std::string(shine_names[static_cast<unsigned>(live.shading.shine)]), live.paused ? "HELD" : "LIVE",
        performance.relief == LabRelief::high ? "HIGH" : performance.relief == LabRelief::medium ? "MEDIUM" : "LOW",
    };
    static_assert(std::size(values) == std::size(graphics_controls));
    for (std::size_t i = 0; i < std::size(graphics_controls); ++i) {
        const auto rect = graphics_row(page.layout,i);
        const auto& control = graphics_controls[i];
        fill(dst,&rect,focus == control.key ? selected : panel);
        label(dst,rect.x+4*page.layout.scale,rect.y+2*page.layout.scale,control.title,page.text,page.layout.scale);
        label(dst,rect.x+(144-6*std::string_view(control.hint).size())*page.layout.scale,
              rect.y+2*page.layout.scale,control.hint,page.text,page.layout.scale);
        label(dst,rect.x+4*page.layout.scale,rect.y+12*page.layout.scale,values[i],page.accent,page.layout.scale);
    }
    page.write(12,217,"CLICK OR ARROWS AND ENTER TO CHANGE",page.text);
    page.write(12,230,"TAB DESTINATION   ESC BACK TO LAB",page.accent);
}

bool LiveSettings::adjust(SDL_Keycode key, bool reverse, Room room) {
    switch (key) {
        case SDLK_F2: npcs = !npcs; break;
        case SDLK_F3: npc_detail = next_npc_detail(npc_detail); break;
        case SDLK_F4:
            if (!environment_id(room)) return false;
            detail = next_detail(detail);
            break;
        case SDLK_F5: shading.rate = static_cast<ShadingRate>((static_cast<unsigned>(shading.rate)+1)%3); break;
        case SDLK_F6: shading.texture = static_cast<TextureMode>((static_cast<unsigned>(shading.texture)+1)%3); break;
        case SDLK_F7: {
            constexpr auto modes = static_cast<unsigned>(ShineMode::count);
            const auto step = reverse ? modes-1 : 1;
            shading.shine = static_cast<ShineMode>((static_cast<unsigned>(shading.shine)+step)%modes);
            break;
        }
        case SDLK_F8: paused = !paused; break;
        default: return false;
    }
    return true;
}

LiveSettings Selection::launch_settings() const {
    auto result = settings;
    if (experiment == hd_experiment-1 && room != 0) {
        if (!rate_set) result.shading.rate = ShadingRate::adaptive;
        if (!texture_set) result.shading.texture = TextureMode::stone;
    }
    if (experiment == fx_experiment-1 && room != 0 && !shine_set)
        result.shading.shine = ShineMode::scalar;
    return result;
}

void Selection::adjust_settings(SDL_Keycode key, bool reverse) {
    auto updated = launch_settings();
    if (!updated.adjust(key,reverse,menu_room(room.value_or(0)))) return;
    if (key == SDLK_F5) rate_set = true;
    if (key == SDLK_F6) texture_set = true;
    if (key == SDLK_F7) shine_set = true;
    if (!rate_set) updated.shading.rate = settings.shading.rate;
    if (!texture_set) updated.shading.texture = settings.shading.texture;
    if (!shine_set) updated.shading.shine = settings.shading.shine;
    settings = updated;
}

void Selection::cycle_category(int direction) {
    select_category((category+direction+category_count)%category_count);
}

void Selection::select_category(int index) {
    category = index;
    const auto ids = categories.at(category).experiments;
    const int current = experiment.value_or(-1)+1;
    focus = experiment_first+(category_of(current) == category ? current : ids.front())-1;
}

void Selection::navigate(MenuMove move) {
    const auto ids = categories[category].experiments;
    const int current = experiment.value_or(-1)+1;
    const int experiment_focus = experiment_first+(category_of(current) == category ? current : ids.front())-1;
    if (focus >= experiment_first && focus < start_item &&
        (move == MenuMove::up || move == MenuMove::down)) {
        const auto row = std::ranges::find(ids,focus-experiment_first+1)-ids.begin();
        if (move == MenuMove::up && row > 0) focus = experiment_first+ids[row-1]-1;
        if (move == MenuMove::down)
            focus = row+1 < std::ssize(ids) ? experiment_first+ids[row+1]-1 : start_item;
        return;
    }
    if (move == MenuMove::tab) {
        if (focus < motion_item && room == 0) focus = start_item;
        else if (focus < motion_item && has_motion()) focus = motion_item;
        else if (focus <= motion_item) focus = experiment_focus;
        else if (focus < start_item) focus = start_item;
        else focus = room.value_or(0);
        return;
    }
    if (focus == motion_item && (move == MenuMove::left || move == MenuMove::right)) {
        cycle_motion(move == MenuMove::left ? -1 : 1);
        return;
    }
    if (move == MenuMove::left && focus >= experiment_first) {
        focus = room.value_or(0);
    } else if (move == MenuMove::right && focus < experiment_first) {
        focus = experiment_focus;
    } else if (move == MenuMove::up) {
        if (focus == start_item) focus = experiment_focus;
        else if (focus == motion_item) focus = room_count-1;
        else if (focus > 0 && focus < motion_item) --focus;
    } else if (move == MenuMove::down) {
        if (focus == room_count-1) focus = has_motion() ? motion_item : start_item;
        else if (focus == motion_item) focus = start_item;
        else if (focus < start_item) ++focus;
    }
}

bool Selection::activate(int item, bool experiment_optional) {
    if (item >= category_first && item < category_first+category_count) {
        select_category(item-category_first);
    } else if (item == motion_previous || item == motion_item) {
        if (has_motion()) {
            focus = motion_item;
            cycle_motion(item == motion_previous ? -1 : 1);
        }
    } else if (item >= 0 && item < start_item) {
        focus = item;
        if (item < room_count) room = item;
        else {
            experiment = item-experiment_first;
            category = category_of(*experiment+1);
        }
    } else if (item == start_item) {
        focus = item;
        return experiment_optional ? room.has_value() : ready();
    }
    return false;
}

std::optional<int> menu_hit(int width, int height, int x, int y, const Selection& selection) {
    const Layout layout(width,height);
    const SDL_Point position{x,y};
    const auto previous = layout.item(motion_previous);
    if (SDL_PointInRect(&position,&previous)) return motion_previous;
    for (int i = category_first; i < category_first+category_count; ++i) {
        const auto item = layout.item(i);
        if (SDL_PointInRect(&position,&item)) return i;
    }
    const auto ids = visible_experiments(selection);
    for (int row = 0; row < std::ssize(ids); ++row) {
        const int id = experiment_first+ids[row]-1;
        const auto item = layout.item(id,row);
        if (SDL_PointInRect(&position,&item)) return id;
    }
    for (int i = 0; i <= motion_item; ++i) {
        const auto item = layout.item(i);
        if (SDL_PointInRect(&position,&item)) return i;
    }
    const auto start = layout.item(start_item);
    if (SDL_PointInRect(&position,&start)) return start_item;
    return std::nullopt;
}

void draw_menu(SDL_Surface& dst, const Selection& selection, bool lab_console) {
    Page page(dst);
    const auto color = [&](int r, int g, int b) { return SDL_MapRGB(dst.format,r,g,b); };
    const auto banner = page.layout.rect(8,9,0,0);
    label(dst,banner.x,banner.y,lab_console ? "DESTINATION" : "DRE WORLD LAB",page.text,page.layout.scale*2);
    if (lab_console) {
        const auto tab = graphics_tab(page.layout);
        fill(dst,&tab,color(25,40,53));
        page.write(244,14,"GRAPHICS",page.text);
    }
    page.write(8,24,"RESEARCH  F11 PREV  F12 NEXT",page.text);
    page.write(12,47,"ROOM  0-9  -",page.accent);
    page.write(168,47,categories[selection.category].title,page.accent);
    const auto count = categories[selection.category].experiments.size();
    if (count > experiment_page_size)
        page.write(168,224,std::to_string(experiment_page(selection)+1)+"/"+
            std::to_string((count+experiment_page_size-1)/experiment_page_size)+"  SCROLL",page.accent);

    const auto item = [&](int id, std::string_view text, bool chosen, bool enabled = true, int row = 0) {
        const auto rect = page.layout.item(id,row);
        const bool focused = selection.focus == id;
        fill(dst,&rect,chosen ? color(36,91,93) : enabled ? color(25,40,53) : color(44,49,55));
        if (focused && enabled) {
            const SDL_Rect mark{rect.x,rect.y,2*page.layout.scale,rect.h};
            fill(dst,&mark,page.accent);
        }
        const int dy = (rect.h/page.layout.scale-7)/2;
        label(dst,rect.x+(id >= category_first ? 2 : 5)*page.layout.scale,rect.y+dy*page.layout.scale,text,
              enabled ? page.text : color(147,153,160),page.layout.scale);
    };
    for (int i = 0; i < category_count; ++i)
        item(category_first+i,categories[i].tab,selection.category == i);
    for (int i = 0; i < room_count; ++i) {
        std::string_view name = room_names[i];
        if (name.starts_with("TC-")) name.remove_prefix(6);
        item(i,(i == passage_item ? "-" : std::to_string(i))+" "+std::string(name),selection.room == i,!lab_console || i != 0);
    }

    if (selection.has_motion()) {
        item(motion_item,"<  "+std::string(selection.motion_name()),false);
        page.write(144,192,">",page.accent);
    }

    const auto ids = visible_experiments(selection);
    for (int row = 0; row < std::ssize(ids); ++row) {
        const int index = ids[row]-1;
        item(experiment_first+index,experiment_names[index],selection.experiment == index,true,row);
    }
    const auto live = selection.launch_settings();
    page.write(168,139,"LIVE SETTINGS",page.accent);
    page.write(168,149,std::string("F2 NPC ")+(live.npcs ? "ON" : "OFF")+" F3 LOD "+
        std::string(npc_detail_names[static_cast<unsigned>(live.npc_detail)]),page.text);
    const auto detail = selection.room && environment_id(menu_room(*selection.room))
        ? std::to_string(static_cast<unsigned>(live.detail))+"X" : "--";
    page.write(168,159,"F4 "+detail+" F5 SHADE "+
        std::string(shading_names[static_cast<unsigned>(live.shading.rate)]),page.text);
    page.write(168,169,"F6 "+std::string(texture_names[static_cast<unsigned>(live.shading.texture)])+"  F7 "+
        std::string(shine_names[static_cast<unsigned>(live.shading.shine)]),page.text);
    page.write(168,179,live.paused ? "F8 TICK HELD" : "F8 TICK LIVE",page.text);

    if (selection.experiment)
        page.write(168,192,menu_experiment_name(*selection.experiment),page.accent);

    const bool can_start = selection.room.has_value();
    if (!selection.room) page.write(12,211,"SELECT A ROOM",page.text);
    else if (!can_start) page.write(12,211,"SELECT AN EXPERIMENT",page.text);
    else if (lab_console) page.write(12,211,"FAR WALL OPEN",page.accent);
    else if (selection.experiment && selection.room != 0) page.write(12,211,"BKSP CLEAR EXPERIMENT",page.accent);
    else page.write(12,211,"READY TO EXPLORE",page.accent);
    if (lab_console) {
        page.write(12,231,"TAB GRAPHICS   ESC BACK TO LAB",page.accent);
    } else {
        item(start_item,"   PLAY",can_start,can_start);
        page.write(12,231,"TAB GROUP  ARROWS MOVE  ENTER SELECT",page.text);
    }
}

Preview run_preview(unsigned id, std::uint32_t seed) {
    if (id == hd_experiment)
        return {"LIVE RENDER EXPERIMENT",{"F5 CYCLES FULL / ADAPTIVE / COARSE","F6 SELECTS AUTHORED / STONE / FLAT",
            "SHARED BLOCKS ARE SHOWN IN THE HUD","F8 HOLDS THE SCRIPTED TICK","COMPARE FPS AND CPU MS IN THE ROOM"}};
    if (id == fx_experiment)
        return {"LIVE RENDER EXPERIMENT",{"F7 CYCLES SEVEN PER-FACE SHINE MODES",
            "OFF / GGX / LUT / GGX MUL", "REFLECT / SATIN / BAND",
            "F8 HOLDS THE SCRIPTED TICK","COMPARE FPS AND CPU MS IN THE ROOM"}};
    constexpr std::array<std::array<std::string_view,3>,experiment_count-fx_experiment> notes{{
        {"LAB-001: FIXED AND MOVING WORLD LAB", "640X480 MOVING P95: 17.91-18.11 MS", "1366X768 MOVING P95: 54.92 MS"},
        {"GFX-005: REUSE STATIC PROJECTION", "STATIC VIEW AND GEOMETRY KEY THE CACHE", "COMPARE AGAINST REGIONAL REDRAW"},
        {"GFX-017: SSE2 RECIPROCAL DEPTH", "LABYRINTH MEDIAN FELL 5.3-5.9 PERCENT", "COLOR AND DEPTH HASHES MATCHED"},
        {"GFX-019: SLOW TICKS VISITED MORE ROWS", "BOTH SPAN SETUP AND DRAW COST ROSE", "INSTRUMENTATION ADDS TIMING OVERHEAD"},
        {"GFX-016: SHARE CAMERA RAY TERMS", "ROUTE MEDIAN FELL 12.7-16.0 PERCENT", "PAIRED P95 RESULTS WERE MIXED"},
        {"GFX-011: BYPASS OVERSIZE TILE REQUESTS", "3.4-3.8X FASTER REVISITS AT 24 SLOTS", "RESULT APPLIES TO THE MEASURED TRACE"},
        {"GFX-002: EXACT IMAGE DAMAGE ORACLE", "COUNTS CHANGED PIXELS AND COPY COST", "PRESENTATION COST IS A SEPARATE STAGE"},
        {"CHECK PROJECTED INVALIDATION AGAINST IMAGE DAMAGE", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"RENDER DIRTY REGIONS AND CHECK FULL REDRAW", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"QUERY ORDERED PROJECTED TRIANGLES BY REGION", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"ADMIT THE INDEX ONLY WHEN ITS SETUP CAN PAY OFF", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"RESTORE STATIC COLOR DEPTH AND ORDER", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"FILL AND RETAIN STATIC BACKDROP TILES ON DEMAND", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"SHARE STATIC PROJECTION ACROSS COLD TILES", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"DRAW COVERED SPANS AND DEFER STONE RESOLVE", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"USE CONSERVATIVE PER-ROW DEPTH FLOORS", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"QUERY BOX COVERAGE AGAINST EXISTING DEPTH", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"TEST FLOOR CELLS AGAINST WRITTEN DEPTH", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"COMPARE REPEATABLE ROUTE BUDGET HITS AND MISSES", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"STEP EXACT SPAN BOUNDS WITH A QUOTIENT AND REMAINDER", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"STEP BOUNDS ON TRIANGLES VISITING AT LEAST 16 ROWS", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"COMPARE SERIAL LAYERS ROW BANDS AND RETENTION", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"RETAIN THE BACKDROP ACROSS CONSOLE EDITS", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"COMPARE FIVE RENDER SETTINGS PRESETS", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"RETEST PRESETS AND CANONICALIZE FLAT SHADING", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"OPEN THE 4D CHAMBER AND COMPARE EXACT MESH REUSE", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"SHIFT W IN THE DIMENSIONAL PASSAGE", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"FOLD UNIFORM PHASE AND COMPARE LOCAL TRAVERSAL", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"COMPARE ADAPTIVE DETAIL WITH THE FULL FIELD", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"RETRY SILHOUETTE CONTACTS WITH A BOUNDED BUDGET", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"AUDIT SIGNED CROSSINGS AND REFINE CONTACTS", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"SHARE COMPACT PERIODIC PHASE SAMPLES", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR COMPACT SPHERE AND CONTINUOUS PHASE", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR HARMONIC DISPLACEMENT AND SHARP BASE", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR ROOM WITH AN INDEPENDENTLY ROTATING CUBE", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR CORRIDOR WITH REPEATABLE BAYS", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR COUPLED MATERIAL AND GEOMETRIC PHASE", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR FINITE WINDOW OF REPEATED CITY CELLS", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR STRAIGHT AND CURVED RAY COMPARISON", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR DETAIL AT INCREASING DEPTH", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR PROCEDURAL MATERIAL PHASE GALLERY", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"CMR SCENE WITH A MATCHED RASTER CONTROL", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"ANALYTIC RAY INTERSECTIONS WITH A WORLD OF SPHERES", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"SPHERE TRACE THE UNION OF FOUR ORIENTED TORI", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"INTEGRATE COMPACT POLYNOMIAL DENSITY OVER RAY CHORDS", "SELECT ON THE PORTAL WALL", "G OR F9 FOR RESULTS IN THE REFERENCE ROOM"},
        {"TRACE CURVED CELL BOUNDARIES FROM WEIGHTED POINTS", "SELECT ON THE PORTAL WALL", "C COMPARES THE SAMPLED CONTROL"},
    }};
    if (id == geometry_experiment_first+static_cast<unsigned>(GeometryEngine::cell_vault))
        return {"LIVE GEOMETRY ENGINE",{"TRACE CURVED BOUNDARIES FROM WEIGHTED POINTS",
            "WALK THROUGH THE PORTAL WALL","C COMPARES THE SAMPLED CONTROL",
            "F10 CYCLES VIEWS   ESC RETURNS TO THE LAB"}};
    if (id >= geometry_experiment_first && id <= experiment_count)
        return {"LIVE GEOMETRY ENGINE",{std::string(notes[id-fx_experiment-1][0]),
            "WALK THROUGH THE PORTAL WALL","F10 OR V CYCLES RENDER VIEWS","ESC RETURNS TO THE LAB"}};
    if (id > fx_experiment && id <= experiment_count) {
        Preview recorded{"RECORDED RESEARCH   CORE I5 M 520",{}};
        for (const auto row : notes[id-fx_experiment-1]) recorded.rows.emplace_back(row);
        return recorded;
    }
    Preview preview;
    try {
        std::ostringstream csv;
        research::Microscope microscope(csv,{7,2,seed,id == 10 ? 16u : 0u},
            [&](const research::Case& test, double control, double candidate) {
                char numbers[72];
                std::snprintf(numbers,sizeof(numbers),"%zu ITEMS   %.3f / %.3f US",
                              test.work,control/1000,candidate/1000);
                preview.rows.push_back(uppercase(test.scenario));
                preview.rows.emplace_back(numbers);
            });
        if (id == 9) research::run_backdrop_copy(microscope);
        else if (id == 10) research::run_tile_replay(microscope);
        else research::run(id,microscope);
        preview.status = preview.rows.empty() ? "IMPLEMENTATION UNAVAILABLE" : "VALIDATED   7 SAMPLES   2 WARMUP";
    } catch (const std::exception& error) {
        preview.status = "EXPERIMENT FAILED";
        preview.rows = {uppercase(error.what())};
    }
    return preview;
}

std::size_t preview_pages(const Preview& preview) {
    return std::max<std::size_t>(1,(preview.rows.size()+preview_rows_per_page-1)/preview_rows_per_page);
}

void draw_preview(SDL_Surface& dst, unsigned id, const Preview& preview, std::size_t page_index) {
    Page page(dst);
    page.write(12,14,experiment_names.at(id-1),page.accent);
    page.write(12,31,preview.status,page.text);
    if (id < hd_experiment && preview.rows.size() >= 2) page.write(12,51,"MEDIAN   CONTROL / CANDIDATE",page.accent);
    int y = 68;
    const auto start = page_index*preview_rows_per_page;
    for (auto i = start; i < std::min(start+preview_rows_per_page,preview.rows.size()); ++i) {
        page.write(12,y,preview.rows[i],page.text);
        y += 13;
    }
    const auto pages = preview_pages(preview);
    if (pages > 1)
        page.write(12,201,"LEFT RIGHT   PAGE "+std::to_string(page_index+1)+"/"+std::to_string(pages),page.text);
    page.write(12,218,"F9 BACK TO ROOM   ESC MAIN MENU",page.accent);
}
}
