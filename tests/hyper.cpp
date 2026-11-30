#include "dre/hyper/geometry.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace {
using namespace dre::hyper;
void check(bool ok,const char* message) { if (!ok) throw std::runtime_error(message); }

template<unsigned N> void math() {
    Vector<N,long double> v{};
    v[0]=3; v[1]=4;
    check(magnitude(v)==5,"dimension-specific magnitude");
    Matrix<N,long double> identity{};
    for (unsigned i=0;i<N;++i) identity[i][i]=1;
    check(transform(identity,v)==v,"identity transform");
    check(std::abs(magnitude(*normalize(v))-1)<1e-14L,"normalization");
}
}

int main() try {
    math<2>(); math<3>(); math<4>(); math<5>(); math<6>(); math<7>(); math<8>();
    check(!normalize(Point{}),"zero vector normalization");
    check(!perspective(Point4{1,0,0,4},4.,.25),"eye plane rejection");
    check(!perspective(Point4{1,0,0,3.9},4.,.25),"near plane rejection");
    check(perspective(Point4{1,0,0,2},4.,.25)->at(0)==2,"perspective divide");
    const auto intersection=intersect(Point4{0,0,0,-1},Point4{2,0,0,1},Point4{0,0,0,1},0.);
    check(intersection && *intersection==Point4{1,0,0,0},"segment-plane intersection");
    Settings settings;
    constexpr unsigned planes[][2]{{0,1},{0,2},{1,2},{0,3},{1,3},{2,3}};
    for (unsigned i=0;i<6;++i) {
        settings.angles={};
        settings.angles[i]=std::numbers::pi/2;
        Point4 v{}; v[planes[i][0]]=1;
        const auto rotated=transformed(v,settings);
        check(std::abs(rotated[planes[i][1]]-1)<1e-12 && std::abs(magnitude(rotated)-1)<1e-12,"plane rotation");
    }
    check(std::abs(*sphere_section(5,4)-3)<1e-12 && !sphere_section(5,5.1),"analytic sphere slice");
    check(sphere_distance({0,0,3,4},5)==0,"hypersphere implicit equation");
    settings={};
    settings.w=.6;
    auto mesh=generate(settings);
    for (const auto& t : mesh.triangles)
        for (auto p : {t.a,t.b,t.c}) check(std::abs(magnitude(p)-.8)<1e-10,"sphere mesh radius");
    settings.kind=Kind::cube;
    const auto& cube=polytope(Kind::cube);
    check(cube.vertices.size()==16 && cube.edges.size()==32 && cube.faces.size()==24 &&
          cube.cells.size()==8,"complete tesseract incidence");
    check(generate(settings).triangles.size()==12,"unrotated tesseract section");
    check(generate(settings).intersections==32,"tesseract edge count");
    settings.w=1;
    check(generate(settings).triangles.size()==12,"coincident boundary slice");
    settings.w=1.2;
    check(generate(settings).triangles.empty(),"outside tesseract section");
    settings.w=.2;
    settings.angles={.2,.1,.3,.4,.7,.6};
    for (auto kind : {Kind::cube,Kind::simplex,Kind::sphere}) {
        settings.kind=kind;
        for (auto view : {View::section,View::orthographic,View::perspective}) {
            settings.view=view;
            check(!generate(settings).triangles.empty(),"functional provider and method");
        }
    }
    settings.kind=Kind::cube;
    settings.eye=.8;
    check(!generate(settings).triangles.empty(),"perspective near-plane clipping");
    settings.w=std::numeric_limits<double>::quiet_NaN();
    try { generate(settings); check(false,"accepted invalid input"); }
    catch (const std::invalid_argument&) {}
    settings={}; settings.kind=Kind::cube;
    Cache cache;
    const auto expected=generate(settings).triangles;
    check(cache.get(settings,true).triangles==expected,"cold cache geometry");
    check(cache.get(settings,true).triangles==expected && cache.hits==1,"warm cache geometry");
    settings.w=2;
    check(cache.get(settings,true).triangles.empty() && cache.invalidations==1,"slice mutation invalidation");
    cache.invalidate();
    check(cache.get(settings,true).triangles.empty() && cache.misses==3,"manual invalidation");
    check(cache.get(settings,false).triangles.empty() && cache.misses==4,"forced scalar control");
    settings.view=View::orthographic;
    const auto projection=cache.get(settings,true).triangles;
    settings.w=.73; settings.eye=8;
    check(cache.get(settings,true).triangles==projection && cache.hits==2,
          "orthographic cache used irrelevant dependencies");
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
