#pragma once
#include "dre/chamber/scene.hpp"
#include "dre/hyper/geometry.hpp"

namespace dre::hyper {
chamber::Scene make_chamber();
chamber::State chamber_state();
void append_mesh(chamber::Scene&, const Mesh&, Point origin = {0,2.05,7});
inline constexpr double passage_w_limit = 1;
inline constexpr double passage_entry_w = .6;
chamber::Scene make_passage(double w);
void update_passage(chamber::Scene& scene, double w);
void update_passage_sweep(chamber::Scene& scene, double from, double to);
// Conservative union of each solid's slices over the closed W interval.
chamber::Scene sweep_passage(double from, double to);
}
