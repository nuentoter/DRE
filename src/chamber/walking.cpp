#include "dre/chamber/walking.hpp"
#include "view_geometry.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>

namespace dre::chamber {
namespace {

constexpr double epsilon = 1e-7;
constexpr double absent = -std::numeric_limits<double>::infinity();
constexpr double step_seconds = 1./120;
constexpr double gravity = 9.81;

bool touches_box(const Box& box, const State& state, Vec3 feet) {
    if (!box.solid) return false;
    const auto offset = feet-box_center(box,state);
    const auto h = box.half_extent;
    // The broad phase keeps distant animated boxes out of the trigonometric path.
    const double limit = h.x+h.z+character_radius;
    if (std::abs(offset.x) > limit || std::abs(offset.z) > limit) return false;
    const auto point = YawRotation(-box_yaw(box,state)).apply(offset);
    const double x = std::max(0.,std::abs(point.x)-h.x);
    const double z = std::max(0.,std::abs(point.z)-h.z);
    return x*x+z*z < character_radius*character_radius;
}

double ground(const Scene& scene, Vec3 feet) {
    double height = absent;
    for (const auto& tile : scene.tiles)
        if (std::abs(feet.x-tile.center.x) <= .5 && std::abs(feet.z-tile.center.z) <= .5)
            height = std::max(height,tile.center.y);

    const auto surfaces = std::span<const Surface>(scene.surfaces);
    const auto visit = [&](std::span<const Surface> faces) {
        for (const auto& face : faces) {
            if (!face.walkable) continue;
            const auto [a,b,c] = face.vertices;
            if (feet.x < std::min({a.x,b.x,c.x}) || feet.x > std::max({a.x,b.x,c.x}) ||
                feet.z < std::min({a.z,b.z,c.z}) || feet.z > std::max({a.z,b.z,c.z})) continue;
            const auto u = b-a, v = c-a, p = feet-a;
            const double area = u.x*v.z-u.z*v.x;
            if (std::abs(area) <= epsilon) continue;
            const double s = (p.x*v.z-p.z*v.x)/area, t = (u.x*p.z-u.z*p.x)/area;
            if (s >= -epsilon && t >= -epsilon && s+t <= 1+epsilon)
                height = std::max(height,a.y+s*u.y+t*v.y);
        }
    };
    std::size_t cursor = 0;
    for (const auto& batch : scene.decorative_batches) {
        visit(surfaces.subspan(cursor,batch.first-cursor));
        cursor = batch.first+batch.count;
    }
    visit(surfaces.subspan(cursor));
    return height;
}

double support(const Scene& scene, const State& state, Vec3 at, double ceiling, double terrain) {
    double highest = terrain <= ceiling+epsilon ? terrain : absent;
    for (const auto& box : scene.boxes) {
        const auto top = box_center(box,state).y+box.half_extent.y;
        if (top > highest && top <= ceiling+epsilon && touches_box(box,state,at)) highest = top;
    }
    return highest;
}

bool blocked(const Scene& scene, const State& state, Vec3 feet, double terrain) {
    if (terrain > feet.y+epsilon) return true;
    const auto head = feet.y+character_height;
    for (const auto& box : scene.boxes) {
        const auto y = box_center(box,state).y;
        if (y+box.half_extent.y > feet.y+epsilon &&
            y-box.half_extent.y < head-epsilon && touches_box(box,state,feet))
            return true;
    }
    return false;
}

void move_axis(const Scene& scene, const State& state, Walker& walker, Vec3 movement) {
    if (movement.x == 0 && movement.z == 0) return;
    auto target = walker.feet+movement;
    const auto terrain = ground(scene,target);
    bool stays_grounded = walker.grounded;
    if (walker.grounded) {
        const auto floor = support(scene,state,target,target.y+walking_step,terrain);
        stays_grounded = floor >= target.y-walking_step;
        if (stays_grounded) target.y = floor;
    }
    if (blocked(scene,state,target,terrain)) return;
    walker.feet = target;
    walker.grounded = stays_grounded;
}

void step(const Scene& scene, const State& state, Walker& walker, Vec3 move) {
    move_axis(scene,state,walker,{move.x,0,0});
    move_axis(scene,state,walker,{0,0,move.z});
    const auto floor = support(scene,state,walker.feet,walker.feet.y,ground(scene,walker.feet));
    if (floor >= walker.feet.y-epsilon) {
        walker.feet.y = floor;
        walker.grounded = true;
        walker.vertical_velocity = 0;
        return;
    }
    walker.vertical_velocity = std::max(-20.,walker.vertical_velocity-gravity*step_seconds);
    const double next = walker.feet.y+walker.vertical_velocity*step_seconds;
    if (next <= floor) {
        walker.feet.y = floor;
        walker.grounded = true;
        walker.vertical_velocity = 0;
    } else {
        walker.feet.y = next;
        walker.grounded = false;
    }
}

} // namespace

std::optional<Walker> place_walker(const Scene& scene, const State& state, Vec3 eyes) {
    Walker walker;
    walker.feet = eyes-Vec3{0,eye_height,0};
    const auto terrain = ground(scene,walker.feet);
    const auto floor = support(scene,state,walker.feet,walker.feet.y+walking_step,terrain);
    if (floor >= walker.feet.y-walking_step) {
        walker.feet.y = floor;
        walker.grounded = true;
    }
    if (blocked(scene,state,walker.feet,terrain)) {
        // Slopes can rise above the nominal eye pose at a predefined spawn.
        if (terrain <= walker.feet.y || terrain > walker.feet.y+eye_height) return std::nullopt;
        walker.feet.y = terrain;
        walker.grounded = true;
        if (blocked(scene,state,walker.feet,terrain)) return std::nullopt;
    }
    return walker;
}

bool walker_fits(const Scene& scene, const State& state, const Walker& walker) {
    return !blocked(scene,state,walker.feet,ground(scene,walker.feet));
}

void walk(const Scene& scene, const State& state, Walker& walker, Vec3 intent, double seconds) {
    intent.y = 0;
    const auto length = std::sqrt(dot(intent,intent));
    const auto move = intent*(3*step_seconds/std::max(1.,length));
    walker.unspent_seconds += std::clamp(seconds,0.,.1);
    while (walker.unspent_seconds+epsilon >= step_seconds) {
        step(scene,state,walker,move);
        walker.unspent_seconds = std::max(0.,walker.unspent_seconds-step_seconds);
    }
}

} // namespace dre::chamber
