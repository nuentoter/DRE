#include "dre/chamber/reference.hpp"
#include "projection_index.hpp"

#include <algorithm>
#include <array>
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

void order_and_invalidation(ProjectionPolicy policy) {
    constexpr PixelRegion whole{0,0,97,81};
    Reference full(97,81), cached(97,81);
    ProjectionCache cache(32768,policy);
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
    render({16,24,64,68},ProjectionUse::reused);
    if (policy == ProjectionPolicy::indexed)
        require(cache.metrics().submitted_static > 0 && cache.index_bytes() > 0,"index was not used");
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

void ordered_lookup() {
    ProjectionIndex index;
    index.reset(137,97,130);
    index.insert({30,30,85,75},70);
    index.insert({4,0,55,35},2);
    index.insert({52,31,76,64},128);
    index.insert({135,95,137,97},129);
    index.insert({80,0,86,97},42);
    const std::array<std::uint32_t,3> expected{2,70,128};
    require(std::ranges::equal(index.query({15,7,62,64}),expected),
            "multi-band lookup duplicated, omitted or reordered a triangle");
    const std::array<std::uint32_t,1> edge{129};
    require(std::ranges::equal(index.query({136,96,137,97}),edge),"partial band lookup");
    require(index.query({}).empty(),"empty query returned triangles");
}

void adaptive_transitions() {
    constexpr PixelRegion whole{0,0,97,81}, small{40,30,57,47};
    Reference full(97,81), cached(97,81);
    ProjectionCache cache(32768,ProjectionPolicy::adaptive);
    const auto scene = make_scene(Scenario::static_room);
    const auto static_state = sample(Scenario::static_room,0);
    auto state = static_state;
    const auto frame = [&](PixelRegion region, ProjectionUse use) {
        full.render(scene,state);
        cached.render_cached_region(scene,state,region,Diagnostic::shaded,cache);
        require(cache.last_use() == use,"adaptive admission or retention failed");
        exact(full,cached);
    };
    frame(whole,ProjectionUse::deferred);
    frame(small,ProjectionUse::deferred);
    frame(small,ProjectionUse::built);
    frame({},ProjectionUse::skipped);
    frame(small,ProjectionUse::reused);
    const auto bytes = cache.index_bytes();
    require(bytes > 0,"adaptive policy did not construct an index");
    state.camera.yaw = .1;
    frame({},ProjectionUse::deferred);  // Key change invalidates the cached output.
    state.moving = {{1,2,3},{255,150,170},1.0};
    frame({},ProjectionUse::deferred);
    state = static_state;
    frame({},ProjectionUse::deferred);  // Returning to the retained key needs one full redraw.
    frame(small,ProjectionUse::reused);
    require(cache.index_bytes() == bytes,"adaptive round trip discarded retained capacity");
}

void backdrop_depth_ties(unsigned tile_budget, BackdropPolicy policy = BackdropPolicy::per_tile) {
    Reference full(97,81), restored(97,81);
    StaticBackdrop backdrop(tile_budget,policy);
    constexpr PixelRegion small{38,30,58,50};
    const Box moving_a{{0,0,4},{.8,.8,.8},{240,52,31},0,true};
    const Box moving_b{{0,0,4},{.8,.8,.8},{32,40,250},0,true};
    const Box stationary{{0,0,4},{.8,.8,.8},{25,177,163}};
    Scene scene;
    scene.boxes = {moving_a,moving_b,stationary};
    State state;
    state.camera.position = {0,0,0};
    state.camera.pitch = 0;
    const auto frame = [&](PixelRegion region, ProjectionUse use, unsigned revision = 0,
                           Diagnostic mode = Diagnostic::shaded) {
        full.render(scene,state,mode);
        restored.render_backdrop_region(scene,state,region,mode,backdrop,revision);
        exact(full,restored);
        require(backdrop.last_use() == use,"incorrect backdrop cache decision");
    };
    frame(small,ProjectionUse::deferred); // Initial target needs a full render.
    frame(small,ProjectionUse::built);    // First animated box wins a three-way tie.
    frame(small,ProjectionUse::reused);
    const auto animated_color = full.pixels()[40*97+48];
    std::ranges::reverse(scene.boxes);
    frame({},ProjectionUse::deferred,1);
    frame(small,ProjectionUse::built,1); // Static box wins under the new order.
    require(full.pixels()[40*97+48] != animated_color,"depth tie fixture did not change");
    frame(small,ProjectionUse::reused,1);
    frame({},ProjectionUse::deferred,1,Diagnostic::depth);
    frame(small,ProjectionUse::built,1,Diagnostic::depth);
    state.camera.yaw = .1;
    frame(small,ProjectionUse::deferred,1,Diagnostic::depth);
    state.moving = {{1,1,1},{255,190,111},.8};
    frame({},ProjectionUse::deferred,1,Diagnostic::depth);
    backdrop.invalidate();
    frame({},ProjectionUse::deferred,1,Diagnostic::depth);
    frame(small,ProjectionUse::built,1,Diagnostic::depth);
}

void lazy_tile_eviction(BackdropPolicy policy) {
    Reference full(71,69), reuse(71,69);
    StaticBackdrop cache(1,policy);
    const auto scene = make_scene(Scenario::cube);
    const auto state = sample(Scenario::cube,0);
    full.render(scene,state,Diagnostic::wireframe);
    reuse.render_backdrop_region(scene,state,{},Diagnostic::wireframe,cache);
    for (const auto area : {PixelRegion{30,30,34,34},PixelRegion{69,67,71,69},PixelRegion{30,30,34,34}}) {
        reuse.render_backdrop_region(scene,state,area,Diagnostic::wireframe,cache);
        exact(full,reuse);
        const auto blocks = area.left == 30 ? 4u : 1u;
        require(cache.metrics().tile_misses == blocks && cache.metrics().tile_hits == 0,
                "unexpected tile reuse with a one-slot cache");
        require(cache.metrics().static_passes == (policy == BackdropPolicy::shared ? 1u : blocks),
                "unexpected static projection count");
    }
    reuse.render_backdrop_region(scene,state,{69,67,71,69},Diagnostic::wireframe,cache);
    require(cache.metrics().evictions == 1,"missing LRU eviction");
    reuse.render_backdrop_region(scene,state,{69,67,71,69},Diagnostic::wireframe,cache);
    require(cache.metrics().tile_hits == 1 && cache.metrics().tile_misses == 0,"edge tile hit lost");
    exact(full,reuse);
}

void capacity_bypass_preserves_tiles() {
    Reference full(71,69), restored(71,69);
    StaticBackdrop cache(1,BackdropPolicy::shared_bypass);
    const auto scene = make_scene(Scenario::cube);
    const auto state = sample(Scenario::cube,0);
    constexpr PixelRegion edge{69,67,71,69};
    full.render(scene,state);
    restored.render_backdrop_region(scene,state,{},Diagnostic::shaded,cache);
    restored.render_backdrop_region(scene,state,edge,Diagnostic::shaded,cache);
    require(cache.metrics().tile_misses == 1,"edge tile never built");
    restored.render_backdrop_region(scene,state,{30,30,34,34},Diagnostic::shaded,cache);
    exact(full,restored);
    require(cache.metrics().capacity_bypasses == 1 && cache.metrics().requested_tiles == 4 &&
            cache.metrics().tile_misses == 0 && cache.metrics().evictions == 0,
            "oversized request disturbed cache");
    restored.render_backdrop_region(scene,state,edge,Diagnostic::shaded,cache);
    require(cache.metrics().tile_hits == 1,"capacity bypass discarded resident tile");
    exact(full,restored);
}

void textured_backdrop_and_lift() {
    constexpr PixelRegion full_area{0,0,97,81}, door_area{30,25,67,54};
    Reference full(97,81), projected(97,81), restored(97,81);
    ProjectionCache projection(32768,ProjectionPolicy::indexed);
    StaticBackdrop backdrop(8,BackdropPolicy::shared);
    Scene scene;
    scene.boxes = {
        {{0,0,7},{3,2,.2},{128,136,140},0,false,false,true,MaterialPattern::stone},
        {{0,-.31,5},{.48,.30,.13},{85,127,106},0,false,false,true,MaterialPattern::flat,.58f}
    };
    State state;
    state.camera.position = {0,0,0};
    state.camera.pitch = 0;
    full.render(scene,state);
    const auto before = image_checksum(full.pixels());
    projected.render_cached_region(scene,state,full_area,Diagnostic::shaded,projection);
    restored.render_backdrop_region(scene,state,full_area,Diagnostic::shaded,backdrop);
    exact(full,projected);
    exact(full,restored);
    for (const double lift : {1.,0.}) {
        state.lift_fraction = lift;
        full.render(scene,state);
        projected.render_cached_region(scene,state,door_area,Diagnostic::shaded,projection);
        restored.render_backdrop_region(scene,state,door_area,Diagnostic::shaded,backdrop);
        require(projection.last_use() == ProjectionUse::reused,"door motion invalidated static projection");
        require((image_checksum(full.pixels()) != before) == (lift > 0),"lift did not move the door pixels");
        exact(full,projected);
        exact(full,restored);
    }
}

} // namespace

int main() {
    try {
        order_and_invalidation(ProjectionPolicy::linear);
        order_and_invalidation(ProjectionPolicy::indexed);
        ordered_lookup();
        adaptive_transitions();
        backdrop_depth_ties(0);
        backdrop_depth_ties(4);
        backdrop_depth_ties(4,BackdropPolicy::shared);
        lazy_tile_eviction(BackdropPolicy::per_tile);
        lazy_tile_eviction(BackdropPolicy::shared);
        capacity_bypass_preserves_tiles();
        textured_backdrop_and_lift();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
