#pragma once
#include "dre/chamber/scene.hpp"
#include "dre/hyper/geometry.hpp"

namespace dre::hyper {
chamber::Scene make_chamber();
chamber::State chamber_state();
void append_mesh(chamber::Scene&, const Mesh&, Point origin = {0,2.05,7});
}

namespace dre::hyper {
inline constexpr double passage_w_limit = 1;
chamber::Scene make_passage(double w);
// Conservative union of each solid's slices over the closed W interval.
chamber::Scene sweep_passage(double from, double to);
}
