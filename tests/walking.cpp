#include "dre/chamber/walking.hpp"

#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace dre::chamber;

constexpr Color color{100,100,100};

void require(bool result, const char* reason) {
    if (!result) throw std::runtime_error(reason);
}

Walker spawn(const Scene& scene, const State& state, Vec3 feet) {
    const auto walker = place_walker(scene,state,feet+Vec3{0,eye_height,0});
    require(bool(walker),"invalid fixture spawn");
    return *walker;
}

void seconds(const Scene& scene, const State& state, Walker& walker, Vec3 direction, unsigned frames) {
    for (unsigned i = 0; i < frames; ++i) walk(scene,state,walker,direction,1./60);
}

void walls_and_steps() {
    State state;
    Scene scene;
    scene.boxes.push_back({{0,-.5,0},{20,.5,20},color});
    scene.boxes.push_back({{0,1,2},{20,1,.10},color});
    auto walker = spawn(scene,state,{0,0,0});
    seconds(scene,state,walker,{1,0,1},60);
    require(walker.feet.z < 1.67 && walker.feet.z > 1.60 && walker.feet.x > 2,
            "walk through wall or fail to slide along it");
    require(walker.eyes().y == eye_height && walker.grounded,"wrong character eye height");
    require(!place_walker(scene,state,{0,eye_height,2}),"embedded pose accepted");

    scene.boxes[1] = {{0,.15,2},{1,.15,.6},color};
    walker = spawn(scene,state,{0,0,0});
    seconds(scene,state,walker,{0,0,1},40);
    require(walker.grounded && std::abs(walker.feet.y-.3) < 1e-9,"could not climb low step");
    seconds(scene,state,walker,{0,0,1},30);
    require(walker.grounded && walker.feet.y == 0,"did not walk down step");
    scene.boxes.push_back({{0,1.86,2},{1,.08,.6},color});
    walker = spawn(scene,state,{0,0,0});
    seconds(scene,state,walker,{0,0,1},60);
    require(walker.feet.z < 1.17 && walker.feet.y == 0,"stepped into low ceiling");
}

void falls_and_slopes() {
    State state;
    Scene scene;
    scene.boxes.push_back({{0,-.5,0},{20,.5,20},color});
    scene.boxes.push_back({{0,.75,0},{1,.75,1},color});
    auto walker = spawn(scene,state,{0,1.5,0});
    seconds(scene,state,walker,{1,0,0},32);
    require(!walker.grounded && walker.feet.y < 1.5 && walker.feet.y > 0 &&
            walker.vertical_velocity < 0,"edge did not start fall");
    seconds(scene,state,walker,{},80);
    require(walker.grounded && walker.feet.y == 0 && walker.vertical_velocity == 0,"fall did not land");
    walker = spawn(scene,state,{0,12,0});
    seconds(scene,state,walker,{},180);
    require(walker.grounded && walker.feet.y == 1.5,"fall tunneled through platform");

    Scene slope;
    slope.surfaces = {{{Vec3{-4,0,0},Vec3{-4,1,4},Vec3{4,1,4}},{0,1,0},color,false,true},
                      {{Vec3{-4,0,0},Vec3{4,1,4},Vec3{4,0,0}},{0,1,0},color,false,true}};
    walker = spawn(slope,state,{0,.25,1});
    seconds(slope,state,walker,{0,0,1},30);
    require(walker.grounded && std::abs(walker.feet.y-walker.feet.z/4) < 1e-9,
            "walking height must follow sloped triangle");
    auto other = spawn(slope,state,{0,.25,1});
    for (unsigned i = 0; i < 60; ++i) walk(slope,state,other,{0,0,1},1./120);
    require(other.feet == walker.feet,"walking should agree across time partitions");
}

void oriented_obstacles() {
    Scene scene;
    scene.boxes.push_back({{0,-.5,0},{3,.5,3},color});
    scene.boxes.push_back({{0,1,0},{1,1,.10},color,0,true});
    State state;
    state.cube_angle = std::numbers::pi/4;
    require(bool(place_walker(scene,state,{.58,eye_height,.58})),
            "rotated box rejected position outside its footprint");
    require(!place_walker(scene,state,{.58,eye_height,-.58}),
            "rotated box did not block its rotated footprint");
}

void room_spawns() {
    constexpr auto scenario = Scenario::static_room;
    for (auto room : {Room::chamber,Room::street,Room::forest}) {
        const auto scene = make_room(room,scenario,0,baseline_seed);
        const auto state = room_state(room,scenario,0);
        auto walker = place_walker(scene,state,state.camera.position);
        require(bool(walker),"room spawn invalid");
        seconds(scene,state,*walker,{},60);
        require(walker->grounded && walker_fits(scene,state,*walker),"room spawn has no ground");
    }
}
} // namespace

int main() {
    try {
        walls_and_steps();
        falls_and_slopes();
        oriented_obstacles();
        room_spawns();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
