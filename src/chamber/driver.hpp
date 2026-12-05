#pragma once
#include "dre/chamber/world_lab.hpp"

#include "dre/chamber/reference.hpp"

#include <string>

namespace dre::chamber {
struct Options {
    Room room = Room::chamber;
    Scenario scenario = Scenario::static_room;
    unsigned width = 640, height = 480, objects = 256, seed = baseline_seed;
    unsigned frames = 120, warmup = 10, damage_edge = 0;
    unsigned cache_cycle = 0, backdrop_tiles = 0;
    MazeConfig maze;
    Detail detail = default_detail;
    ProjectionPolicy projection_policy = ProjectionPolicy::linear;
    std::uint64_t tick = 0;
    Diagnostic diagnostic = Diagnostic::shaded;
    std::string snapshot, damage_trace;
    BackdropPolicy backdrop_policy = BackdropPolicy::per_tile;
    bool static_backdrop = false;
    bool varying_backdrop_footprint = false;
    bool row_occlusion = false;
    bool box_occlusion = false;
    bool cell_occlusion = false;
    bool row_bands = false;
    LabRelief lab_relief = LabRelief::high;
    ShadingOptions lab_shading;
    unsigned lab_stride = 1, portal_experiment = 0;
    bool lab_readout = false, lab_replay_readout = false;
    bool lab_route = false, lab_retain = false, lab_open = false, lab_layered = false;
    bool cmr = false;
    bool help = false, smoke = false, direct = false, predict_damage = false, raster_damage = false, cache_projection = false;
};
Options parse(int argc, char** argv, bool interactive);
void help(bool interactive);
} // namespace dre::chamber
