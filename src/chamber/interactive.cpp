#include "driver.hpp"
#include "overlay.hpp"
#include "menu.hpp"
#include "dre/core.hpp"
#include "dre/chamber/walking.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <future>
#include <memory>
#include <numbers>
#include <stdexcept>

namespace {
using namespace dre;
using namespace chamber;

void overlay(SDL_Surface& dst, const Scene& scene, const Reference& reference, const Work& work,
             Room room, Scenario scenario, Diagnostic diagnostic, const char* movement, double interval, double render_ms, bool has_experiment) {
    const auto foreground = SDL_MapRGB(dst.format,225,236,237);
    const auto background = SDL_MapRGB(dst.format,14,21,27);
    SDL_Rect panel{4,4,std::min(dst.w-4,312),76};
    if (panel.w <= 0) return;
    if (SDL_FillRect(&dst,&panel,background) != 0) throw std::runtime_error(SDL_GetError());
    char line[128];
    constexpr const char* views[]{"SHADED","DEPTH","WIREFRAME"};
    char room_name[32];
    if (room == Room::chamber) std::snprintf(room_name,sizeof(room_name),"TC-%03u",static_cast<unsigned>(scenario));
    else std::snprintf(room_name,sizeof(room_name),"%s",room == Room::street ? "STREET" : "FOREST");
    std::snprintf(line,sizeof(line),"CPU REFERENCE  %s  %s  %s",room_name,
                  views[static_cast<unsigned>(diagnostic)],movement);
    label(dst,8,8,line,foreground);
    std::snprintf(line,sizeof(line),"FPS %.1f  FRAME %.2f MS  CPU %.2f MS",
                  interval > 0 ? 1000/interval : 0,interval,render_ms);
    label(dst,8,20,line,foreground);
    std::snprintf(line,sizeof(line),"BOX %zu  SURF %zu  TRI %llu",
                  scene.boxes.size(),scene.tiles.size()+scene.surfaces.size(),static_cast<unsigned long long>(work.triangles_rasterized));
    label(dst,8,32,line,foreground);
    std::snprintf(line,sizeof(line),"TEST %llu  COVER %llu  Z %llu",
                  static_cast<unsigned long long>(work.samples_tested),
                  static_cast<unsigned long long>(work.samples_covered),
                  static_cast<unsigned long long>(work.depth_writes));
    label(dst,8,44,line,foreground);
    std::snprintf(line,sizeof(line),"MEM %.1f KIB  %uX%u",
                  (scene.payload_bytes()+reference.payload_bytes())/1024.0,reference.width(),reference.height());
    label(dst,8,56,line,foreground);
    label(dst,8,68,has_experiment ? "F1 CLIP / NOCLIP   G RESULTS" : "F1 CLIP / NOCLIP",foreground);
}

void look(Camera& camera, double x, double y) {
    camera.yaw = std::remainder(camera.yaw+x,2*std::numbers::pi);
    camera.pitch = std::clamp(camera.pitch+y,-1.55,1.55);
}

Vec3 keyboard(Camera& camera, double seconds, bool clipping) {
    const auto* key = SDL_GetKeyboardState(nullptr);
    const auto axis = [&](SDL_Scancode positive, SDL_Scancode negative) {
        return int(key[positive])-int(key[negative]);
    };
    look(camera,1.6*seconds*axis(SDL_SCANCODE_RIGHT,SDL_SCANCODE_LEFT),
         1.6*seconds*axis(SDL_SCANCODE_UP,SDL_SCANCODE_DOWN));
    const double sy = std::sin(camera.yaw), cy = std::cos(camera.yaw);
    const double sp = std::sin(camera.pitch), cp = std::cos(camera.pitch);
    const Vec3 forward = clipping ? Vec3{sy,0,cy} : Vec3{sy*cp,sp,cy*cp};
    const Vec3 right{cy,0,-sy};
    return forward*axis(SDL_SCANCODE_W,SDL_SCANCODE_S)
        + right*axis(SDL_SCANCODE_D,SDL_SCANCODE_A)
        + Vec3{0,clipping ? 0. : double(axis(SDL_SCANCODE_E,SDL_SCANCODE_Q)),0};
}

void run(const Options& options) {
    Reference reference(options.width,options.height);
    auto scenario = options.scenario;
    auto room = options.room;
    auto diagnostic = options.diagnostic;
    auto scene = make_room(room,scenario,options.objects,options.seed);
    SDL_SetHintWithPriority(SDL_HINT_FRAMEBUFFER_ACCELERATION,"0",SDL_HINT_OVERRIDE);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) throw std::runtime_error(SDL_GetError());
    struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } } sdl;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("DRE - The Throne Room",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                         std::max(320u,options.width),std::max(240u,options.height),0),SDL_DestroyWindow);
    if (!window) throw std::runtime_error(SDL_GetError());
    // SDL's preallocated surface API uses void*. Blitting only reads the owned ARGB buffer.
    std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> source(
        SDL_CreateRGBSurfaceWithFormatFrom(const_cast<std::uint32_t*>(reference.pixels().data()),
            options.width,options.height,32,options.width*4,SDL_PIXELFORMAT_ARGB8888),SDL_FreeSurface);
    if (!source) throw std::runtime_error(SDL_GetError());

    enum class Screen { menu, chamber, preview };
    auto screen = options.direct ? Screen::chamber : Screen::menu;
    Selection selection;
    selection.focus = static_cast<int>(scenario)-1;
    Preview preview;
    std::future<Preview> task;
    bool preview_pending = false;
    unsigned experiment = 0;
    bool running = true, free = true, clipping = true;
    std::optional<Walker> walker;
    if (options.direct && !options.smoke) SDL_SetRelativeMouseMode(SDL_TRUE);
    std::uint64_t tick = options.tick;
    Camera camera = room_state(room,scenario,tick).camera;
    auto prior = Clock::now();
    double average_ms = 0;
    const auto reset_walker = [&](const State& state) {
        walker = place_walker(scene,state,camera.position);
        if (!walker) {
            camera.position = room_state(room,scenario,0).camera.position;
            walker = place_walker(scene,state,camera.position);
        }
        if (!walker) throw std::runtime_error("room has no valid walking spawn");
        camera.position = walker->eyes();
    };
    if (options.direct) reset_walker(room_state(room,scenario,tick));
    const auto enter_chamber = [&](int index) {
        room = index == 0 ? Room::street : index == 1 ? Room::forest : Room::chamber;
        scenario = static_cast<Scenario>(index+1);
        scene = make_room(room,scenario,options.objects,options.seed);
        tick = options.tick;
        average_ms = 0;
        const auto state = room_state(room,scenario,tick);
        camera = state.camera;
        walker.reset();
        if (clipping) reset_walker(state);
        free = true;
        SDL_SetRelativeMouseMode(SDL_TRUE);
        screen = Screen::chamber;
    };
    const auto activate = [&] {
        const int focus = selection.focus;
        if (focus < 8) selection.room = focus;
        else if (focus < start_item) selection.experiment = focus-8;
        else if (selection.ready()) {
            experiment = static_cast<unsigned>(*selection.experiment+1);
            preview = {"RUNNING EXPERIMENT",{}};
            preview_pending = true;
            diagnostic = options.diagnostic;
            enter_chamber(*selection.room);
        }
    };
    while (running) {
        const auto now = Clock::now();
        const auto ms = std::chrono::duration<double,std::milli>(now-prior).count();
        const auto seconds = std::min(.1,ms/1000);
        prior = now;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) { running = false; break; }
            if (screen == Screen::menu && event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {
                int width, height;
                SDL_GetWindowSize(window.get(),&width,&height);
                if (const auto index = menu_hit(width,height,event.button.x,event.button.y)) {
                    selection.focus = *index;
                    activate();
                }
                continue;
            }
            if (screen == Screen::chamber && free && event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT)
                SDL_SetRelativeMouseMode(SDL_TRUE);
            if (screen == Screen::chamber && event.type == SDL_MOUSEMOTION && free &&
                (SDL_GetRelativeMouseMode() || (event.motion.state & SDL_BUTTON_LMASK)))
                look(camera,event.motion.xrel*.003,-event.motion.yrel*.003);
            if (event.type != SDL_KEYDOWN || event.key.repeat) continue;
            const auto key = event.key.keysym.sym;
            if (key == SDLK_ESCAPE) {
                if (screen == Screen::menu) { running = false; break; }
                screen = Screen::menu;
                preview_pending = false;
                experiment = 0;
                SDL_SetRelativeMouseMode(SDL_FALSE);
                continue;
            }
            if (screen == Screen::menu) {
                auto& focus = selection.focus;
                if (key == SDLK_TAB) {
                    if (focus < 8) focus += 8;
                    else if (focus < start_item) focus = start_item;
                    else focus = selection.room.value_or(0);
                } else if (focus == start_item && (key == SDLK_UP || key == SDLK_LEFT)) {
                    focus = selection.experiment.value_or(0)+8;
                } else if (focus < start_item) {
                    if (key == SDLK_UP && focus%8 > 0) --focus;
                    else if (key == SDLK_DOWN) focus = focus%8 == 7 ? start_item : focus+1;
                    else if (key == SDLK_LEFT && focus >= 8) focus -= 8;
                    else if (key == SDLK_RIGHT && focus < 8) focus += 8;
                }
                if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE) activate();
                continue;
            }
            if (key == SDLK_g && experiment) {
                screen = screen == Screen::preview ? Screen::chamber : Screen::preview;
                SDL_SetRelativeMouseMode(screen == Screen::chamber && free ? SDL_TRUE : SDL_FALSE);
                continue;
            }
            if (screen == Screen::preview) continue;
            if (key >= SDLK_1 && key <= SDLK_8) {
                enter_chamber(key-SDLK_1);
            } else if (key == SDLK_v) {
                diagnostic = static_cast<Diagnostic>((static_cast<unsigned>(diagnostic)+1)%3);
            } else if (key == SDLK_F1) {
                if (!free) camera = room_state(room,scenario,tick).camera;
                free = true;
                clipping = !clipping;
                walker.reset();
                if (clipping) reset_walker(room_state(room,scenario,tick));
                SDL_SetRelativeMouseMode(SDL_TRUE);
            } else if (key == SDLK_TAB) {
                free = !free;
                if (free) {
                    const auto state = room_state(room,scenario,tick);
                    camera = state.camera;
                    walker.reset();
                    if (clipping) reset_walker(state);
                }
                SDL_SetRelativeMouseMode(free ? SDL_TRUE : SDL_FALSE);
            } else if (key == SDLK_m) {
                const bool was_relative = SDL_GetRelativeMouseMode();
                if (SDL_SetRelativeMouseMode(was_relative ? SDL_FALSE : SDL_TRUE) == 0 && !free) {
                    free = true;
                    const auto state = room_state(room,scenario,tick);
                    camera = state.camera;
                    walker.reset();
                    if (clipping) reset_walker(state);
                }
            } else if (key == SDLK_r) {
                tick = options.tick;
                const auto state = room_state(room,scenario,tick);
                camera = state.camera;
                walker.reset();
                if (free && clipping) reset_walker(state);
            }
        }
        if (!running) break;
        auto* dst = SDL_GetWindowSurface(window.get());
        if (!dst) throw std::runtime_error(SDL_GetError());
        if (task.valid() && task.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            auto completed = task.get();
            if (experiment && !preview_pending) preview = std::move(completed);
        }
        if (preview_pending && !task.valid()) {
            task = std::async(std::launch::async,run_preview,experiment,options.seed);
            preview_pending = false;
        }
        if (screen != Screen::chamber) {
            if (screen == Screen::menu) draw_menu(*dst,selection);
            else draw_preview(*dst,experiment,preview);
            if (SDL_UpdateWindowSurface(window.get()) != 0) throw std::runtime_error(SDL_GetError());
            if (options.smoke) break;
            SDL_Delay(20);
            continue;
        }
        auto state = room_state(room,scenario,tick++);
        if (free) {
            const auto intent = keyboard(camera,seconds,clipping);
            if (clipping) {
                if (!walker || !walker_fits(scene,state,*walker) || walker->feet.y < -25) {
                    camera.position = room_state(room,scenario,0).camera.position;
                    reset_walker(state);
                }
                walk(scene,state,*walker,intent,seconds);
                camera.position = walker->eyes();
            } else {
                const auto length = std::sqrt(dot(intent,intent));
                if (length > 0) camera.position = camera.position + intent*(3*seconds/length);
            }
            state.camera = camera;
        }
        const auto start = Clock::now();
        const auto work = reference.render(scene,state,diagnostic);
        const auto render_ms = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        if (SDL_BlitScaled(source.get(),nullptr,dst,nullptr) != 0)
            throw std::runtime_error(SDL_GetError());
        if (average_ms == 0) average_ms = render_ms;
        else average_ms = .9*average_ms+.1*ms;
        overlay(*dst,scene,reference,work,room,scenario,diagnostic,free ? (clipping ? "CLIP" : "NOCLIP") : "SCRIPT",
                average_ms,render_ms,experiment != 0);
        if (SDL_UpdateWindowSurface(window.get()) != 0) throw std::runtime_error(SDL_GetError());
        if (options.smoke) break;
    }
}
}

int main(int argc, char** argv) {
    using namespace dre::chamber;
    try {
        const auto options = parse(argc,argv,true);
        if (options.help) help(true);
        else run(options);
    } catch (const std::exception& error) {
        std::cerr << "Chamber: " << error.what() << '\n';
        return 1;
    }
}
