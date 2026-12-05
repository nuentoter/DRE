#pragma once

#include "dre/chamber/scene.hpp"

namespace dre::chamber {
double outdoor_npc_ground(Room room, double x, double z);
Scene make_throne(Scenario scenario, unsigned objects, std::uint32_t seed);
State throne_state(Scenario scenario, std::uint64_t tick);
Scene make_labyrinth(Scenario scenario, unsigned objects, std::uint32_t seed, MazeConfig config);
State labyrinth_state(Scenario scenario, std::uint64_t tick, MazeConfig config);
}
