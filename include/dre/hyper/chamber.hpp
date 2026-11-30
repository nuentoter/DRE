#pragma once
#include "dre/chamber/scene.hpp"
#include "dre/hyper/geometry.hpp"

namespace dre::hyper {
chamber::Scene make_chamber();
chamber::State chamber_state();
void append_mesh(chamber::Scene&, const Mesh&, Point origin = {0,2.05,7});
}
