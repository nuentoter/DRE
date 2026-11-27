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
        if (name == "--cache-projection" && !interactive) { options.cache_projection = true; continue; }
        if (name == "--raster-damage" && !interactive) { options.raster_damage = true; continue; }
        if (name == "--predict-damage" && !interactive) { options.predict_damage = true; continue; }
        if (name == "--smoke" && interactive) { options.smoke = true; continue; }
        if (++i == argc) throw std::invalid_argument("missing option value");
        const std::string_view value = argv[i];
        if (name == "--mode") {
            const auto id = value.starts_with("TC-") ? value.substr(3) : value;
            options.scenario = static_cast<Scenario>(number(id,1,8));
            options.direct = interactive;
        } else if (name == "--room") {
            if (value == "street") options.room = Room::street;
            else if (value == "forest") options.room = Room::forest;
            else if (value == "chamber") options.room = Room::chamber;
            else throw std::invalid_argument("room must be chamber, street or forest");
            options.direct = interactive;
        } else if (name == "--size") {
            const auto split = value.find('x');
            if (split == value.npos) throw std::invalid_argument("size requires WIDTHxHEIGHT");
            options.width = number(value.substr(0,split),1,max_dimension);
            options.height = number(value.substr(split+1),1,max_dimension);
        } else if (name == "--seed") options.seed = number(value,0,UINT32_MAX);
        else if (name == "--objects") options.objects = number(value,0,max_stress_objects);
        else if (name == "--tick") options.tick = number(value,0,UINT64_MAX-20000);
        else if (name == "--frames" && !interactive) options.frames = number(value,1,10000);
        else if (name == "--warmup" && !interactive) options.warmup = number(value,0,10000);
        else if (name == "--backdrop-tiles" && !interactive) {
            options.backdrop_tiles = number(value,1,512);
            options.static_backdrop = true;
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
            else throw std::invalid_argument("supported views are shaded, depth and wireframe");
        } else throw std::invalid_argument("unknown option: " + std::string(name));
    }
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
    return options;
}

void help(bool interactive) {
    std::cout << "--room chamber|street|forest --mode TC-001..TC-008 --size WIDTHxHEIGHT --tick N"
                 " --seed N --objects N (TC-008) --view shaded|depth|wireframe\n";
    if (interactive)
        std::cout << "Select a room and a microscope experiment, then Start. --room or --mode opens a room directly.\n"
                     "1-3 rooms, V view, TAB scripted/free camera, F1 clip/noclip, WASD move, Q/E fly in noclip,"
                     " arrow keys or captured mouse look, M mouse capture, G experiment results, R reset, Esc return to menu.\n";
    else std::cout << "--frames N --warmup N --snapshot PATH (render one PPM at --tick)\n"
                     "--damage TILE_EDGE [--predict-damage | --raster-damage [--cache-projection | --index-projection | --adaptive-projection | --static-backdrop]] [--damage-trace PATH]\n"
                     "--cache-cycle N (TC-002 only; add camera/light changes in the last quarter)\n"
                     "--backdrop-tiles N (1..512 slots, implies --static-backdrop)\n";
}
} // namespace dre::chamber
