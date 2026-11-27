#include "dre/chamber/reference.hpp"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
using namespace dre::chamber;

void require(bool pass, const char* error) {
    if (!pass) throw std::runtime_error(error);
}

void exact(const Reference& a, const Reference& b) {
    const auto x = a.inverse_depth(), y = b.inverse_depth();
    require(std::ranges::equal(a.pixels(),b.pixels()) &&
            std::memcmp(x.data(),y.data(),x.size_bytes()) == 0,"cached frame differs");
}

void order_and_invalidation() {
    constexpr PixelRegion whole{0,0,97,81};
    Reference full(97,81), cached(97,81);
    ProjectionCache cache;
    Scene scene;
    const Box moving{{0,0,4},{.8,.8,.8},{240,52,31},0,true};
    const Box stationary{{0,0,4},{.8,.8,.8},{25,177,163}};
    scene.boxes = {moving,stationary};
    State state;
    state.camera.position = {0,0,0};
    state.camera.pitch = 0;
    const auto render = [&](PixelRegion region, ProjectionUse use, unsigned revision = 0,
                            Diagnostic view = Diagnostic::shaded) {
        full.render(scene,state,view);
        cached.render_cached_region(scene,state,region,view,cache,revision);
        require(cache.last_use() == use,"unexpected projection cache use");
        exact(full,cached);
    };

    render(whole,ProjectionUse::built);
    require(cache.triangles() > 0,"empty static cache");
    const auto first_color = full.pixels()[40*97+48];
    render(whole,ProjectionUse::reused);
    std::ranges::reverse(scene.boxes);
    render({},ProjectionUse::built,1);
    require(full.pixels()[40*97+48] != first_color,"test did not exercise depth ties");
    render(whole,ProjectionUse::reused,1);
    state.camera.yaw = .08;
    render({},ProjectionUse::built,1);
    state.moving = {{1,1,1},{255,180,180},.8};
    render({},ProjectionUse::built,1);
    render({},ProjectionUse::built,1,Diagnostic::wireframe);
    render(whole,ProjectionUse::reused,1,Diagnostic::wireframe);
    cache.invalidate();
    render({},ProjectionUse::built,1,Diagnostic::wireframe);

    Reference alternate(66,47), alternate_full(66,47);
    alternate.render_cached_region(scene,state,{},Diagnostic::wireframe,cache,1);
    alternate_full.render(scene,state,Diagnostic::wireframe);
    require(cache.last_use() == ProjectionUse::built,"viewport cache was incorrectly reused");
    exact(alternate_full,alternate);

    const auto replacement = scene;
    alternate.render_cached_region(replacement,state,{},Diagnostic::wireframe,cache,1);
    require(cache.last_use() == ProjectionUse::built,"new scene reused old cache");

    ProjectionCache bounded(1);
    for (int i = 0; i < 2; ++i) {
        cached.render_cached_region(scene,state,whole,Diagnostic::wireframe,bounded);
        require(bounded.last_use() == ProjectionUse::bypassed &&
                bounded.triangles() == 0,"capacity bypass failed");
        exact(full,cached);
    }
}

} // namespace

int main() {
    try {
        order_and_invalidation();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
