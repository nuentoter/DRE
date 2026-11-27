#pragma once

#include "dre/chamber/scene.hpp"

#include <optional>

namespace dre::chamber {

inline constexpr double eye_height = 1.68;
inline constexpr double character_height = 1.78;
inline constexpr double character_radius = .24;
inline constexpr double walking_step = .36;

struct Walker {
    Vec3 feet{};
    double vertical_velocity = 0;
    double unspent_seconds = 0;
    bool grounded = false;

    Vec3 eyes() const { return feet + Vec3{0,eye_height,0}; }
};

// A nearby floor is snapped to. An unblocked position farther above the floor starts airborne.
std::optional<Walker> place_walker(const Scene& scene, const State& state, Vec3 eyes);
bool walker_fits(const Scene& scene, const State& state, const Walker& walker);
void walk(const Scene& scene, const State& state, Walker& walker, Vec3 horizontal_intent, double seconds);

} // namespace dre::chamber
