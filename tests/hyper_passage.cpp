#include "dre/hyper/chamber.hpp"
#include "dre/chamber/walking.hpp"

#include <iostream>
#include <stdexcept>

namespace {
using namespace dre::chamber;
using namespace dre::hyper;
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
void forward(const Scene& scene, Walker& walker, unsigned frames) {
    for (unsigned i=0; i<frames; ++i) walk(scene,chamber_state(),walker,{0,0,1},1./60);
}
}

int main() try {
    const auto state = chamber_state();
    const auto closed = make_passage(0), blue = make_passage(.6), amber = make_passage(-.6);
    auto start = place_walker(closed,state,state.camera.position);
    require(start.has_value(),"invalid entrance spawn");
    auto stopped = *start;
    forward(closed,stopped,130);
    require(stopped.eyes().z<5,"closed first aperture passed a walker");

    auto route = *start;
    forward(blue,route,115);
    require(route.eyes().z>5 && route.eyes().z<9,"blue aperture did not reveal the middle room");
    require(walker_fits(sweep_passage(.6,-.6),state,route),"safe W change was refused between partitions");
    forward(amber,route,115);
    require(route.eyes().z>9,"amber aperture did not reveal the end room");

    const auto aperture = place_walker(blue,state,{.45,eye_height,5});
    require(aperture.has_value(),"blue aperture rejected a valid walker");
    require(!walker_fits(sweep_passage(.6,0),state,*aperture),"W sweep trapped a walker");
    auto recycled = make_passage(passage_entry_w);
    const auto capacity = recycled.boxes.capacity();
    update_passage(recycled,0);
    require(recycled.boxes.capacity()==capacity && recycled.boxes.size()==closed.boxes.size(),
            "slice update discarded scratch capacity or retained old boxes");
    update_passage_sweep(recycled,.6,0);
    require(recycled.boxes.capacity()==capacity && !walker_fits(recycled,state,*aperture),
            "reused sweep differs from fresh sweep");
    auto edge = place_walker(blue,state,{-4.55,eye_height,1});
    require(edge.has_value(),"invalid side test spawn");
    forward(blue,*edge,130);
    require(edge->eyes().z<5,"side gap bypassed the entrance partition");
    try { make_passage(1.1); require(false,"out-of-range slice accepted"); }
    catch (const std::invalid_argument&) {}
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
