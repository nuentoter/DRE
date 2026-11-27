#pragma once

#include "dre/chamber/reference.hpp"

#include <string>

namespace dre::chamber {
struct Options {
    Room room = Room::chamber;
    Scenario scenario = Scenario::static_room;
    unsigned width = 640, height = 480, objects = 256, seed = baseline_seed;
    unsigned frames = 120, warmup = 10, damage_edge = 0;
    unsigned cache_cycle = 0, backdrop_tiles = 0;
    ProjectionPolicy projection_policy = ProjectionPolicy::linear;
    std::uint64_t tick = 0;
    Diagnostic diagnostic = Diagnostic::shaded;
    std::string snapshot, damage_trace;
    bool static_backdrop = false;
    bool help = false, smoke = false, direct = false, predict_damage = false, raster_damage = false, cache_projection = false;
};
Options parse(int argc, char** argv, bool interactive);
void help(bool interactive);
} // namespace dre::chamber
