#include "driver.hpp"
#include "cmr_lab.hpp"
#include "geometry_lab.hpp"
#include "overlay.hpp"
#include "menu.hpp"
#include "dre/core.hpp"
#include "dre/chamber/walking.hpp"
#include "dre/chamber/npcs.hpp"
#include "dre/hyper/chamber.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <future>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <tuple>

namespace {
using namespace dre;
using namespace chamber;

unsigned cmr_portal_fixture(unsigned id) {
    constexpr unsigned performance_fixtures[]{5,7,1,1,5};
    return id >= cmr_fixture_first ? id-cmr_fixture_first : performance_fixtures[id-cmr_perf_first];
}

SDL_Rect hyper_control_rect(unsigned index,int height) {
    const unsigned columns = height >= 340 ? 1 : 2;
    return {8+148*int(index%columns),128+16*int(index/columns),144,14};
}

void overlay(SDL_Surface& dst, const Scene& scene, const Reference& reference, const Work& work,
             Room room, Scenario scenario, Detail detail, Diagnostic diagnostic, const char* movement,
             double interval, double render_ms, bool has_experiment, ShadingOptions shading, bool paused,
             bool npcs, NpcDetail npc_detail, std::size_t actors, std::size_t npc_boxes,
             const PerformanceSettings& performance, bool reused, std::size_t cache_bytes, bool hyper_chamber) {
    const auto foreground = SDL_MapRGB(dst.format,225,236,237);
    const auto background = SDL_MapRGB(dst.format,14,21,27);
    SDL_Rect panel{4,4,std::min(dst.w-4,312),environment_id(room) || room == Room::world_lab ? 136 : 124};
    if (panel.w <= 0) return;
    if (SDL_FillRect(&dst,&panel,background) != 0) throw std::runtime_error(SDL_GetError());
    char line[128];
    char room_name[32];
    if (hyper_chamber) std::snprintf(room_name,sizeof(room_name),"HYPERGEOMETRY");
    else if (room == Room::chamber) std::snprintf(room_name,sizeof(room_name),"TC-%03u",static_cast<unsigned>(scenario));
    else if (const auto id = environment_id(room)) std::snprintf(room_name,sizeof(room_name),"TC-%02u",id);
    else if (room == Room::throne) std::snprintf(room_name,sizeof(room_name),"THRONE V2");
    else if (room == Room::labyrinth) std::snprintf(room_name,sizeof(room_name),"LABYRINTH");
    else if (room == Room::world_lab) std::snprintf(room_name,sizeof(room_name),"WORLD LAB");
    else std::snprintf(room_name,sizeof(room_name),"%s",room == Room::street ? "STREET" : "FOREST");
    std::snprintf(line,sizeof(line),"CPU  %s  F10 %s  %s",room_name,
                  lab_view_names[static_cast<unsigned>(diagnostic)].data(),movement);
    label(dst,8,8,line,foreground);
    std::snprintf(line,sizeof(line),"FPS %.1f  FRAME %.2f MS  CPU %.2f MS",
                  interval > 0 ? 1000/interval : 0,interval,render_ms);
    label(dst,8,20,line,foreground);
    std::snprintf(line,sizeof(line),"BOX %zu  SURF %zu  TRI %llu",
                  scene.boxes.size()+npc_boxes,scene.tiles.size()+scene.surfaces.size(),static_cast<unsigned long long>(work.triangles_rasterized));
    label(dst,8,32,line,foreground);
    std::snprintf(line,sizeof(line),"TEST %llu  COVER %llu  Z %llu",
                  static_cast<unsigned long long>(work.samples_tested),
                  static_cast<unsigned long long>(work.samples_covered),
                  static_cast<unsigned long long>(work.depth_writes));
    label(dst,8,44,line,foreground);
    std::snprintf(line,sizeof(line),"MEM %.1f KIB  %uX%u",
                  (scene.payload_bytes()+reference.payload_bytes()+cache_bytes)/1024.0,reference.width(),reference.height());
    label(dst,8,56,line,foreground);
    if (environment_id(room)) {
        std::snprintf(line,sizeof(line),"F4 DETAIL %uX  %zu SOURCE TRI",
                      static_cast<unsigned>(detail),scene.source_triangles());
        label(dst,8,68,line,foreground);
        label(dst,8,80,has_experiment ? "F1 CLIP / NOCLIP   F9 RESULTS" : "F1 CLIP / NOCLIP",foreground);
    } else if (room == Room::labyrinth)
        label(dst,8,68,has_experiment ? "O GATE   F1 CLIP / NOCLIP   F9 RESULTS" : "O GATE   F1 CLIP / NOCLIP",foreground);
    else label(dst,8,68,has_experiment ? "F1 CLIP / NOCLIP   F9 RESULTS" : "F1 CLIP / NOCLIP",foreground);
    const int settings_y = environment_id(room) ? 92 : 80;
    std::snprintf(line,sizeof(line),"F5 %s  F6 %s  F7 %s",
                  shading.texture==TextureMode::flat ? "N/A" : shading_names[static_cast<unsigned>(shading.rate)].data(),
                  texture_names[static_cast<unsigned>(shading.texture)].data(),
                  shine_names[static_cast<unsigned>(shading.shine)].data());
    label(dst,8,settings_y,line,foreground);
    std::snprintf(line,sizeof(line),"F8 %s  SHARED BLOCKS %llu",paused ? "HELD" : "LIVE",
                  static_cast<unsigned long long>(work.shared_material_blocks));
    label(dst,8,settings_y+12,line,foreground);
    std::snprintf(line,sizeof(line),"F2 NPC %s  F3 %s  %zu NPC / %zu TRI",
                  npcs ? "ON" : "OFF",npc_detail_names[static_cast<unsigned>(npc_detail)].data(),actors,12*npc_boxes);
    label(dst,8,settings_y+24,line,foreground);
    constexpr const char* pipelines[]{"AUTO","SERIAL","LAYERED","BANDS"};
    std::snprintf(line,sizeof(line),"U SCALE %u%%  Y %s  P %s",
        performance.scale,reused ? "REUSED" : performance.reuse ? "ARMED" : "OFF",
        pipelines[static_cast<unsigned>(performance.pipeline)]);
    label(dst,8,settings_y+36,line,foreground);
    if (room == Room::world_lab && !hyper_chamber) {
        std::snprintf(line,sizeof(line),"K RELIEF %u X %u",static_cast<unsigned>(performance.relief),
                      static_cast<unsigned>(performance.relief));
        label(dst,8,settings_y+48,line,foreground);
    }
}

void lab_overlay(SDL_Surface& dst, const Camera& camera, TextureMode texture) {
    const auto light = SDL_MapRGB(dst.format,236,231,206);
    const auto panel_color = SDL_MapRGB(dst.format,28,28,38);
    SDL_Rect panel{4,dst.h-20,std::min(dst.w-8,312),16};
    if (SDL_FillRect(&dst,&panel,panel_color) != 0) throw std::runtime_error(SDL_GetError());

    if (const auto hit = aim_lab_graphic(camera)) {
        const auto& control = lab_graphic_controls()[static_cast<unsigned>(hit->control)];
        const auto hint = hit->control == LabGraphic::four_d ? std::string("OPEN HYPERGEOMETRY CHAMBER") :
            hit->control==LabGraphic::shading && texture==TextureMode::flat ?
            "SAVE RATE FOR TEXTURED MATERIALS" :
            "SET "+std::string(control.name)+" TO "+std::string(control.values[hit->step]);
        label(dst,8,panel.y+4,hint,light);
    } else if (const auto preset = aim_lab_preset(camera)) {
        label(dst,8,panel.y+4,"CLICK  "+std::string(lab_presets()[*preset].name),light);
    } else if (const auto button = aim_lab_button(camera)) {
        constexpr std::string_view action[]{"ROOM PREVIOUS","ROOM NEXT","SCENARIO PREVIOUS",
            "SCENARIO NEXT","EXPERIMENT PREVIOUS","EXPERIMENT NEXT","SETUP MENU","OPEN CMR"};
        label(dst,8,panel.y+4,"CLICK  "+std::string(action[static_cast<unsigned>(*button)])+"   E CONSOLE",light);
    } else {
        label(dst,8,panel.y+4,"GRAPHICS LEFT   PRESETS RIGHT   C CMR",light);
    }
    const SDL_Rect reticle[]{ {dst.w/2-3,dst.h/2,7,1}, {dst.w/2,dst.h/2-3,1,7} };
    if (SDL_FillRects(&dst,reticle,2,light) != 0) throw std::runtime_error(SDL_GetError());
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
    std::unique_ptr<Reference> renderer;
    StaticBackdrop lab_backdrop(0,BackdropPolicy::full_frame);
    std::uint64_t scene_revision = 0, backdrop_revision = 0;
    auto scenario = options.scenario;
    auto room = options.room;
    LiveSettings live;
    CmrLab cmr_lab(std::max(320u,options.width),std::max(240u,options.height));
    PerformanceSettings performance;
    live.detail = options.detail;
    auto& [detail,npc_detail,shading,paused,npcs] = live;
    NpcCast cast(room,options.seed,options.maze);
    auto diagnostic = options.diagnostic;
    std::size_t display_start = 0;
    LabSelections displayed{};
    std::optional<LabGraphicSteps> displayed_graphics;
    std::optional<LabGraphic> dragging_graphic;
    std::optional<Diagnostic> portal_view;
    const auto target_scene = [&](Room target, Scenario motion, Detail density) {
        if (target == Room::dimensional_passage) return hyper::make_passage(hyper::passage_entry_w);
        return make_room(target,motion,options.objects,options.seed,options.maze,density);
    };
    const auto create_scene = [&] {
        return room == Room::world_lab ? make_world_lab(false,&display_start,performance.relief,true)
            : target_scene(room,scenario,detail);
    };
    auto scene = create_scene();
    SDL_SetHintWithPriority(SDL_HINT_FRAMEBUFFER_ACCELERATION,"0",SDL_HINT_OVERRIDE);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) throw std::runtime_error(SDL_GetError());
    struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } } sdl;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("DRE World Laboratory",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                         std::max(320u,options.width),std::max(240u,options.height),0),SDL_DestroyWindow);
    if (!window) throw std::runtime_error(SDL_GetError());
    std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> source(nullptr,SDL_FreeSurface);
    const auto resize_renderer = [&] {
        const unsigned width = (options.width*performance.scale+99)/100;
        const unsigned height = (options.height*performance.scale+99)/100;
        auto next = std::make_unique<Reference>(width,height);
        // The SDL surface borrows pixels owned by the renderer.
        auto* surface = SDL_CreateRGBSurfaceWithFormatFrom(const_cast<std::uint32_t*>(next->pixels().data()),
            width,height,32,width*4,SDL_PIXELFORMAT_ARGB8888);
        if (!surface) throw std::runtime_error(SDL_GetError());
        source.reset(surface);
        renderer = std::move(next);
        lab_backdrop.invalidate();
    };
    resize_renderer();

    struct FrameKey {
        State state;
        std::uint64_t tick, scene_revision;
        LiveSettings live;
        PerformanceSettings performance;
        Diagnostic diagnostic;
        bool operator==(const FrameKey&) const = default;
    };
    std::optional<FrameKey> held_frame;
    std::size_t rendered_npc_boxes = 0;
    enum class Screen { menu, chamber, preview, console, graphics };
    SDL_Keycode graphics_focus = SDLK_F2;
    auto screen = options.direct ? Screen::chamber : Screen::menu;
    Selection selection, destination;
    selection.settings.detail = destination.settings.detail = options.detail;
    destination.focus = 1;
    if (options.portal_experiment > experiment_count) throw std::invalid_argument("unknown portal experiment");
    if (options.portal_experiment)
        destination.activate(experiment_first+static_cast<int>(options.portal_experiment)-1);
    bool portal_open = false;
    std::optional<std::tuple<int,Scenario,Detail,unsigned>> wall_key;
    std::optional<GeometryEngine> geometry_engine;
    Camera engine_camera = geometry_camera;
    Diagnostic engine_view = Diagnostic::shaded;
    ReefTraversal reef_traversal = ReefTraversal::full;
    CellTraversal cell_traversal = CellTraversal::analytic;
    std::optional<std::tuple<GeometryEngine, Camera, Diagnostic, ReefTraversal, CellTraversal>> engine_frame;
    GeometryWork engine_work;
    double engine_render_ms = 0;
    std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> engine_surface(nullptr,SDL_FreeSurface);
    std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> view_surface(nullptr,SDL_FreeSurface);
    std::optional<Scene> wall_scene;
    State wall_arrival;
    bool in_passage = false;
    bool passage_blocked = false;
    double passage_w = hyper::passage_entry_w;
    Scene passage_sweep;
    bool in_hyper = false, hyper_controls = false, hyper_animate = false, hyper_retain = true;
    unsigned hyper_plane = 3;
    hyper::Settings hyper_settings;
    hyper::Cache hyper_cache;
    std::uint64_t hyper_tick = 0;
    double hyper_speed = 1, hyper_phase = 0;
    selection.motion = scenario;
    if (options.direct) {
        for (int i = 0; i < room_count; ++i)
            if (menu_room(i) == room) selection.room = i;
    }
    Preview preview;
    std::size_t preview_page = 0;
    std::future<Preview> task;
    unsigned task_experiment = 0;
    bool preview_pending = false;
    unsigned experiment = 0;
    bool running = true, free = true, clipping = true;
    std::optional<Walker> walker;
    std::optional<double> gate_override;
    const auto state_at = [&](std::uint64_t at) {
        if (in_hyper) return hyper::chamber_state();
        auto state = room_state(room,scenario,at,options.maze);
        if (free && gate_override) state.lift_fraction = *gate_override;
        return state;
    };
    if (options.direct && !options.smoke) SDL_SetRelativeMouseMode(SDL_TRUE);
    std::uint64_t tick = options.tick;
    double lab_tick_fraction = 0;
    Camera camera = state_at(tick).camera;
    auto prior = Clock::now();
    double average_ms = 0;
    const auto reset_walker = [&](const State& state) {
        walker = place_walker(scene,state,camera.position);
        if (!walker) {
            camera.position = state_at(0).camera.position;
            walker = place_walker(scene,state,camera.position);
        }
        if (!walker) throw std::runtime_error("room has no valid walking spawn");
        camera.position = walker->eyes();
    };
    if (options.direct) reset_walker(state_at(tick));
    const auto enter_chamber = [&](int index, std::optional<Camera> arrival = std::nullopt) {
        selection.room = index;
        room = menu_room(index);
        in_hyper = in_passage = room == Room::dimensional_passage;
        hyper_controls = passage_blocked = false;
        if (in_passage) passage_w = hyper::passage_entry_w;
        cast = NpcCast(room,options.seed,options.maze);
        scenario = selection.has_motion() ? selection.motion : Scenario::static_room;
        scene = arrival && wall_scene ? std::move(*wall_scene) : create_scene();
        held_frame.reset();
        dragging_graphic.reset();
        lab_backdrop.invalidate();
        ++scene_revision;
        displayed = {};
        displayed_graphics.reset();
        portal_open = false;
        wall_key.reset();
        wall_scene.reset();
        tick = options.tick;
        lab_tick_fraction = 0;
        average_ms = 0;
        gate_override.reset();
        free = true;
        const auto state = state_at(tick);
        camera = arrival.value_or(state.camera);
        walker.reset();
        if (clipping) reset_walker(state);
        SDL_SetRelativeMouseMode(SDL_TRUE);
        screen = Screen::chamber;
    };
    const auto launch = [&](const Selection& chosen, std::optional<Camera> arrival = std::nullopt) {
        selection = chosen;
        if (!arrival && selection.experiment &&
            (*selection.room == 0 || *selection.experiment+1 >= int(hyper_experiment))) {
            destination = selection;
            if (destination.room == 0) destination.room.reset();
            selection.room = 0;
        }
        const bool starting_hub = *selection.room == 0;
        experiment = starting_hub || !selection.experiment ? 0 : static_cast<unsigned>(*selection.experiment+1);
        preview = {"RUNNING EXPERIMENT",{}};
        preview_page = 0;
        preview_pending = experiment != 0;
        diagnostic = arrival ? portal_view.value_or(options.diagnostic) : options.diagnostic;
        live = selection.launch_settings();
        enter_chamber(*selection.room,arrival);
    };
    const auto enter_geometry = [&](GeometryEngine engine) {
        geometry_engine = engine;
        engine_view = portal_view.value_or(options.diagnostic);
        engine_camera = geometry_camera;
        engine_frame.reset();
        SDL_SetRelativeMouseMode(SDL_TRUE);
    };
    const auto activate = [&](int item) {
        if (screen == Screen::console) {
            if (item != 0 && item != start_item) destination.activate(item);
        } else if (selection.activate(item,true)) {
            launch(selection);
        }
    };
    const auto close_console = [&] {
        screen = Screen::chamber;
        SDL_SetRelativeMouseMode(SDL_TRUE);
    };
    const auto open_graphics = [&] {
        screen = Screen::graphics;
        SDL_SetRelativeMouseMode(SDL_FALSE);
    };
    const auto graphic_steps = [&]() -> LabGraphicSteps {
        return {
            live.npcs,static_cast<unsigned>(live.npc_detail),
            destination.room && environment_id(menu_room(*destination.room))
                ? static_cast<unsigned>(destination.settings.detail)-2 : 3,
            shading.texture==TextureMode::flat ? 3u : static_cast<unsigned>(shading.rate),
            static_cast<unsigned>(shading.texture),
            static_cast<unsigned>(shading.shine),static_cast<unsigned>(diagnostic),
            performance.scale == 100 ? 0u : performance.scale == 75 ? 1u : 2u,
            static_cast<unsigned>(performance.pipeline),performance.reuse,
            performance.relief == LabRelief::high ? 0u : performance.relief == LabRelief::medium ? 1u : 2u,
            paused,in_hyper,
        };
    };
    const auto update_portal_graphic = [&](LabGraphic control) {
        if (room != Room::world_lab || in_hyper) return;
        switch (control) {
            case LabGraphic::npcs: destination.settings.npcs = npcs; break;
            case LabGraphic::npc_detail: destination.settings.npc_detail = npc_detail; break;
            case LabGraphic::shading:
                destination.settings.shading.rate = shading.rate;
                destination.rate_set = true;
                break;
            case LabGraphic::texture:
                destination.settings.shading.texture = shading.texture;
                destination.texture_set = true;
                break;
            case LabGraphic::shine:
                destination.settings.shading.shine = shading.shine;
                destination.shine_set = true;
                break;
            case LabGraphic::tick: destination.settings.paused = paused; break;
            case LabGraphic::view: portal_view = diagnostic; break;
            default: break;
        }
    };
    const auto rebuild_relief = [&] {
        scene = make_world_lab(portal_open,&display_start,performance.relief,true);
        // The view through the far wall is scene geometry. Keep it before the
        // mutable readout so a control change replaces only the console suffix.
        if (wall_key) {
            scene.surfaces.resize(display_start);
            const auto id = std::get<3>(*wall_key);
            const auto name = id ? menu_experiment_name(id-1) : menu_room_name(std::get<0>(*wall_key));
            if (wall_scene) append_lab_destination(scene,*wall_scene,wall_arrival);
            if (id >= cmr_perf_first) {
                constexpr unsigned width = 38, height = 20;
                std::array<std::uint32_t,width*height> preview_pixels{};
                if (id >= geometry_experiment_first)
                    render_geometry(static_cast<GeometryEngine>(id-geometry_experiment_first),Diagnostic::shaded,
                                    geometry_camera,width,height,preview_pixels);
                else {
                    cmr::Settings settings;
                    settings.scene = cmr_portal_fixture(id);
                    settings.threads = 1;
                    cmr::Renderer preview_renderer;
                    preview_renderer.render(preview_pixels,width,height,cmr::camera(settings.scene),settings,0);
                }
                append_lab_portal_display(scene,name,preview_pixels,width,height);
            } else append_lab_portal_display(scene,name);
            display_start = scene.surfaces.size();
        }
        displayed_graphics.reset();
        lab_backdrop.invalidate();
        ++scene_revision;
        ++backdrop_revision;
    };
    constexpr const char* planes[]{"XY","XZ","YZ","XW","YW","ZW"};
    constexpr SDL_Keycode hyper_keys[]{SDLK_j,SDLK_i,SDLK_LEFTBRACKET,SDLK_o,SDLK_COMMA,SDLK_l,
        SDLK_a,SDLK_n,SDLK_c,SDLK_EQUALS,SDLK_d,SDLK_BACKSPACE};
    const auto change_passage_w = [&](int direction) {
        const double next = std::clamp(passage_w+.1*direction,-hyper::passage_w_limit,hyper::passage_w_limit);
        if (next == passage_w) return;
        if (clipping && walker) {
            hyper::update_passage_sweep(passage_sweep,passage_w,next);
            if (!walker_fits(passage_sweep,hyper::chamber_state(),*walker)) {
                passage_blocked = true;
                return;
            }
        }
        hyper::update_passage(scene,next);
        passage_w = next;
        passage_blocked = false;
        ++scene_revision;
        held_frame.reset();
    };
    const auto hyper_control = [&](SDL_Keycode key, int direction) {
        if (in_passage) {
            if (key == SDLK_LEFTBRACKET || key == SDLK_RIGHTBRACKET) {
                change_passage_w(direction);
                return true;
            }
            return false;
        }
        switch (key) {
            case SDLK_j: hyper_settings.kind = static_cast<hyper::Kind>((int(hyper_settings.kind)+3+direction)%3); break;
            case SDLK_i: hyper_settings.view = static_cast<hyper::View>((int(hyper_settings.view)+3+direction)%3); break;
            case SDLK_LEFTBRACKET:
            case SDLK_RIGHTBRACKET:
                hyper_settings.w = std::clamp(hyper_settings.w+.1*direction,-3.,3.);
                break;
            case SDLK_o: hyper_plane = (hyper_plane+6+direction)%6; break;
            case SDLK_COMMA:
            case SDLK_PERIOD:
                hyper_settings.angles[hyper_plane] = std::remainder(
                    hyper_settings.angles[hyper_plane]+direction*.12,2*std::numbers::pi);
                break;
            case SDLK_l: hyper_settings.eye = std::clamp(hyper_settings.eye+.25*direction,2.,10.); break;
            case SDLK_a: hyper_animate = !hyper_animate; break;
            case SDLK_n: ++hyper_tick; break;
            case SDLK_c: hyper_retain = !hyper_retain; hyper_cache.invalidate(); break;
            case SDLK_EQUALS: hyper_settings.radius = std::clamp(hyper_settings.radius+.1*direction,.2,1.5); break;
            case SDLK_t: hyper_settings.rings = std::clamp(int(hyper_settings.rings)+2*direction,4,32); break;
            case SDLK_d: hyper_speed = std::clamp(hyper_speed+.25*direction,.25,4.); break;
            case SDLK_BACKSPACE: hyper_settings = {}; hyper_tick = 0; hyper_phase = 0; hyper_animate = false;
                hyper_cache.invalidate(); break;
            default: return false;
        }
        held_frame.reset();
        return true;
    };
    const auto toggle_four_d = [&] {
        if (in_hyper) {
            enter_chamber(0);
            return;
        }
        if (room != Room::world_lab) return;
        in_hyper = true;
        hyper_controls = true;
        in_passage = false;
        scene = hyper::make_chamber();
        camera = hyper::chamber_state().camera;
        free = true;
        if (clipping) reset_walker(hyper::chamber_state());
        held_frame.reset();
        ++scene_revision;
        average_ms = 0;
        screen = Screen::chamber;
        SDL_SetRelativeMouseMode(SDL_FALSE);
    };
    const auto apply_graphic = [&](LabGraphicHit hit) {
        if (hit.control == LabGraphic::four_d) {
            toggle_four_d();
            return;
        }
        const auto step = hit.step;
        const auto current = graphic_steps()[static_cast<unsigned>(hit.control)];
        if (hit.control == LabGraphic::mesh && current == 3) return;
        const bool changed = current != step;
        if (changed) {
            switch (hit.control) {
                case LabGraphic::npcs: npcs = step != 0; break;
                case LabGraphic::npc_detail: npc_detail = static_cast<NpcDetail>(step); break;
                case LabGraphic::mesh: destination.settings.detail = static_cast<Detail>(step+2); break;
                case LabGraphic::shading: shading.rate = static_cast<ShadingRate>(step); break;
                case LabGraphic::texture: shading.texture = static_cast<TextureMode>(step); break;
                case LabGraphic::shine: shading.shine = static_cast<ShineMode>(step); break;
                case LabGraphic::view: diagnostic = static_cast<Diagnostic>(step); break;
                case LabGraphic::scale:
                    performance.scale = step == 0 ? 100 : step == 1 ? 75 : 50;
                    resize_renderer();
                    break;
                case LabGraphic::pipeline:
                    performance.pipeline = static_cast<LabPipeline>(step);
                    lab_backdrop.invalidate();
                    break;
                case LabGraphic::reuse: performance.reuse = step != 0; break;
                case LabGraphic::relief:
                    performance.relief = step == 0 ? LabRelief::high : step == 1 ? LabRelief::medium : LabRelief::low;
                    rebuild_relief();
                    break;
                case LabGraphic::tick: paused = step != 0; break;
                case LabGraphic::four_d:
                case LabGraphic::count: return;
            }
            if (hit.control!=LabGraphic::shading || shading.texture!=TextureMode::flat) {
                held_frame.reset();
                average_ms = 0;
            }
        }
        update_portal_graphic(hit.control);
    };
    const auto change_graphics = [&](SDL_Keycode key, bool reverse) {
        if (key == SDLK_F10 || key == SDLK_v)
            diagnostic = static_cast<Diagnostic>((static_cast<unsigned>(diagnostic)+
                (reverse ? lab_scene_view_count-1 : 1))%lab_scene_view_count);
        else if (key == SDLK_F4 && screen == Screen::graphics)
            destination.adjust_settings(key,reverse);
        else if (live.adjust(key,reverse,room)) {
            if (key == SDLK_F4) {
                scene = create_scene();
                ++scene_revision;
            }
        } else if (performance.adjust(key)) {
            if (key == SDLK_u) resize_renderer();
            if (key == SDLK_p) lab_backdrop.invalidate();
            if (key == SDLK_k && room == Room::world_lab && !in_hyper) rebuild_relief();
        } else return;
        switch (key) {
            case SDLK_F2: update_portal_graphic(LabGraphic::npcs); break;
            case SDLK_F3: update_portal_graphic(LabGraphic::npc_detail); break;
            case SDLK_F5: update_portal_graphic(LabGraphic::shading); break;
            case SDLK_F6: update_portal_graphic(LabGraphic::texture); break;
            case SDLK_F7: update_portal_graphic(LabGraphic::shine); break;
            case SDLK_F8: update_portal_graphic(LabGraphic::tick); break;
            case SDLK_F10:
            case SDLK_v: update_portal_graphic(LabGraphic::view); break;
        }
        if (key!=SDLK_F5 || shading.texture!=TextureMode::flat) {
            held_frame.reset();
            average_ms = 0;
        }
    };
    const auto open_cmr = [&](std::optional<unsigned> fixture = {}) {
        held_frame.reset();
        cmr_lab.enter(fixture);
        screen = Screen::chamber;
    };
    if (options.cmr) open_cmr();
    const auto portal_destination = [&]() -> std::optional<int> {
        const unsigned id = destination.experiment ? *destination.experiment+1 : 0;
        if (id == passage_experiment || id == hyper_experiment) return passage_item;
        if (destination.room) return destination.room;
        if (id) return 5; // The Labyrinth is the default reference workload.
        return {};
    };
    const auto cross_portal = [&] {
        const auto id = std::get<3>(*wall_key);
        if (id >= cmr_perf_first) {
            // Return to the console end of the lab when the modal backend closes.
            camera = state_at(tick).camera;
            walker.reset();
            if (clipping) reset_walker(state_at(tick));
        }
        if (id >= geometry_experiment_first) {
            enter_geometry(static_cast<GeometryEngine>(id-geometry_experiment_first));
        } else if (id >= cmr_perf_first) {
            open_cmr(cmr_portal_fixture(id));
        } else if (id == hyper_experiment) {
            toggle_four_d();
        } else {
            Selection chosen = destination;
            chosen.room = std::get<0>(*wall_key);
            launch(chosen,cross_lab_wall(camera,wall_arrival.camera));
        }
    };
    const auto make_surface = [](unsigned width, unsigned height) {
        auto* surface = SDL_CreateRGBSurfaceWithFormat(0,width,height,32,SDL_PIXELFORMAT_ARGB8888);
        if (!surface) throw std::runtime_error(SDL_GetError());
        return surface;
    };
    const auto surface_pixels = [](SDL_Surface& surface) {
        if (surface.pitch != surface.w*4 || SDL_MUSTLOCK(&surface))
            throw std::runtime_error("unexpected software surface layout");
        return std::span(static_cast<std::uint32_t*>(surface.pixels),std::size_t(surface.w)*surface.h);
    };
    while (running) {
        const auto now = Clock::now();
        const auto ms = std::chrono::duration<double,std::milli>(now-prior).count();
        const auto seconds = std::min(.1,ms/1000);
        prior = now;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) { running = false; break; }
            if (geometry_engine) {
                if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                    const auto key = event.key.keysym.sym;
                    if (key == SDLK_ESCAPE || key == SDLK_0) {
                        geometry_engine.reset();
                        SDL_SetRelativeMouseMode(SDL_TRUE);
                    } else if (key == SDLK_F10 || key == SDLK_v) {
                        const auto count = lab_view_names.size();
                        const auto direction = event.key.keysym.mod & KMOD_SHIFT ? count-1 : 1;
                        engine_view = static_cast<Diagnostic>((static_cast<unsigned>(engine_view)+direction)%count);
                    } else if (key >= SDLK_1 && key < SDLK_1+static_cast<int>(geometry_engines.size())) {
                        const auto view = engine_view;
                        enter_geometry(static_cast<GeometryEngine>(key-SDLK_1));
                        engine_view = view;
                    } else if (key == SDLK_c && *geometry_engine == GeometryEngine::cell_vault) {
                        cell_traversal = cell_traversal == CellTraversal::sampled
                            ? CellTraversal::analytic : CellTraversal::sampled;
                    } else if (key == SDLK_b && *geometry_engine == GeometryEngine::cell_vault) {
                        cell_traversal = cell_traversal == CellTraversal::bounded
                            ? CellTraversal::analytic : CellTraversal::bounded;
                    } else if (key == SDLK_m) {
                        SDL_SetRelativeMouseMode(SDL_GetRelativeMouseMode() ? SDL_FALSE : SDL_TRUE);
                    } else if (key == SDLK_b && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::bounded
                            ? ReefTraversal::full : ReefTraversal::bounded;
                    } else if (key == SDLK_j && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::quartic
                            ? ReefTraversal::full : ReefTraversal::quartic;
                    } else if (key == SDLK_g && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::hybrid
                            ? ReefTraversal::full : ReefTraversal::hybrid;
                    } else if (key == SDLK_i && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::guarded
                            ? ReefTraversal::full : ReefTraversal::guarded;
                    } else if (key == SDLK_k && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::bounded_guard
                            ? ReefTraversal::full : ReefTraversal::bounded_guard;
                    } else if (key == SDLK_l && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::adaptive_guard
                            ? ReefTraversal::full : ReefTraversal::adaptive_guard;
                    } else if (key == SDLK_n && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::squared_guard
                            ? ReefTraversal::full : ReefTraversal::squared_guard;
                    } else if (key == SDLK_t && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::polynomial_guard
                            ? ReefTraversal::full : ReefTraversal::polynomial_guard;
                    } else if (key == SDLK_u && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::interval_guard
                            ? ReefTraversal::full : ReefTraversal::interval_guard;
                    } else if (key == SDLK_o && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::adaptive_interval
                            ? ReefTraversal::full : ReefTraversal::adaptive_interval;
                    } else if (key == SDLK_y && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::annular_guard
                            ? ReefTraversal::full : ReefTraversal::annular_guard;
                    } else if (key == SDLK_p && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::adaptive_annular
                            ? ReefTraversal::full : ReefTraversal::adaptive_annular;
                    } else if (key == SDLK_h && *geometry_engine == GeometryEngine::torus_reef) {
                        reef_traversal = reef_traversal == ReefTraversal::banded_guard
                            ? ReefTraversal::full : ReefTraversal::banded_guard;
                    } else if (key == SDLK_r) {
                        engine_camera = geometry_camera;
                    }
                } else if (event.type == SDL_MOUSEMOTION && SDL_GetRelativeMouseMode()) {
                    look(engine_camera,event.motion.xrel*.003,-event.motion.yrel*.003);
                } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                    int width,height;
                    SDL_GetWindowSize(window.get(),&width,&height);
                    if (const auto view = lab_view_hit(width,height,event.button.x,event.button.y,true)) engine_view = *view;
                }
                continue;
            }
            if (cmr_lab.active()) {
                if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                    const auto key=event.key.keysym.sym;
                    if (key==SDLK_c || key==SDLK_ESCAPE) cmr_lab.leave();
                    else cmr_lab.key(key,event.key.keysym.mod & KMOD_SHIFT ? -1 : 1);
                } else if (event.type==SDL_MOUSEBUTTONDOWN && event.button.button==SDL_BUTTON_LEFT) {
                    cmr_lab.click(event.button.x,event.button.y);
                } else if (event.type==SDL_MOUSEMOTION && !cmr_lab.controls()) {
                    look(cmr_lab.camera(),event.motion.xrel*.003,-event.motion.yrel*.003);
                }
                continue;
            }
            if (event.type == SDL_MOUSEWHEEL && event.wheel.y && (screen == Screen::menu || screen == Screen::console)) {
                auto& current = screen == Screen::console ? destination : selection;
                if (current.focus < experiment_first || current.focus >= start_item)
                    current.select_category(current.category);
                else current.navigate(event.wheel.y > 0 ? MenuMove::up : MenuMove::down);
                continue;
            }
            if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT)
                dragging_graphic.reset();
            if ((screen == Screen::menu || screen == Screen::console || screen == Screen::graphics) && event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {
                int width, height;
                SDL_GetWindowSize(window.get(),&width,&height);
                if (screen == Screen::graphics) {
                    const auto key = lab_graphics_hit(width,height,event.button.x,event.button.y);
                    if (key == switch_lab_page) screen = Screen::console;
                    else if (key == SDLK_h) toggle_four_d();
                    else if (key == SDLK_c) open_cmr();
                    else if (key != SDLK_UNKNOWN) {
                        graphics_focus = key;
                        change_graphics(key,SDL_GetModState() & KMOD_SHIFT);
                    }
                    continue;
                }
                if (screen == Screen::console && lab_graphics_tab_hit(width,height,event.button.x,event.button.y)) {
                    open_graphics();
                    continue;
                }
                const auto& active = screen == Screen::console ? destination : selection;
                if (const auto index = menu_hit(width,height,event.button.x,event.button.y,active)) activate(*index);
                continue;
            }
            if (screen == Screen::chamber && in_hyper && hyper_controls &&
                event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                int width,height;
                SDL_GetWindowSize(window.get(),&width,&height);
                const SDL_Point point{event.button.x,event.button.y};
                for (unsigned index=0;index<std::size(hyper_keys);++index) {
                    if (in_passage && index!=2) continue;
                    const auto rect=hyper_control_rect(index,height);
                    if (!SDL_PointInRect(&point,&rect)) continue;
                    hyper_control(hyper_keys[index],point.x<rect.x+rect.w/2 ? -1 : 1);
                    break;
                }
                continue;
            }
            if (screen == Screen::chamber && free && event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {
                if (!in_hyper && room == Room::world_lab) {
                    if (!SDL_GetRelativeMouseMode()) {
                        int width,height;
                        SDL_GetWindowSize(window.get(),&width,&height);
                        if (const auto hit=lab_view_hit(width,height,event.button.x,event.button.y)) {
                            apply_graphic({LabGraphic::view,static_cast<unsigned>(*hit)});
                            continue;
                        }
                    }
                    if (const auto preset = aim_lab_preset(camera)) {
                        const auto& steps = lab_presets()[*preset].steps;
                        for (unsigned i=0;i<steps.size();++i)
                            apply_graphic({static_cast<LabGraphic>(unsigned(LabGraphic::shading)+i),steps[i]});
                        continue;
                    }
                    if (const auto hit = aim_lab_graphic(camera)) {
                        apply_graphic(*hit);
                        if (hit->control != LabGraphic::four_d) dragging_graphic = hit->control;
                        continue;
                    }
                    if (const auto button = aim_lab_button(camera)) {
                        if (*button == LabButton::graphics) {
                            open_graphics();
                            continue;
                        }
                        if (*button == LabButton::cmr) {
                            open_cmr();
                            continue;
                        }
                        press_lab_button(destination,*button);
                    }
                }
                SDL_SetRelativeMouseMode(SDL_TRUE);
            }
            if (screen == Screen::chamber && !hyper_controls && event.type == SDL_MOUSEMOTION && free &&
                (SDL_GetRelativeMouseMode() || (event.motion.state & SDL_BUTTON_LMASK))) {
                look(camera,event.motion.xrel*.003,-event.motion.yrel*.003);
                if (room == Room::world_lab && dragging_graphic && (event.motion.state & SDL_BUTTON_LMASK))
                    if (const auto hit = aim_lab_graphic(camera); hit && hit->control == *dragging_graphic)
                        apply_graphic(*hit);
            }
            if (event.type != SDL_KEYDOWN || event.key.repeat) continue;
            const auto key = event.key.keysym.sym;
            if ((screen == Screen::console || screen == Screen::graphics) && (key == SDLK_ESCAPE || key == SDLK_e)) {
                close_console();
                continue;
            }
            if (key == SDLK_ESCAPE) {
                if (screen == Screen::menu) { running = false; break; }
                screen = Screen::menu;
                preview_pending = false;
                experiment = 0;
                SDL_SetRelativeMouseMode(SDL_FALSE);
                continue;
            }
            if (screen == Screen::graphics) {
                if (key == switch_lab_page) screen = Screen::console;
                else if (key == SDLK_h) toggle_four_d();
                else if (key == SDLK_c) open_cmr();
                else if (key == SDLK_UP) graphics_focus = move_graphics_focus(graphics_focus,MenuMove::up);
                else if (key == SDLK_DOWN) graphics_focus = move_graphics_focus(graphics_focus,MenuMove::down);
                else if (key == SDLK_LEFT) graphics_focus = move_graphics_focus(graphics_focus,MenuMove::left);
                else if (key == SDLK_RIGHT) graphics_focus = move_graphics_focus(graphics_focus,MenuMove::right);
                else change_graphics(key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE ? graphics_focus : key,
                                     event.key.keysym.mod & KMOD_SHIFT);
                continue;
            }
            if (screen == Screen::console && key == switch_lab_page) {
                open_graphics();
                continue;
            }
            if (screen == Screen::menu || screen == Screen::console) {
                auto& active = screen == Screen::console ? destination : selection;
                if (key >= SDLK_F2 && key <= SDLK_F8)
                    active.adjust_settings(key,event.key.keysym.mod & KMOD_SHIFT);
                else if (key == SDLK_F11 || key == SDLK_F12)
                    active.cycle_category(key == SDLK_F11 ? -1 : 1);
                else if (key == SDLK_MINUS) activate(passage_item);
                else if (key >= SDLK_0 && key <= SDLK_9) activate(key-SDLK_0);
                else if (key == SDLK_BACKSPACE) active.experiment.reset();
                else if (key == SDLK_TAB) active.navigate(MenuMove::tab);
                else if (key == SDLK_UP) active.navigate(MenuMove::up);
                else if (key == SDLK_DOWN) active.navigate(MenuMove::down);
                else if (key == SDLK_LEFT) active.navigate(MenuMove::left);
                else if (key == SDLK_RIGHT) active.navigate(MenuMove::right);
                else if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE)
                    activate(active.focus);
                if (screen == Screen::console && (active.focus == 0 || active.focus == start_item))
                    active.focus = active.room.value_or(1);
                continue;
            }
            if (key == SDLK_F9 || key == SDLK_g) {
                if (screen == Screen::chamber && room == Room::world_lab && !in_hyper && destination.experiment) {
                    const auto selected = static_cast<unsigned>(*destination.experiment+1);
                    if (experiment != selected) {
                        experiment = selected;
                        preview = {"RUNNING EXPERIMENT",{}};
                        preview_page = 0;
                        preview_pending = true;
                    }
                }
                if (!experiment) continue;
                screen = screen == Screen::preview ? Screen::chamber : Screen::preview;
                SDL_SetRelativeMouseMode(screen == Screen::chamber && free ? SDL_TRUE : SDL_FALSE);
                continue;
            }
            if (screen == Screen::preview) {
                if (key == SDLK_LEFT && preview_page > 0) --preview_page;
                if (key == SDLK_RIGHT && preview_page+1 < preview_pages(preview)) ++preview_page;
                continue;
            }
            if (in_hyper && key == SDLK_b) {
                in_passage = !in_passage;
                passage_blocked = false;
                scene = in_passage ? hyper::make_passage(passage_w) : hyper::make_chamber();
                camera = hyper::chamber_state().camera;
                walker.reset();
                if (clipping) reset_walker(hyper::chamber_state());
                ++scene_revision;
                held_frame.reset();
                continue;
            }
            if (in_hyper && key == SDLK_e) {
                hyper_controls = !hyper_controls;
                SDL_SetRelativeMouseMode(hyper_controls ? SDL_FALSE : SDL_TRUE);
                continue;
            }
            if (in_hyper && key != SDLK_a && key != SDLK_d &&
                hyper_control(key,key == SDLK_LEFTBRACKET || key == SDLK_COMMA ||
                    (event.key.keysym.mod & KMOD_SHIFT) ? -1 : 1)) continue;
            if (in_hyper && (key == SDLK_F11 || key == SDLK_F12)) {
                hyper_control(key == SDLK_F11 ? SDLK_a : SDLK_d,
                              event.key.keysym.mod & KMOD_SHIFT ? -1 : 1);
                continue;
            }
            if (key == SDLK_MINUS) {
                Selection chosen;
                chosen.activate(passage_item);
                chosen.settings=live;
                launch(chosen);
            } else if (key >= SDLK_0 && key <= SDLK_9) {
                if (key == SDLK_0) {
                    Selection hub;
                    hub.activate(0);
                    hub.settings.detail = detail;
                    hub.settings.npcs = npcs;
                    hub.settings.npc_detail = npc_detail;
                    launch(hub);
                } else enter_chamber(key-SDLK_0);
            } else if (key == SDLK_e && room == Room::world_lab && free && near_lab_console(camera.position)) {
                open_graphics();
            } else if (key == SDLK_h) {
                toggle_four_d();
            } else if (key == SDLK_c && room == Room::world_lab && !in_hyper) {
                open_cmr();
            } else if (key == SDLK_o && room == Room::labyrinth && free) {
                auto pose = state_at(tick);
                pose.lift_fraction = pose.lift_fraction < .5 ? 1 : 0;
                if (!walker || walker_fits(scene,pose,*walker)) gate_override = pose.lift_fraction;
            } else if ((key >= SDLK_F2 && key <= SDLK_F8) || key == SDLK_F10 || key == SDLK_v ||
                       key == SDLK_p || key == SDLK_u || key == SDLK_y || key == SDLK_k) {
                change_graphics(key,event.key.keysym.mod & KMOD_SHIFT);
            } else if (key == SDLK_F1) {
                if (!free) camera = state_at(tick).camera;
                free = true;
                clipping = !clipping;
                walker.reset();
                if (clipping) reset_walker(state_at(tick));
                SDL_SetRelativeMouseMode(SDL_TRUE);
            } else if (key == SDLK_TAB) {
                free = !free;
                if (free) {
                    const auto state = state_at(tick);
                    camera = state.camera;
                    walker.reset();
                    if (clipping) reset_walker(state);
                }
                SDL_SetRelativeMouseMode(free ? SDL_TRUE : SDL_FALSE);
            } else if (key == SDLK_m) {
                const bool was_relative = SDL_GetRelativeMouseMode();
                if (SDL_SetRelativeMouseMode(was_relative ? SDL_FALSE : SDL_TRUE) == 0 && !free) {
                    free = true;
                    const auto state = state_at(tick);
                    camera = state.camera;
                    walker.reset();
                    if (clipping) reset_walker(state);
                }
            } else if (key == SDLK_r) {
                tick = options.tick;
                lab_tick_fraction = 0;
                gate_override.reset();
                const auto state = state_at(tick);
                camera = state.camera;
                walker.reset();
                if (free && clipping) reset_walker(state);
            }
        }
        if (!running) break;
        if (geometry_engine) {
            const auto movement = keyboard(engine_camera,seconds,false);
            const double length = std::sqrt(dot(movement,movement));
            if (length > 0) engine_camera.position = engine_camera.position+movement*(2.5*seconds/length);
            const auto width = std::min(320u,options.width);
            const auto height = std::max(1u,width*options.height/options.width);
            if (!engine_surface) engine_surface.reset(make_surface(width,height));
            const auto frame = std::tuple{*geometry_engine,engine_camera,engine_view,reef_traversal,cell_traversal};
            const bool reused = engine_frame == frame;
            if (!reused) {
                const auto start = Clock::now();
                engine_work = render_geometry(*geometry_engine,engine_view,engine_camera,width,height,
                                              surface_pixels(*engine_surface),{},reef_traversal,nullptr,cell_traversal);
                engine_render_ms = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
                engine_frame = frame;
            }
            auto* output = SDL_GetWindowSurface(window.get());
            if (!output || SDL_BlitScaled(engine_surface.get(),nullptr,output,nullptr) != 0)
                throw std::runtime_error(SDL_GetError());
            SDL_Rect banner{4,4,std::min(312,output->w-4),
                            *geometry_engine == GeometryEngine::torus_reef ? 85 : 73};
            SDL_FillRect(output,&banner,SDL_MapRGB(output->format,14,21,27));
            const auto ink = SDL_MapRGB(output->format,204,244,239);
            label(*output,8,8,geometry_engines[static_cast<unsigned>(*geometry_engine)],ink);
            char line[64];
            std::snprintf(line,sizeof(line),"%uX%u  %.2f MS  %llu QUERIES%s",width,height,engine_render_ms,
                          static_cast<unsigned long long>(engine_work.queries),reused ? "  HELD" : "");
            label(*output,8,20,line,ink);
            label(*output,8,32,"1-4 ENGINE  F10 VIEW  R RESET  ESC LAB",ink);
            if (*geometry_engine == GeometryEngine::torus_reef) {
                constexpr const char* traversal_names[]{
                    "FULL","BOUNDED","QUARTIC","HYBRID","GUARDED","BOUND+GUARD","AUTO GUARD","SQUARED","POLYNOMIAL",
                    "INTERVAL","AUTO INTERVAL","ANNULAR","AUTO ANNULAR","BANDED"};
                label(*output,8,44,"B BOUND  J QUARTIC  G HYBRID  I EXIT  K BOTH",ink);
                label(*output,8,56,"L AUTO  N SQ  T POLY  U INTERVAL  H BANDED",ink);
                label(*output,8,68,"O AUTO INTERVAL  Y ANNULAR  P AUTO ANNULAR",ink);
                const auto name = reef_traversal == ReefTraversal::adaptive_guard
                    ? (engine_work.bounded ? "AUTO BOUNDS" : "AUTO DIRECT")
                    : reef_traversal == ReefTraversal::adaptive_interval
                    ? (engine_work.intervals ? "AUTO INTERVAL" : "AUTO POLYNOMIAL")
                    : reef_traversal == ReefTraversal::adaptive_annular
                    ? (engine_work.intervals ? "AUTO ANNULAR" : "AUTO POLYNOMIAL")
                    : traversal_names[static_cast<unsigned>(reef_traversal)];
                std::snprintf(line,sizeof(line),"%s  SKIP %llu  FALLBACK %llu",
                              name,
                              static_cast<unsigned long long>(engine_work.pruned),
                              static_cast<unsigned long long>(engine_work.fallbacks));
                label(*output,8,80,line,ink);
            } else if (*geometry_engine == GeometryEngine::cell_vault) {
                constexpr const char* names[]{"ANALYTIC","SAMPLED","BOUNDED"};
                std::snprintf(line,sizeof(line),"%s  C SAMPLED  B BOUNDED",
                              names[static_cast<unsigned>(cell_traversal)]);
                label(*output,8,44,line,ink);
                std::snprintf(line,sizeof(line),"REJECTED COMPETITORS %llu",
                              static_cast<unsigned long long>(engine_work.pruned));
                label(*output,8,56,line,ink);
            }
            draw_lab_view(*output,engine_view,true);
            if (SDL_UpdateWindowSurface(window.get()) != 0) throw std::runtime_error(SDL_GetError());
            if (options.smoke) break;
            if (reused) SDL_Delay(12);
            continue;
        }
        if (cmr_lab.active()) {
            if (!cmr_lab.controls()) {
                auto& pose=cmr_lab.camera();
                const auto movement=keyboard(pose,seconds,false);
                const double length=std::sqrt(dot(movement,movement));
                if (length>0) pose.position=pose.position+movement*(3*seconds/length);
            }
            auto* output=SDL_GetWindowSurface(window.get());
            if (!output) throw std::runtime_error(SDL_GetError());
            const bool held=cmr_lab.render(*source,*output,seconds,ms);
            if (SDL_UpdateWindowSurface(window.get())!=0) throw std::runtime_error(SDL_GetError());
            if (options.smoke) break;
            if (held) {
                const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-now).count();
                if (elapsed<16) SDL_Delay(static_cast<Uint32>(16-elapsed));
            }
            continue;
        }
        if (!in_hyper && room == Room::world_lab) {
            const auto resolved_room = portal_destination();
            const unsigned id = destination.experiment ? *destination.experiment+1 : 0;
            const LabSelections selections{
                id >= geometry_experiment_first ? std::string_view{"GEOMETRY ENGINE"} :
                id >= cmr_perf_first ? std::string_view{"CMR FIXTURE"} :
                resolved_room ? menu_room_name(*resolved_room) : std::string_view{},
                destination.motion_name(),
                id ? menu_experiment_name(id-1) : std::string_view{}
            };
            const auto next_wall = resolved_room
                ? std::make_optional(std::tuple{*resolved_room,
                    destination.has_motion() ? destination.motion : Scenario::static_room,
                    environment_id(menu_room(*resolved_room)) ? destination.settings.detail : default_detail,id})
                : std::nullopt;
            const bool wall_changed = wall_key != next_wall;
            if (wall_changed) {
                wall_key = next_wall;
                portal_open = wall_key.has_value();
                wall_scene.reset();
                if (wall_key && id < cmr_perf_first) {
                    const auto index = std::get<0>(*wall_key);
                    const auto motion = std::get<1>(*wall_key);
                    const auto mesh = std::get<2>(*wall_key);
                    const auto target = menu_room(index);
                    wall_scene = target_scene(target,motion,mesh);
                    wall_arrival = target == Room::dimensional_passage ? hyper::chamber_state()
                        : room_state(target,motion,options.tick,options.maze);
                }
                rebuild_relief();
            }
            const auto graphics = graphic_steps();
            if (wall_changed || displayed != selections || displayed_graphics != graphics) {
                set_lab_display(scene,display_start,selections,portal_open,&graphics);
                ++scene_revision;
                displayed = selections;
                displayed_graphics = graphics;
            }
        }
        auto* dst = SDL_GetWindowSurface(window.get());
        if (!dst) throw std::runtime_error(SDL_GetError());
        if (task.valid() && task.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            auto completed = task.get();
            if (experiment && experiment == task_experiment && !preview_pending) preview = std::move(completed);
        }
        if (preview_pending && !task.valid()) {
            task_experiment = experiment;
            task = std::async(std::launch::async,run_preview,experiment,options.seed);
            preview_pending = false;
        }
        if (screen != Screen::chamber) {
            if (screen == Screen::menu) draw_menu(*dst,selection);
            else if (screen == Screen::console) draw_menu(*dst,destination,true);
            else if (screen == Screen::graphics) draw_lab_graphics(*dst,live,performance,diagnostic,destination,graphics_focus);
            else draw_preview(*dst,experiment,preview,preview_page);
            if (SDL_UpdateWindowSurface(window.get()) != 0) throw std::runtime_error(SDL_GetError());
            if (options.smoke) break;
            SDL_Delay(20);
            continue;
        }
        if (!paused && room == Room::world_lab) {
            lab_tick_fraction += seconds*ticks_per_second;
            const auto elapsed = static_cast<unsigned>(lab_tick_fraction);
            tick += elapsed;
            lab_tick_fraction -= elapsed;
        }
        const auto rendered_tick = tick;
        auto state = state_at(rendered_tick);
        if (!paused && room != Room::world_lab) ++tick;
        if (free) {
            const auto before_walk = camera.position;
            const auto intent = keyboard(camera,seconds,clipping);
            if (clipping) {
                if (!walker || !walker_fits(scene,state,*walker) || walker->feet.y < -25) {
                    camera.position = state_at(0).camera.position;
                    reset_walker(state);
                }
                walk(scene,state,*walker,intent,seconds);
                camera.position = walker->eyes();
            } else {
                const auto length = std::sqrt(dot(intent,intent));
                if (length > 0) camera.position = camera.position + intent*(3*seconds/length);
            }
            if (!in_hyper && room == Room::world_lab && portal_open && crosses_lab_portal(before_walk,camera.position)) {
                cross_portal();
                continue;
            }
            state.camera = camera;
        }
        const auto start = Clock::now();
        auto& reference = *renderer;
        if (in_hyper && !in_passage && hyper_animate && !paused) {
            hyper_phase += seconds*ticks_per_second*hyper_speed;
            const auto elapsed = static_cast<unsigned>(hyper_phase);
            hyper_tick += elapsed;
            hyper_phase -= elapsed;
        }
        auto rendered_settings=live;
        rendered_settings.shading=effective_shading(live.shading);
        const FrameKey frame{state,in_hyper ? hyper_tick : npcs ? rendered_tick : 0,
                             scene_revision,rendered_settings,performance,diagnostic};
        const bool reusable = performance.reuse && (!in_hyper || in_passage);
        const bool reused = reusable && held_frame == frame;
        Work work{};
        const bool depth_diagnostic = diagnostic == Diagnostic::contours || diagnostic == Diagnostic::silhouettes;
        const auto render_mode = depth_diagnostic ? Diagnostic::shaded : diagnostic;
        if (!reused) {
            const auto world_boxes = scene.boxes.size();
            if (npcs && !in_hyper) cast.emit(scene,npc_detail,rendered_tick);
            rendered_npc_boxes = scene.boxes.size()-world_boxes;
            const auto base_surfaces = scene.surfaces.size();
            if (in_hyper && !in_passage) {
                auto parameters = hyper_settings;
                parameters.angles[hyper_plane] += .012*(hyper_tick%100000);
                hyper::append_mesh(scene,hyper_cache.get(parameters,hyper_retain));
            }
            if (performance.pipeline == LabPipeline::banded)
                work = reference.render_banded(scene,state,render_mode,shading,scene_revision);
            else if (in_hyper || performance.pipeline == LabPipeline::serial ||
                     (room != Room::world_lab && performance.pipeline == LabPipeline::automatic))
                work = reference.render_experimental(scene,state,render_mode,shading);
            else if (performance.pipeline == LabPipeline::layered)
                work = reference.render_layered(scene,state,render_mode,shading,scene_revision);
            else
                work = reference.render_backdrop_region(scene,state,{0,0,reference.width(),reference.height()},
                    render_mode,lab_backdrop,backdrop_revision,shading,world_boxes,true,{display_start,scene_revision});
            scene.boxes.resize(world_boxes);
            scene.surfaces.resize(base_surfaces);
            if (reusable) held_frame = frame;
            else held_frame.reset();
        }
        SDL_Surface* display_source = source.get();
        if (depth_diagnostic) {
            if (!view_surface || view_surface->w != source->w || view_surface->h != source->h)
                view_surface.reset(make_surface(reference.width(),reference.height()));
            render_depth_diagnostic(diagnostic,reference.width(),reference.height(),reference.inverse_depth(),surface_pixels(*view_surface));
            display_source = view_surface.get();
        }
        const auto render_ms = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        if (SDL_BlitScaled(display_source,nullptr,dst,nullptr) != 0)
            throw std::runtime_error(SDL_GetError());
        if (average_ms == 0) average_ms = render_ms;
        else average_ms = .9*average_ms+.1*ms;
        overlay(*dst,scene,reference,work,room,scenario,detail,diagnostic,free ? (clipping ? "CLIP" : "NOCLIP") : "SCRIPT",
                average_ms,render_ms,experiment != 0,shading,paused,npcs,npc_detail,npcs ? cast.size() : 0,
                rendered_npc_boxes,performance,reused,lab_backdrop.payload_bytes()+(in_hyper ? hyper_cache.bytes() : 0),in_hyper);
        if (in_hyper) {
            const auto ink = SDL_MapRGB(dst->format,216,244,251);
            const auto panel = SDL_MapRGB(dst->format,14,25,34);
            const int footer = hyper_controls && dst->h >= 340 ? 323 : 226;
            SDL_Rect title{4,footer,312,12};
            SDL_FillRect(dst,&title,panel);
            label(*dst,8,footer+2,in_passage ? "PASSAGE  B CHAMBER  H LAB" :
                  "HYPERGEOMETRY  B PASSAGE  H LAB",ink);
            if (in_passage) {
                char status[56];
                std::snprintf(status,sizeof(status),"W %.2f  %s",passage_w,passage_blocked ?
                    "STEP CLEAR OF WALL TO SHIFT" : passage_w>.30 ? "BLUE OPEN" :
                    passage_w<-.30 ? "AMBER OPEN" : "BOTH CLOSED");
                auto rect=hyper_control_rect(2,dst->h);
                rect.w=std::min(dst->w-8,312);
                SDL_FillRect(dst,&rect,panel);
                label(*dst,rect.x+4,rect.y+3,status,ink);
                label(*dst,8,footer+14,"BRACKETS W   E MOUSE CONTROLS",ink);
            }
            if (hyper_controls && !in_passage) {
                constexpr const char* views[]{"SECTION","ORTHO","PERSPECTIVE"};
                char w[32], eye[32], radius[32], speed[32], cache[32], rotation[32];
                std::snprintf(w,sizeof(w),"W %.2f",hyper_settings.w);
                std::snprintf(eye,sizeof(eye),"EYE %.2f",hyper_settings.eye);
                std::snprintf(radius,sizeof(radius),"RADIUS %.2f",hyper_settings.radius);
                std::snprintf(speed,sizeof(speed),"SPEED %.2f",hyper_speed);
                std::snprintf(cache,sizeof(cache),"%s %llu",hyper_retain ? "CACHE HITS" : "FULL",
                              static_cast<unsigned long long>(hyper_cache.hits));
                std::snprintf(rotation,sizeof(rotation),"ANGLE %.2f",hyper_settings.angles[hyper_plane]);
                const std::string_view labels[]{
                    hyper::providers()[static_cast<unsigned>(hyper_settings.kind)].name,
                    views[static_cast<unsigned>(hyper_settings.view)],w,planes[hyper_plane],
                    rotation,eye,hyper_animate ? "AUTO ON" : "AUTO OFF","STEP TICK",cache,radius,speed,"RESET",
                };
                for (unsigned index=0;index<std::size(labels);++index) {
                    const auto rect=hyper_control_rect(index,dst->h);
                    SDL_FillRect(dst,&rect,panel);
                    label(*dst,rect.x+4,rect.y+3,labels[index],ink);
                }
            }
        } else if (room == Room::world_lab) {
            if (dst->w>=600) lab_overlay(*dst,camera,shading.texture);
            draw_lab_view(*dst,diagnostic);
        }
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
