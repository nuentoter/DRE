#include "menu.hpp"
#include "overlay.hpp"
#include "microscope.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace dre::chamber {
namespace {

constexpr std::array rooms{Room::street,Room::forest,Room::chamber};
constexpr std::array room_names{"CROWDED STREET","APPLELIGHT FOREST","THE THRONE ROOM"};
constexpr std::array motion_names{"STATIC","CUBE ONLY","CAMERA ONLY","LIGHT ONLY","CAMERA AND CUBE",
    "CUBE AND LIGHT","FULL DYNAMICS","GEOMETRY STRESS"};
constexpr std::array experiment_names{"GEN-001 SCALAR MATH", "GEN-002 FLOAT VS FIXED",
    "GEN-003 MEMORY ACCESS", "GEN-004 BRANCHING", "GEN-005 SCALAR VS SSE2",
    "GEN-006 AOS VS SOA", "GEN-007 INCREMENTAL", "GEN-008 MEMOIZATION",
    "MEM-001 BACKDROP COPY", "GFX-001 TILE REPLAY"};
constexpr std::size_t preview_rows_per_page = 10;

struct Layout {
    int scale, x, y;

    Layout(int width, int height) : scale(std::max(1,std::min(width/320,height/240))),
        x(std::max(0,(width-320*scale)/2)), y(std::max(0,(height-240*scale)/2)) {}
    SDL_Rect rect(int left, int top, int w, int h) const {
        return {x+left*scale,y+top*scale,w*scale,h*scale};
    }
    SDL_Rect item(int index) const {
        if (index == start_item) return rect(233,202,79,22);
        if (index == motion_item) return rect(8,119,148,18);
        if (index == motion_previous) return rect(8,119,21,18);
        if (index < room_count) return rect(8,45+19*index,148,16);
        return rect(164,45+15*(index-experiment_first),148,13);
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

void Selection::cycle_motion(int direction) {
    if (has_motion()) {
        const int zero_based = static_cast<int>(motion)-1;
        motion = static_cast<Scenario>((zero_based+direction+8)%8+1);
    }
}

void Selection::navigate(MenuMove move) {
    const auto experiment_focus = experiment_first+experiment.value_or(0);
    if (move == MenuMove::tab) {
        if (focus < motion_item && has_motion()) focus = motion_item;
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
        else if ((focus > 0 && focus < motion_item) || focus > experiment_first) --focus;
    } else if (move == MenuMove::down) {
        if (focus == room_count-1) focus = has_motion() ? motion_item : start_item;
        else if (focus == motion_item) focus = start_item;
        else if (focus < start_item) ++focus;
    }
}

bool Selection::activate(int item) {
    if (item == motion_previous || item == motion_item) {
        if (has_motion()) {
            focus = motion_item;
            cycle_motion(item == motion_previous ? -1 : 1);
        }
    } else if (item >= 0 && item < start_item) {
        focus = item;
        if (item < room_count) room = item;
        else experiment = item-experiment_first;
    } else if (item == start_item) {
        focus = item;
        return ready();
    }
    return false;
}

std::optional<int> menu_hit(int width, int height, int x, int y) {
    const Layout layout(width,height);
    const SDL_Point position{x,y};
    const auto previous = layout.item(motion_previous);
    if (SDL_PointInRect(&position,&previous)) return motion_previous;
    for (int i = 0; i <= start_item; ++i) {
        const auto item = layout.item(i);
        if (SDL_PointInRect(&position,&item)) return i;
    }
    return std::nullopt;
}

void draw_menu(SDL_Surface& dst, const Selection& selection) {
    Page page(dst);
    const auto color = [&](int r, int g, int b) { return SDL_MapRGB(dst.format,r,g,b); };
    const auto banner = page.layout.rect(8,9,0,0);
    label(dst,banner.x,banner.y,"DRE LAB",page.text,page.layout.scale*2);
    page.write(118,14,"SET UP A SESSION",page.accent);
    page.write(12,33,"ROOM",page.accent);
    page.write(168,33,"MICROSCOPE EXPERIMENT",page.accent);

    const auto item = [&](int id, std::string_view text, bool chosen, bool enabled = true) {
        const auto rect = page.layout.item(id);
        const bool focused = selection.focus == id;
        fill(dst,&rect,chosen ? color(36,91,93) : enabled ? color(25,40,53) : color(44,49,55));
        if (focused && enabled) {
            const SDL_Rect mark{rect.x,rect.y,2*page.layout.scale,rect.h};
            fill(dst,&mark,page.accent);
        }
        const int dy = (rect.h/page.layout.scale-7)/2;
        label(dst,rect.x+5*page.layout.scale,rect.y+dy*page.layout.scale,text,
              enabled ? page.text : color(147,153,160),page.layout.scale);
    };
    for (int i = 0; i < room_count; ++i) item(i,room_names[i],selection.room == i);

    if (selection.has_motion()) {
        page.write(12,108,"THRONE ROOM MOTION",page.accent);
        const auto motion = static_cast<unsigned>(selection.motion)-1;
        item(motion_item,std::string("<  ")+motion_names[motion],false);
        page.write(144,124,">",page.accent);
        page.write(12,144,"TC-00"+std::to_string(motion+1),page.text);
    }

    for (int i = 0; i < experiment_count; ++i)
        item(experiment_first+i,experiment_names[i],selection.experiment == i);

    if (!selection.room) page.write(12,209,"SELECT A ROOM",page.text);
    else if (!selection.experiment) page.write(12,209,"SELECT AN EXPERIMENT",page.text);
    else page.write(12,209,"READY TO START",page.accent);
    item(start_item,"   START",selection.ready(),selection.ready());
    page.write(12,231,"TAB GROUP  ARROWS MOVE  ENTER SELECT",page.text);
}

Preview run_preview(unsigned id, std::uint32_t seed) {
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
    if (preview.rows.size() >= 2) page.write(12,51,"MEDIAN   CONTROL / CANDIDATE",page.accent);
    int y = 68;
    const auto start = page_index*preview_rows_per_page;
    for (auto i = start; i < std::min(start+preview_rows_per_page,preview.rows.size()); ++i) {
        page.write(12,y,preview.rows[i],page.text);
        y += 13;
    }
    const auto pages = preview_pages(preview);
    if (pages > 1)
        page.write(12,201,"LEFT RIGHT   PAGE "+std::to_string(page_index+1)+"/"+std::to_string(pages),page.text);
    page.write(12,218,"G BACK TO ROOM   ESC MAIN MENU",page.accent);
}
}
