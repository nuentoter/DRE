#pragma once

#include "dre/chamber/scene.hpp"

#include <cmath>

namespace dre::chamber {

struct ViewGeometry {
    Vec3 right, up, forward;
    double tx, ty;

    ViewGeometry(const Camera& camera, unsigned width, unsigned height) {
        const auto sy = std::sin(camera.yaw), cy = std::cos(camera.yaw);
        const auto sp = std::sin(camera.pitch), cp = std::cos(camera.pitch);
        right = {cy,0,-sy};
        up = {-sy*sp,cp,-cy*sp};
        forward = {sy*cp,sp,cy*cp};
        ty = std::tan(camera.vertical_fov/2);
        tx = ty*width/height;
    }
    Vec3 to_view(Vec3 p) const { return {dot(right,p),dot(up,p),dot(forward,p)}; }
};

struct YawRotation {
    double sine, cosine;
    explicit YawRotation(double angle)
        : sine(angle != 0 ? std::sin(angle) : 0), cosine(angle != 0 ? std::cos(angle) : 1) {}
    Vec3 apply(Vec3 p) const { return {cosine*p.x+sine*p.z,p.y,cosine*p.z-sine*p.x}; }
};

inline Vec3 box_corner(const Box& box, YawRotation rotation, unsigned i) {
    const auto h = box.half_extent;
    return box.center+rotation.apply({i&1 ? h.x : -h.x, i&2 ? h.y : -h.y, i&4 ? h.z : -h.z});
}

} // namespace dre::chamber
