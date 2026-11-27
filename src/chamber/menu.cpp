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

constexpr std::array chamber_names{"STATIC ROOM", "CUBE", "CAMERA", "MOVING LIGHT",
    "CAMERA AND CUBE", "CUBE AND LIGHT", "FULL DYNAMICS", "STRESS TEST"};
constexpr std::array experiment_names{"SCALAR MATH", "FLOAT VS FIXED", "MEMORY ACCESS", "BRANCHING",
    "SCALAR VS SSE2", "AOS VS SOA", "INCREMENTAL", "MEMOIZATION"};

struct Layout {
    int scale, x, y;

    Layout(int width, int height) : scale(std::max(1,std::min(width/320,height/240))),
        x(std::max(0,(width-320*scale)/2)), y(std::max(0,(height-240*scale)/2)) {}
    SDL_Rect rect(int left, int top, int w, int h) const {
        return {x+left*scale,y+top*scale,w*scale,h*scale};
    }
    SDL_Rect item(int index) const {
        return rect(8+156*(index/8),68+17*(index%8),148,15);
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

std::optional<int> menu_hit(int width, int height, int x, int y) {
    const Layout layout(width,height);
    const SDL_Point position{x,y};
    for (int i = 0; i < 16; ++i) {
        const auto item = layout.item(i);
        if (SDL_PointInRect(&position,&item)) return i;
    }
    return std::nullopt;
}

void draw_menu(SDL_Surface& dst, int selected) {
    Page page(dst);
    page.write(12,14,"DRE",page.accent);
    page.write(12,29,"SELECT AN EXPERIMENT",page.text);
    page.write(12,55,"THE THRONE ROOM",page.accent);
    page.write(168,55,"MICROSCOPE",page.accent);
    for (int i = 0; i < 16; ++i) {
        const bool chamber = i < 8;
        const auto row = i%8;
        const auto rect = page.layout.item(i);
        const bool active = selected == i;
        fill(dst,&rect,active ? SDL_MapRGB(dst.format,44,87,94) : SDL_MapRGB(dst.format,24,38,49));
        char text[40];
        std::snprintf(text,sizeof(text),"%s-%03d %s",chamber ? "TC" : "GEN",row+1,
                      chamber ? chamber_names[row] : experiment_names[row]);
        page.write(12+156*(i/8),72+17*row,text,page.text);
    }
    page.write(12,218,"ARROWS SELECT   ENTER OPEN   ESC QUIT",page.text);
}

Preview run_preview(unsigned id, std::uint32_t seed) {
    Preview preview;
    try {
        std::ostringstream csv;
        research::Microscope microscope(csv,{7,2,seed,0},
            [&](const research::Case& test, double control, double candidate) {
                char numbers[72];
                std::snprintf(numbers,sizeof(numbers),"%zu ITEMS   %.3f / %.3f US",
                              test.work,control/1000,candidate/1000);
                preview.rows.push_back(uppercase(test.scenario));
                preview.rows.emplace_back(numbers);
            });
        research::run(id,microscope);
        preview.status = preview.rows.empty() ? "IMPLEMENTATION UNAVAILABLE" : "VALIDATED   7 SAMPLES   2 WARMUP";
    } catch (const std::exception& error) {
        preview.status = "EXPERIMENT FAILED";
        preview.rows = {uppercase(error.what())};
    }
    return preview;
}

void draw_preview(SDL_Surface& dst, unsigned id, const Preview& preview) {
    Page page(dst);
    char title[48];
    std::snprintf(title,sizeof(title),"GEN-%03u  %s",id,experiment_names[id-1]);
    page.write(12,14,title,page.accent);
    page.write(12,31,preview.status,page.text);
    if (preview.rows.size() >= 2) page.write(12,51,"MEDIAN   CONTROL / CANDIDATE",page.accent);
    int y = 68;
    for (const auto& line : preview.rows) {
        page.write(12,y,line,page.text);
        y += 13;
    }
    page.write(12,218,"ESC MAIN MENU",page.accent);
}
}
