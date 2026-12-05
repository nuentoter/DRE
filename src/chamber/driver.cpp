#include "driver.hpp"

#include <charconv>
#include <iostream>
#include <stdexcept>

namespace dre::chamber {
namespace {
std::uint64_t number(std::string_view value, std::uint64_t min, std::uint64_t max) {
    std::uint64_t parsed{};
    auto [end, error] = std::from_chars(value.data(),value.data()+value.size(),parsed);
    if (error != std::errc{} || end != value.data()+value.size() || parsed < min || parsed > max)
        throw std::invalid_argument("invalid numeric option");
    return parsed;
}

double dimension(std::string_view value, double min, double max) {
    double parsed{};
    auto [end, error] = std::from_chars(value.data(),value.data()+value.size(),parsed);
    if (error != std::errc{} || end != value.data()+value.size() || !(parsed >= min && parsed <= max))
        throw std::invalid_argument("invalid maze dimension");
    return parsed;
}
}

Options parse(int argc, char** argv, bool interactive) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string_view name = argv[i];
        if (name == "--help") { options.help = true; continue; }
        if ((name == "--index-projection" || name == "--adaptive-projection") && !interactive) {
            if (options.projection_policy != ProjectionPolicy::linear)
                throw std::invalid_argument("choose one projection policy");
            options.projection_policy = name == "--index-projection" ?
                ProjectionPolicy::indexed : ProjectionPolicy::adaptive;
            options.cache_projection = true;
            continue;
        }
        if (name == "--static-backdrop" && !interactive) { options.static_backdrop = true; continue; }
        if (name == "--vary-backdrop-footprint" && !interactive) {
            options.varying_backdrop_footprint = true;
            continue;
        }
        if (name == "--cache-projection" && !interactive) { options.cache_projection = true; continue; }
        if (name == "--raster-damage" && !interactive) { options.raster_damage = true; continue; }
        if (name == "--predict-damage" && !interactive) { options.predict_damage = true; continue; }
        if (name == "--row-occlusion" && !interactive) { options.row_occlusion = true; continue; }
        if (name == "--box-occlusion" && !interactive) { options.box_occlusion = true; continue; }
        if (name == "--cell-occlusion" && !interactive) { options.cell_occlusion = true; continue; }
        if (name == "--row-bands" && !interactive) { options.row_bands = true; continue; }
        if (name == "--lab-readout" && !interactive) { options.lab_readout = true; continue; }
        if (name == "--lab-replay-readout" && !interactive) { options.lab_replay_readout = true; continue; }
        if (name == "--lab-route" && !interactive) { options.lab_route = true; continue; }
        if (name == "--lab-retain" && !interactive) { options.lab_retain = true; continue; }
        if (name == "--lab-layered" && !interactive) { options.lab_layered = true; continue; }
        if (name == "--lab-open" && !interactive) { options.lab_open = true; continue; }
        if (name == "--cmr" && interactive) { options.cmr = true; continue; }
        if (name == "--smoke" && interactive) { options.smoke = true; continue; }
        if (++i == argc) throw std::invalid_argument("missing option value");
        const std::string_view value = argv[i];
        if (name == "--lab-relief" && !interactive) {
            const auto n = number(value,3,10);
            if (n != 3 && n != 6 && n != 10) throw std::invalid_argument("--lab-relief accepts 3, 6, or 10");
            options.lab_relief = static_cast<LabRelief>(n);
        } else if (name == "--lab-stride" && !interactive) {
            options.lab_stride = number(value,1,360);
        } else if (name == "--lab-rate" && !interactive) {
            options.lab_shading.rate = static_cast<ShadingRate>(number(value,0,2));
        } else if (name == "--lab-texture" && !interactive) {
            options.lab_shading.texture = static_cast<TextureMode>(number(value,0,2));
        } else if (name == "--lab-shine" && !interactive) {
            options.lab_shading.shine = static_cast<ShineMode>(number(value,0,unsigned(ShineMode::count)-1));
        } else if (name == "--portal-experiment" && interactive) {
            options.portal_experiment = number(value,1,4096);
            options.direct = true;
        } else if (name == "--mode") {
            const auto id = value.starts_with("TC-") ? value.substr(3) : value;
            options.scenario = static_cast<Scenario>(number(id,1,8));
            options.direct = interactive;
        } else if (name == "--room") {
            if (value == "lab") options.room = Room::world_lab;
            else if (value == "street") options.room = Room::street;
            else if (value == "forest") options.room = Room::forest;
            else if (value == "chamber") options.room = Room::chamber;
            else if (value == "throne") options.room = Room::throne;
            else if (value == "labyrinth") options.room = Room::labyrinth;
            else if (value == "tc-03") options.room = Room::wilderness;
            else if (value == "tc-04") options.room = Room::neon_district;
            else if (value == "tc-05") options.room = Room::horizon;
            else if (value == "tc-06") options.room = Room::chaos_chamber;
            else throw std::invalid_argument("room must be lab, chamber, throne, labyrinth, street, forest, tc-03, tc-04, tc-05 or tc-06");
            options.direct = interactive;
        } else if (name == "--detail") {
            options.detail = static_cast<Detail>(number(value,2,4));
        } else if (name == "--size") {
            const auto split = value.find('x');
            if (split == value.npos) throw std::invalid_argument("size requires WIDTHxHEIGHT");
            options.width = number(value.substr(0,split),1,max_dimension);
            options.height = number(value.substr(split+1),1,max_dimension);
        } else if (name == "--maze-size") {
            const auto size = number(value,8,64);
            if ((size & (size-1)) != 0) throw std::invalid_argument("maze size must be 8, 16, 32 or 64");
            options.maze.size = size;
        } else if (name == "--maze-spacing") options.maze.spacing = dimension(value,3,8);
        else if (name == "--maze-height") options.maze.height = dimension(value,3,6);
        else if (name == "--seed") options.seed = number(value,0,UINT32_MAX);
        else if (name == "--objects") options.objects = number(value,0,max_stress_objects);
        else if (name == "--tick") options.tick = number(value,0,UINT64_MAX-20000);
        else if (name == "--frames" && !interactive) options.frames = number(value,1,10000);
        else if (name == "--warmup" && !interactive) options.warmup = number(value,0,10000);
        else if (name == "--backdrop-tiles" && !interactive) {
            options.backdrop_tiles = number(value,1,512);
            options.static_backdrop = true;
        } else if (name == "--backdrop-policy" && !interactive) {
            if (value == "per-tile") options.backdrop_policy = BackdropPolicy::per_tile;
            else if (value == "shared") options.backdrop_policy = BackdropPolicy::shared;
            else if (value == "shared-bypass") options.backdrop_policy = BackdropPolicy::shared_bypass;
            else throw std::invalid_argument("backdrop policy must be per-tile, shared or shared-bypass");
        } else if (name == "--cache-cycle" && !interactive) options.cache_cycle = number(value,8,4096);
        else if (name == "--damage" && !interactive) options.damage_edge = number(value,1,128);
        else if (name == "--damage-trace" && !interactive) {
            if (value.empty()) throw std::invalid_argument("damage trace requires a filename");
            options.damage_trace = value;
        } else if (name == "--snapshot" && !interactive) {
            if (value.empty()) throw std::invalid_argument("snapshot requires a filename");
            options.snapshot = value;
        } else if (name == "--view") {
            if (value == "shaded") options.diagnostic = Diagnostic::shaded;
            else if (value == "depth") options.diagnostic = Diagnostic::depth;
            else if (value == "wireframe") options.diagnostic = Diagnostic::wireframe;
            else if (interactive && value == "contours") options.diagnostic = Diagnostic::contours;
            else if (interactive && value == "edges") options.diagnostic = Diagnostic::silhouettes;
            else throw std::invalid_argument("unsupported view");
        } else throw std::invalid_argument("unknown option: " + std::string(name));
    }
    if (options.portal_experiment) options.room = Room::world_lab;
    if ((options.lab_route || options.lab_retain || options.lab_open || options.lab_layered) && options.room != Room::world_lab)
        throw std::invalid_argument("lab benchmark options require --room lab");
    if (options.lab_retain && options.lab_layered)
        throw std::invalid_argument("choose one lab benchmark candidate");
    if ((options.lab_retain || options.lab_layered) && !options.snapshot.empty())
        throw std::invalid_argument("lab renderer candidates require benchmark mode");
    if (!options.backdrop_tiles && options.backdrop_policy != BackdropPolicy::per_tile)
        throw std::invalid_argument("--backdrop-policy requires --backdrop-tiles");
    if (options.varying_backdrop_footprint &&
        (!options.backdrop_tiles || options.scenario != Scenario::cube || options.cache_cycle))
        throw std::invalid_argument("--vary-backdrop-footprint requires --backdrop-tiles and fixed-view TC-002");
    if (options.static_backdrop) {
        if (options.cache_projection) throw std::invalid_argument("choose one projection experiment");
        options.cache_projection = true;
        options.projection_policy = ProjectionPolicy::adaptive;
    }
    if (options.cache_cycle && (!options.cache_projection || options.scenario != Scenario::cube))
        throw std::invalid_argument("--cache-cycle requires a projection experiment in TC-002");
    if (options.cache_projection && !options.raster_damage)
        throw std::invalid_argument("projection experiments require --raster-damage");
    if ((options.predict_damage || options.raster_damage) && !options.damage_edge)
        throw std::invalid_argument("--predict-damage and --raster-damage require --damage");
    if (options.predict_damage && options.raster_damage)
        throw std::invalid_argument("choose either --predict-damage or --raster-damage");
    if (options.damage_edge && options.room != Room::chamber)
        throw std::invalid_argument("damage studies use the frozen chamber");
    if (!options.damage_trace.empty() && !options.damage_edge)
        throw std::invalid_argument("--damage-trace requires --damage");
    if (options.damage_edge && !options.snapshot.empty())
        throw std::invalid_argument("--damage and --snapshot cannot be combined");
    if (options.row_occlusion && (options.room != Room::labyrinth || options.damage_edge))
        throw std::invalid_argument("--row-occlusion requires a Labyrinth full redraw");
    if (options.box_occlusion && (options.room != Room::labyrinth || options.damage_edge || options.row_occlusion))
        throw std::invalid_argument("--box-occlusion requires a Labyrinth full redraw without --row-occlusion");
    if (options.cell_occlusion &&
        (options.room != Room::labyrinth || options.damage_edge || options.row_occlusion || options.box_occlusion))
        throw std::invalid_argument("--cell-occlusion requires a Labyrinth full redraw and includes box occlusion");
    if (options.lab_stride != 1 && !options.lab_route)
        throw std::invalid_argument("--lab-stride requires --lab-route");
    if ((options.lab_stride != 1 || options.lab_shading != ShadingOptions{}) &&
        (options.room != Room::world_lab || !options.snapshot.empty()))
        throw std::invalid_argument("lab stride and material options require a World Lab benchmark");
    if (options.lab_relief != LabRelief::high && options.room != Room::world_lab)
        throw std::invalid_argument("--lab-relief requires --room lab");
    if (options.row_bands && (options.lab_layered || options.lab_retain || options.damage_edge ||
                             options.row_occlusion || options.box_occlusion || options.cell_occlusion))
        throw std::invalid_argument("--row-bands requires a full redraw without other render policies");
    if ((options.lab_readout || options.lab_replay_readout) &&
        (options.room != Room::world_lab || !options.lab_retain || !options.snapshot.empty() ||
         options.damage_edge || options.raster_damage))
        throw std::invalid_argument("readout comparison requires --room lab --lab-retain and frame timing");
    if (options.lab_replay_readout && !options.lab_readout)
        throw std::invalid_argument("--lab-replay-readout requires --lab-readout");
    if (options.cmr) {
        options.room = Room::world_lab;
        options.direct = true;
    }
    return options;
}

void help(bool interactive) {
    std::cout << "--room lab|chamber|throne|labyrinth|street|forest|tc-03|tc-04|tc-05|tc-06 --detail 2|3|4 --mode TC-001..TC-008 --size WIDTHxHEIGHT --tick N"
                 " --seed N --objects N (TC-008) --view shaded|depth|wireframe\n"
                 "--maze-size 8|16|32|64 --maze-spacing 3..8 --maze-height 3..6\n";
    if (interactive)
        std::cout << "--portal-experiment N opens World Lab with a catalog entry selected (55-58 for the geometry engines).\n"
                     "Interactive views also accept contours and edges.\n"
                     "Select a room, then Play. Research is optional. --room or --mode opens a room directly.\n"
                     "0 World Lab, 1-9 rooms, F2 NPCs, F3 NPC detail, F4 environment detail, F5 shading rate, F6 texture, F7 shine, F8 hold tick, F9 results, F10 view. Menus: F11/F12 research categories. In-room: TAB scripted/free camera, F1 clip/noclip, WASD move, Q/E fly in noclip,"
                     " arrow keys or captured mouse look, O labyrinth gate, M mouse capture, G experiment results,"
                     " P pipeline, U render scale, Y exact frame reuse, K lab relief, H 4D geometry, R reset, Esc return to menu.\n";
    else std::cout << "--frames N --warmup N --snapshot PATH (render one PPM at --tick)\n  --lab-relief 3|6|10 --row-bands (parallel full redraw) --lab-route --lab-retain --lab-layered --lab-open (World Lab benchmarks)\n  --lab-stride N --lab-rate 0..2 --lab-texture 0..2 --lab-shine 0..6\n  --lab-readout [--lab-replay-readout] (World Lab readout comparison)\n"
                     "--row-occlusion (opt-in Labyrinth full-redraw experiment)\n"
                     "--box-occlusion (opt-in Labyrinth full-redraw experiment)\n"
                     "--cell-occlusion (box occlusion plus floor-cell queries)\n"
                     "--damage TILE_EDGE [--predict-damage | --raster-damage [--cache-projection | --index-projection | --adaptive-projection | --static-backdrop]] [--damage-trace PATH]\n"
                     "--cache-cycle N (TC-002 only; add camera/light changes in the last quarter)\n"
                     "--backdrop-tiles N (1..512 slots, implies --static-backdrop)\n"
                     "--backdrop-policy per-tile|shared|shared-bypass\n"
                     "--vary-backdrop-footprint (vary redraw coverage in fixed-view TC-002)\n";
}
} // namespace dre::chamber
