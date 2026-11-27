#include "dre/chamber/reference.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
using namespace dre::chamber;
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool equal(Vec3 a, Vec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

void scenarios() {
    constexpr bool expected[][3]{{0,0,0},{0,1,0},{1,0,0},{0,0,1},
                                {1,1,0},{0,1,1},{1,1,1},{1,1,1}};
    Reference reference(80,60);
    const auto base = make_scene(Scenario::static_room);
    require(base.boxes.size() == 34 && base.tiles.size() == 240,"baseline geometry");
    for (unsigned i = 0; i < 8; ++i) {
        const auto scenario = static_cast<Scenario>(i+1);
        const auto scene = make_scene(scenario,17);
        require(scene.boxes.size() == base.boxes.size()+(i == 7 ? 17 : 0),"scenario geometry");
        const auto a = sample(scenario,0);
        const auto b = sample(scenario,89);
        require(!equal(a.camera.position,b.camera.position) == expected[i][0],"camera channel");
        require((box_yaw(scene.boxes[33],a) != box_yaw(scene.boxes[33],b)) == expected[i][1],"cube channel");
        require(!equal(a.moving.position,b.moving.position) == expected[i][2],"light channel");
        require((b.moving.power > 0) == expected[i][2],"light toggle");
        const auto work = reference.render(scene,a);
        require(work.depth_writes > 0 && work.depth_writes <= work.samples_covered &&
                work.samples_covered <= work.samples_tested,"work counters");
        const auto hash = image_checksum(reference.pixels());
        reference.render(scene,b);
        require((image_checksum(reference.pixels()) != hash) == (i != 0),"image changes");
        reference.render(scene,sample(scenario,0));
        require(image_checksum(reference.pixels()) == hash,"seek/repeat image");
    }
    const auto a = make_scene(Scenario::stress,2,0);
    const auto b = make_scene(Scenario::stress,2,0);
    const auto c = make_scene(Scenario::stress,2,1);
    require(equal(a.boxes.back().center,b.boxes.back().center) &&
            !equal(a.boxes.back().center,c.boxes.back().center),"stress seed");
}

void outdoor_rooms() {
    const auto street = make_room(Room::street,Scenario::static_room,0,baseline_seed);
    auto forest = make_room(Room::forest,Scenario::static_room,0,baseline_seed);
    require(std::ranges::any_of(street.boxes,[](const Box& box) { return box.half_extent.y > 10; }),
            "street should have tall buildings");
    require(std::ranges::any_of(forest.surfaces,[](const Surface& surface) {
        return !surface.emissive && surface.normal.y > .8 && surface.normal.y < .99;
    }),"forest should have sloped ground");
    require(std::ranges::count_if(forest.surfaces,[](const Surface& surface) { return surface.emissive; }) ==
            static_cast<std::ptrdiff_t>(forest.lights.size()*48) && !forest.lights.empty(),
            "forest should have luminous fruits and matching lights");
    Reference renderer(160,120);
    renderer.render(forest,room_state(Room::forest,Scenario::static_room,0));
    const auto lit = image_checksum(renderer.pixels());
    forest.lights.clear();
    renderer.render(forest,room_state(Room::forest,Scenario::static_room,0));
    require(lit != image_checksum(renderer.pixels()),"fruit must light visible surfaces");
}

void projection() {
    Reference reference(64,48);
    State state;
    state.camera.position = {0,0,0};
    state.camera.pitch = 0;
    constexpr std::size_t center = 24*64+32;
    Scene scene;
    scene.boxes = {{{0,0,4},{1,1,.25},{50,100,150}},
                   {{0,0,8},{2,2,.25},{150,100,50}}};
    auto work = reference.render(scene,state);
    require(work.samples_covered > work.depth_writes,"occluded samples");
    require(std::abs(reference.inverse_depth()[center]-1/3.75) < 1e-7,"inverse depth");
    const auto nearest = reference.pixels()[center];
    std::reverse(scene.boxes.begin(),scene.boxes.end());
    reference.render(scene,state);
    require(reference.pixels()[center] == nearest,"depth independent of submission order");

    // The visible right face straddles the near plane and the left frustum boundary.
    scene.boxes = {{{-.15,0,.17},{.09,.07,.14},{200,150,100}}};
    work = reference.render(scene,state);
    require(work.depth_writes > 0 && work.depth_writes < 64*48,"near and side clipping");
    for (float z : reference.inverse_depth()) require(z >= 0 && z <= 10.000001,"clipped inverse depth");
    scene.boxes[0].center.z = -.5;
    require(reference.render(scene,state).depth_writes == 0,"geometry behind camera");
    scene.boxes[0].center.z = 61;
    require(reference.render(scene,state).depth_writes == 0,"far plane");

    const auto room = make_scene(Scenario::static_room);
    const auto room_state = sample(Scenario::static_room,0);
    reference.render(room,room_state,Diagnostic::depth);
    for (auto pixel : reference.pixels())
        require((pixel&0xffffffu) == (pixel&0xffu)*0x010101u,"depth is gray");
    reference.render(room,room_state,Diagnostic::wireframe);
    require(std::ranges::find(reference.pixels(),0xffc1e8eau) != reference.pixels().end(),"visible wires");
    try {
        reference.render(room,room_state,Diagnostic::visual_error);
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error("reserved diagnostic accepted");
}
}

int main() {
    try {
        scenarios();
        projection();
        outdoor_rooms();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
