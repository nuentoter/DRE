#include "dre/chamber/scene.hpp"

#include <cmath>
#include <numbers>
#include <stdexcept>

namespace dre::chamber {

std::size_t Scene::payload_bytes() const {
    return sizeof(Scene) + boxes.capacity()*sizeof(Box) + tiles.capacity()*sizeof(Tile)
        + surfaces.capacity()*sizeof(Surface)
        + decorative_batches.capacity()*sizeof(DecorativeSurfaceBatch) + lights.capacity()*sizeof(LocalLight)
        + maze.exits.capacity()*sizeof(unsigned char);
}

Scene make_scene(Scenario scenario, unsigned stress_objects, std::uint32_t seed) {
    if (stress_objects > max_stress_objects) throw std::invalid_argument("stress object limit");
    Scene scene;
    scene.stationary = {{0, 5.3, 13}, {255, 229, 194}, 1.10};
    scene.tiles.reserve(240);
    for (int z = 0; z < 20; ++z)
        for (int x = -6; x < 6; ++x)
            scene.tiles.push_back({{x+.5, 0, z+.5},
                (x+z+6)%2 == 0 ? Color{165,158,142} : Color{65,69,77}});

    auto box = [&](Vec3 center, Vec3 half, Color color, bool animated = false) {
        scene.boxes.push_back({center, half, color, 0, animated});
    };
    constexpr Color wall{117, 124, 137}, pillar{164, 164, 157}, trim{97, 104, 115};
    box({-6.15,3,10}, {.15,3,10}, wall);
    box({ 6.15,3,10}, {.15,3,10}, wall);
    box({0,3,20.15}, {6,3,.15}, wall);
    box({0,3,-.15}, {6,3,.15}, wall);
    box({0,6.15,10}, {6,.15,10}, wall);

    for (double x : {-4.4, 4.4}) {
        for (double z : {5.0, 10.5, 16.0}) {
            box({x,2.9,z}, {.34,2.65,.34}, pillar);
            box({x,.22,z}, {.54,.22,.54}, trim);
            box({x,5.7,z}, {.53,.24,.53}, trim);
        }
    }

    constexpr Color throne{167, 135, 91}, cushion{123, 43, 52}, ledge{136, 130, 119};
    box({0,.16,17.45}, {2.35,.16,1.85}, ledge);
    box({0,.47,17.8}, {1.93,.15,1.5}, ledge);
    box({0,.78,18.0}, {1.55,.16,1.27}, ledge);
    box({0,1.23,18}, {.83,.29,.64}, throne);
    box({0,1.60,17.98}, {.72,.09,.56}, cushion);
    box({0,2.29,18.54}, {.82,.93,.13}, throne);
    box({0,2.34,18.39}, {.59,.58,.045}, cushion);
    box({0,3.31,18.54}, {.66,.11,.15}, throne);
    for (double x : {-.75, .75}) box({x,1.90,17.99}, {.12,.24,.56}, throne);
    box({-1.6,2.38,9.2}, {.67,.67,.67}, {68,152,170}, true);

    if (scenario == Scenario::stress) {
        scene.boxes.reserve(scene.boxes.size()+stress_objects);
        auto next = [&] {
            seed = seed * 1664525u + 1013904223u;
            return double(seed >> 8) / 16777216.0;
        };
        for (unsigned i = 0; i < stress_objects; ++i) {
            const Vec3 p{next()*9.8-4.9, .65+next()*4.6, 3.5+next()*13};
            const double size = .08+next()*.18;
            scene.boxes.push_back({p, {size,size,size}, {130,111,156},
                static_cast<std::uint16_t>(next()*360), true});
        }
    }
    return scene;
}

State sample(Scenario scenario, std::uint64_t tick) {
    constexpr double turn = 2*std::numbers::pi;
    const auto cycle = [&](unsigned period) { return double(tick % period)*turn/period; };
    const bool camera = scenario == Scenario::camera || scenario == Scenario::camera_cube ||
        scenario == Scenario::dynamic || scenario == Scenario::stress;
    const bool cube = scenario == Scenario::cube || scenario == Scenario::camera_cube ||
        scenario == Scenario::cube_light || scenario == Scenario::dynamic || scenario == Scenario::stress;
    const bool light = scenario == Scenario::light || scenario == Scenario::cube_light ||
        scenario == Scenario::dynamic || scenario == Scenario::stress;

    State state{{}, {{0, 3.7, 8}, {117,172,255}, 0}, .38};
    if (camera) {
        const double t = cycle(480);
        state.camera.position = {1.6*std::sin(t), 2.2+.25*std::sin(2*t), 2.1+1.4*(1-std::cos(t))};
        state.camera.yaw = -.18*std::sin(t);
        state.camera.pitch -= .045*std::sin(2*t);
    }
    if (cube) state.cube_angle += cycle(240);
    if (light) {
        const double t = cycle(300);
        state.moving.position = {3.6*std::sin(t), 3.7, 8+2.5*std::cos(t)};
        state.moving.power = .90;
    }
    return state;
}

double box_yaw(const Box& box, const State& state) {
    return box.animated && box.lift == 0 ? state.cube_angle + box.phase * (std::numbers::pi / 180) : 0;
}

Vec3 box_center(const Box& box, const State& state) {
    if (box.lift == 0) return box.center;
    return box.center + Vec3{0,box.lift*state.lift_fraction,0};
}

} // namespace dre::chamber
