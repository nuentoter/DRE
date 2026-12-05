#include "dre/hyper/chamber.hpp"

#include <algorithm>
#include <stdexcept>

namespace dre::hyper {
namespace {
using chamber::Box;
using chamber::Color;
using chamber::Vec3;

// Inverse shear maps world (x,y,z,w) to (x - drift*w,y,z,w).
// Each solid is a Cartesian product in these coordinates.
struct Solid {
    Vec3 center, half;
    double first, last, drift;
    Color color;
    bool solid = true;
};

constexpr Color shell{58,72,89}, west{60,155,187}, east{176,99,70};
constexpr Solid layout[]{
    {{0,-.22,6},{5,.22,7},-1,1,0,{45,57,64}},
    {{0,4.65,6},{5,.15,7},-1,1,0,shell},
    {{-5,2.25,6},{.15,2.25,7},-1,1,0,shell},
    {{5,2.25,6},{.15,2.25,7},-1,1,0,shell},
    {{0,2.25,-1},{5,2.25,.15},-1,1,0,shell},
    {{0,2.25,13},{5,2.25,.15},-1,1,0,shell},
    {{-4.75,2.25,5},{.50,2.25,.24},-1,1,0,west},
    {{4.75,2.25,5},{.50,2.25,.24},-1,1,0,west},
    {{-4.75,2.25,9},{.50,2.25,.24},-1,1,0,east},
    {{4.75,2.25,9},{.50,2.25,.24},-1,1,0,east},
    // Two moving jambs per partition. Their openings slide in opposite directions.
    {{-3.05,2.25,5},{2,2.25,.23},-1,1,.75,west},
    {{3.05,2.25,5},{2,2.25,.23},-1,1,.75,west},
    {{-3.05,2.25,9},{2,2.25,.23},-1,1,-.75,east},
    {{3.05,2.25,9},{2,2.25,.23},-1,1,-.75,east},
    // These volumes end in W, so one aperture opens as the other closes.
    {{0,1.32,5},{1.06,1.32,.24},-1,.30,.75,west},
    {{0,1.32,9},{1.06,1.32,.24},-.30,1,-.75,east},
    {{0,3.56,5},{1.08,.94,.24},-1,1,.75,west},
    {{0,3.56,9},{1.08,.94,.24},-1,1,-.75,east},
    {{0,.025,11.7},{1.50,.025,.83},-1,1,0,{52,138,112},false},
};

void section(chamber::Scene& scene, double from, double to) {
    if (!std::isfinite(from) || !std::isfinite(to) ||
        std::abs(from)>passage_w_limit || std::abs(to)>passage_w_limit)
        throw std::invalid_argument("passage W must be within [-1,1]");
    const auto [begin,end]=std::minmax(from,to);
    scene.boxes.clear();
    scene.stationary={{-2,3.8,3},{220,236,255},1.5};
    scene.boxes.reserve(std::size(layout));
    for (const auto& object : layout) {
        const double first=std::max(begin,object.first), last=std::min(end,object.last);
        if (first>last) continue;
        auto center=object.center, half=object.half;
        center.x+=object.drift*(first+last)*.5;
        half.x+=std::abs(object.drift)*(last-first)*.5;
        scene.boxes.push_back(Box{center,half,object.color,0,false,!object.solid,object.solid});
    }
}
} // namespace

void update_passage(chamber::Scene& scene,double w) { section(scene,w,w); }
void update_passage_sweep(chamber::Scene& scene,double from,double to) { section(scene,from,to); }
chamber::Scene make_passage(double w) {
    chamber::Scene scene;
    update_passage(scene,w);
    return scene;
}
chamber::Scene sweep_passage(double from,double to) {
    chamber::Scene scene;
    update_passage_sweep(scene,from,to);
    return scene;
}
} // namespace dre::hyper
