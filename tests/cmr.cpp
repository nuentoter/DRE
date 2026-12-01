#include "dre/cmr/renderer.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace {
using namespace dre::cmr;
constexpr double turn=2*std::numbers::pi;
void require(bool condition,const char* error) {
    if (!condition) throw std::runtime_error(error);
}
template<class Fn> void rejects(Fn fn) {
    try { fn(); } catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("invalid CMR input accepted");
}

void fields() {
    require(std::abs(wrap_phase(-.2)-(turn-.2))<1e-14,"negative phase wrap");
    require(std::abs(wrap_phase(3*turn+.2)-.2)<1e-14,"positive phase wrap");
    rejects([] { wrap_phase(std::numeric_limits<double>::infinity()); });
    FieldSettings s;
    s.count=32;
    s.frequency=3;
    auto f=compile({},s);
    constexpr Vec3 p{.6,.4,.77};
    const auto a=evaluate(f,p,.47,12.6,true,true);
    const auto b=evaluate(f,p,.47+4*turn,12.6,true,false);
    require(std::abs(a.value-b.value)<1e-13,"recurrence, truncation or periodic field mismatch");
    const auto difference=[&](Vec3 delta) {
        return (evaluate(f,p+delta,.47,12.6).value-evaluate(f,p-delta,.47,12.6).value)/2e-6;
    };
    require(std::abs(a.gradient.x-difference({1e-6,0,0}))<1e-8 &&
            std::abs(a.gradient.y-difference({0,1e-6,0}))<1e-8 &&
            std::abs(a.gradient.z-difference({0,0,1e-6}))<1e-8,"analytic gradient mismatch");

    s.reduction=Reduction::average;
    s.deformation=.7;
    f=compile({},s);
    require(f.count==0 && std::abs(evaluate(f,{1+.55*.7,0,0},0,32).value)<1e-14,"average baseline metric sphere");
    require(metric_length_squared(s,{1,2,3},.4)>0 && metric_length_squared(s,{},0)==0,
            "structured metric is not positive definite");
    s.coupling=0;
    const auto uncoupled=metric_length_squared(s,{1,2,3},-1);
    require(uncoupled==metric_length_squared(s,{1,2,3},1),"zero coupling still mixes coordinates");
    s.radius=0;
    rejects([&]{ compile({},s); });
    s.radius=1;
    s.deformation=std::numeric_limits<double>::quiet_NaN();
    rejects([&]{ compile({},s); });
}

void phase_table() {
    FieldSettings parameters;
    parameters.count=24;
    parameters.reduction=Reduction::fixed;
    const auto field=compile({},parameters);
    const PhaseTable table(parameters.count);
    for (int i=-4000;i<=4000;++i) {
        const double phase=i*16.378193;
        const auto cached=table.lookup(phase);
        const auto exact=evaluate(field,{},phase,parameters.count).contribution/field.amplitude;
        require(cached && std::abs(*cached-exact)<=table.error_bound(),"phase interpolation escaped its bound");
    }
    require(!table.lookup(std::numeric_limits<double>::infinity()) && !table.lookup(65537),
            "unsupported phase must use the exact evaluator");

    parameters.reduction=Reduction::coupled;
    const auto spatial=compile({},parameters);
    const auto detail=trace_detail(spatial,parameters.count,false);
    const Ray ray{{.3,0,-4},{0,0,1}};
    const auto traced=intersect(spatial,ray,0,10,.4,detail,160,.002,true,false,false,
                                ContactMode::residual,&table);
    const auto exact=intersect(spatial,ray,0,10,.4,detail,160,.002,true,false);
    require(traced.phase_steps>0 && traced.evaluations>traced.phase_steps &&
            traced.hit && exact.hit && traced.residual<=.002 &&
            std::abs(traced.distance-exact.distance)<.003,"phase table changed the fixture hit");
}

void rays() {
    FieldSettings s;
    s.count=0;
    auto f=compile({},s);
    auto sample=intersect(f,{{0,0,-5},{0,0,1}},0,10,0,0,100,1e-5);
    require(sample.hit && sample.distance==4,"analytic sphere entry");
    sample=intersect(f,{{0,0,0},{1,0,0}},0,10,0,0,100,1e-5);
    require(sample.hit && sample.distance==1,"analytic sphere exit from inside");
    sample=intersect(f,{{1,0,-5},{0,0,1}},0,10,0,0,100,1e-5);
    require(sample.hit && sample.distance==5,"analytic tangent");
    require(!intersect(f,{{0,0,-5},{0,0,1}},0,3.99,0,0,100,1e-5).hit,"far clipping");
    const Ray grazing{{.995,0,-5},{0,0,1}};
    const auto detail=trace_detail(f,0,false);
    const auto capped=intersect(f,grazing,0,10,0,detail,8,1e-5,false,false);
    const auto retry=intersect(f,grazing,0,10,0,detail,8,1e-5,false,false,true);
    const auto extended=intersect(f,grazing,0,10,0,detail,104,1e-5,false,false);
    require(capped.exhausted && !capped.hit && retry.retried && retry.hit && !retry.exhausted &&
            retry.distance==extended.distance && retry.evaluations==extended.evaluations,
            "grazing retry failed to resume the same conservative sequence");
    const Ray miss{{.7072,.7072,-5},{0,0,1}};
    const auto grazing_miss=intersect(f,miss,0,10,0,detail,8,1e-5,false,false,true);
    require(grazing_miss.retried && !grazing_miss.hit,
            "grazing retry falsely reported a hit");
    const Ray near_miss{{.7074,.7074,-5},{0,0,1}};
    const auto loose=intersect(f,near_miss,0,10,0,detail,64,.002,false,false,true);
    const auto strict=intersect(f,near_miss,0,10,0,detail,64,.002,false,false,true,ContactMode::slope);
    require(loose.hit && !strict.hit,"slope-aware contact accepted a known sphere near miss");
    const auto refine=intersect(f,near_miss,0,10,0,detail,64,.002,false,false,true,ContactMode::refine);
    require(refine.hit && refine.contact_fallback && refine.distance==loose.distance,
            "contact refinement discarded the original hit at its step limit");
    const Ray shallow_hit{{.98,0,-5},{0,0,1}};
    const auto loose_hit=intersect(f,shallow_hit,0,10,0,detail,64,.002,false,false,true);
    const auto strict_hit=intersect(f,shallow_hit,0,10,0,detail,64,.002,false,false,true,ContactMode::slope);
    const auto exact=5-std::sqrt(1-.98*.98);
    require(loose_hit.hit && strict_hit.hit && std::abs(strict_hit.distance-exact)<
            std::abs(loose_hit.distance-exact),"slope-aware contact lost shallow sphere depth");
    Primitive cube;
    cube.shape=Shape::box;
    f=compile(cube,s);
    require(!intersect(f,{{1.01,0,-5},{0,0,1}},0,10,0,0,100,1e-5).hit,"box slab miss");
    s.count=5;
    s.deformation=.3;
    f=compile({},s);
    for (int i=-8;i<=8;++i) {
        const Ray ray{{i*.075,.25,-4},{0,0,1}};
        sample=intersect(f,ray,0,10,.2,s.count,256,.0001);
        require(sample.hit && sample.residual<=.0001,"bounded harmonic traversal lost a crossing");
        const auto local=intersect(f,ray,0,10,.2,s.count,256,.0001,true,true);
        require(local.hit && std::abs(local.distance-sample.distance)<1e-10 &&
                local.evaluations==sample.evaluations,"local-space traversal diverged from the control");
        double prior=evaluate(f,ray.origin,.2,s.count).value;
        for (int k=1;k<sample.distance*1000;++k) {
            const double next=evaluate(f,ray.origin+ray.direction*(k*.001),.2,s.count).value;
            require(next*prior>=0,"bounded traversal missed an earlier crossing");
            prior=next;
        }
    }
    const auto active=trace_detail(f,1.5,true);
    require(active.count==1.5 && std::abs(active.harmonic_derivative-s.amplitude*1.25)<1e-15,
            "fractional harmonic derivative bound");
    require(trace_detail(f,s.count,true).harmonic_derivative==f.harmonic_derivative &&
            trace_detail(f,0,true).harmonic_derivative==0,"active bound endpoints");
    const Ray center_ray{{0,0,-4},{0,0,1}};
    const auto tighter=intersect(f,center_ray,0,10,.2,active,256,1e-6,true,false);
    const auto baseline=intersect(f,center_ray,0,10,.2,1.5,256,1e-6);
    require(tighter.hit && baseline.hit && std::abs(tighter.distance-baseline.distance)<1e-5 &&
            tighter.evaluations<=baseline.evaluations,"active bound changed the crossing or added steps");
    require(intersect(f,{{0,0,-5},{0,0,1}},0,10,0,s.count,1,1e-6).exhausted,
            "iteration failure was not reported");
    rejects([&]{ intersect(f,{{0,0,-5},{0,0,2}},0,10,0,0,100,1e-5); });
}

void renderer() {
    Renderer renderer;
    Settings s;
    s.threads=1;
    constexpr unsigned width=80,height=48;
    std::vector<std::uint32_t> a(width*height),b(a.size());
    std::vector<float> depth(a.size());
    auto stats=renderer.render(a,width,height,camera(0),s,0,depth);
    require(!stats.cache_hit && stats.hits>100 && stats.field_evaluations>stats.hits,"invalid first frame metrics");
    s.threads=3;
    stats=renderer.render(b,width,height,camera(0),s,0);
    require(stats.cache_hit && a==b,"multithreaded playback differs");
    s.cache=false;
    stats=renderer.render(b,width,height,camera(0),s,0);
    require(!stats.cache_hit && a==b,"cache control changed image");
    s.field.amplitude=0;
    stats=renderer.render(b,width,height,camera(0),s,0);
    require(stats.harmonics==0 && a!=b,"amplitude change did not invalidate scene");
    s={};
    for (unsigned i=0;i<scenes().size();++i) {
        s.scene=i;
        stats=renderer.render(b,width,height,camera(i),s,0);
        require(stats.hits>100,"empty CMR gallery");
    }
    s.scene=6;
    s.geodesic=true;
    stats=renderer.render(b,width,height,camera(6),s,0);
    require(stats.geodesic_segments>=stats.rays,"missing geodesic telemetry");
    s={};
    s.scene=1;
    s.field.count=16;
    s.field.reduction=Reduction::time;
    auto alternate=s;
    alternate.fold_phase=false;
    std::vector<float> comparison_depth(depth.size());
    for (double tick:{0.,.41,.92}) {
        auto folded=renderer.render(a,width,height,camera(1),s,tick,depth);
        auto full=renderer.render(b,width,height,camera(1),alternate,tick,comparison_depth);
        require(a==b && depth==comparison_depth && folded.field_evaluations==full.field_evaluations+1,
                "folded phase changed the animated image or did not account for preparation");
    }
    s.threads=0;
    rejects([&]{ renderer.render(b,width,height,camera(0),s,0); });
    auto bad=camera(0);
    bad.pitch=std::numeric_limits<double>::infinity();
    s.threads=1;
    rejects([&]{ renderer.render(b,width,height,bad,s,0); });
}
}

int main() {
    try {
        fields();
        phase_table();
        rays();
        renderer();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
