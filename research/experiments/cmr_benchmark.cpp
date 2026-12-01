#include "dre/cmr/renderer.hpp"
#include "cmr_contact_audit.hpp"
#include "dre/chamber/reference.hpp"
#include "dre/core.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <sys/utsname.h>

namespace {
using namespace dre;
struct Case { std::string_view name; cmr::Settings settings; unsigned control; bool moving = false; };
struct Measures {
    double color{}, depth{}, max_depth{};
    std::size_t misses{};
    unsigned max_color{};
    double temporal{};
};

unsigned number(char* text,unsigned low,unsigned high) {
    const std::string_view digits(text);
    unsigned value=0;
    const auto result=std::from_chars(digits.data(),digits.data()+digits.size(),value);
    if (result.ec!=std::errc{} || result.ptr!=digits.data()+digits.size() || value<low || value>high)
        throw std::invalid_argument("invalid CMR benchmark number");
    return value;
}

std::vector<Case> cases(std::string_view subset) {
    std::vector<Case> suite;
    const auto pair=[&](std::string_view baseline,std::string_view candidate,
                        cmr::Settings a, cmr::Settings b) {
        unsigned index=suite.size();
        suite.push_back({baseline,a,index});
        suite.push_back({candidate,b,index});
    };
    cmr::Settings a,b;
    if (subset=="--local") {
        a.local_trace=false;
        b.local_trace=true;
        a.threads=b.threads=1;
        pair("sphere_world","sphere_local",a,b);
        a=b={};
        a.local_trace=false;
        b.local_trace=true;
        a.field.count=b.field.count=16;
        a.field.deformation=b.field.deformation=.55;
        a.scene=b.scene=4;
        a.animation=b.animation=true;
        pair("living_world","living_local",a,b);
        a=b={};
        a.local_trace=false;
        b.local_trace=true;
        a.scene=b.scene=7;
        a.lod=b.lod=true;
        a.field.count=b.field.count=24;
        a.field.spatial=b.field.spatial=6;
        pair("lod_world","lod_local",a,b);
        return suite;
    }
    if (subset=="--phase-table") {
        for (const unsigned harmonics:{4u,24u}) {
            a={};
            a.scene=harmonics==4 ? 0 : 7;
            a.animation=true;
            a.field.count=harmonics;
            a.iterations=160;
            const auto control=static_cast<unsigned>(suite.size());
            suite.push_back({harmonics==4 ? "sphere_recurrence" : "gallery_recurrence",a,control,true});
            a.phase_table=true;
            suite.push_back({harmonics==4 ? "sphere_phase_table" : "gallery_phase_table",a,control,true});
        }
        return suite;
    }
    if (subset=="--grazing") {
        for (const auto scene:{7u,1u}) {
            a={};
            a.scene=scene;
            a.animation=true;
            a.field.count=24;
            a.field.spatial=6;
            const auto control=static_cast<unsigned>(suite.size());
            a.iterations=256;
            suite.push_back({scene==7 ? "gallery_reference" : "cube_reference",a,control,true});
            a.iterations=64;
            suite.push_back({scene==7 ? "gallery_64" : "cube_64",a,control,true});
            a.grazing_retry=true;
            suite.push_back({scene==7 ? "gallery_retry" : "cube_retry",a,control,true});
        }
        return suite;
    }
    if (subset=="--detail") {
        a.scene=b.scene=7;
        a.animation=b.animation=true;
        a.field.count=b.field.count=24;
        a.field.spatial=b.field.spatial=6;
        a.iterations=b.iterations=160;
        const auto add=[&](std::string_view name,cmr::Settings s,unsigned control) {
            suite.push_back({name,s,control,true});
        };
        add("gallery_full",a,0);
        b.lod=true;
        add("gallery_lod",b,0);
        add("gallery_lod_bound_control",b,2);
        b.active_bound=true;
        add("gallery_lod_active_bound",b,2);
        b.active_bound=false;
        b.finer_lod=true;
        add("gallery_lod_fine",b,0);
        return suite;
    }
    if (subset=="--constant") {
        a.threads=b.threads=1;
        a.field.count=b.field.count=16;
        a.field.reduction=b.field.reduction=cmr::Reduction::fixed;
        a.fold_phase=false;
        pair("fixed_sphere_samples","fixed_sphere_folded",a,b);
        a.scene=b.scene=1;
        a.field.reduction=b.field.reduction=cmr::Reduction::time;
        a.animation=b.animation=true;
        pair("animated_cube_samples","animated_cube_folded",a,b);
        return suite;
    }
    a.threads=b.threads=1;
    a.field.count=b.field.count=16;
    a.compiled=false;
    pair("harmonic_trig","harmonic_recurrence",a,b);

    a=b={};
    a.scene=b.scene=3;
    a.repetitions=b.repetitions=32;
    a.cache=false;
    pair("corridor_rebuild","corridor_cache",a,b);

    a=b={};
    a.scene=b.scene=4;
    a.field.count=b.field.count=12;
    a.animation=b.animation=true;
    a.shared_sample=false;
    pair("material_resample","material_reuse",a,b);

    a=b={};
    a.scene=b.scene=7;
    a.field.count=b.field.count=24;
    a.field.spatial=b.field.spatial=6;
    b.lod=true;
    pair("lod_full","lod_filtered",a,b);

    a=b={};
    a.scene=b.scene=6;
    b.field.deformation=.6;
    pair("metric_identity","metric_anisotropic",a,b);

    a=b={};
    a.scene=b.scene=6;
    b.geodesic=true;
    b.geodesic_steps=192;
    pair("metric_straight","metric_curved",a,b);

    a=b={};
    a.scene=b.scene=5;
    a.repetitions=b.repetitions=32;
    a.threads=1;
    b.threads=4;
    pair("city_one_worker","city_four_workers",a,b);

    a={};
    a.scene=9;
    suite.push_back({"box_scene_cmr",a,static_cast<unsigned>(suite.size())});
    return suite;
}

chamber::Camera pose_at(const Case& test,unsigned frame) {
    auto pose=cmr::camera(test.settings.scene);
    if (test.moving) {
        pose.position.x+=.15*std::sin(frame*.09);
        pose.position.z+=.25*std::sin(frame*.12);
        pose.yaw+=.04*std::sin(frame*.07);
    }
    return pose;
}

Measures error(std::span<const std::uint32_t> control,std::span<const std::uint32_t> image,
               std::span<const float> ref_depth,std::span<const float> depth,
               std::span<const std::uint32_t> prior_control={},std::span<const std::uint32_t> prior_image={}) {
    Measures values;
    unsigned comparable=0;
    for (std::size_t i=0;i<image.size();++i) {
        for (const auto shift:{0,8,16}) {
            const auto channel=[shift](std::uint32_t p){ return int((p>>shift)&255); };
            const int delta=channel(image[i])-channel(control[i]);
            values.color+=std::abs(delta);
            values.max_color=std::max(values.max_color,unsigned(std::abs(delta)));
            if (!prior_image.empty())
                values.temporal+=std::abs(delta-(channel(prior_image[i])-channel(prior_control[i])));
        }
        values.misses+=(ref_depth[i]==0)!=(depth[i]==0);
        if (ref_depth[i]==0 || depth[i]==0) continue;
        const double deviation=std::abs(double(ref_depth[i])-depth[i]);
        values.depth+=deviation;
        values.max_depth=std::max(values.max_depth,deviation);
        ++comparable;
    }
    values.color/=3*image.size();
    values.temporal/=3*image.size();
    if (comparable) values.depth/=comparable;
    return values;
}
std::string_view build() { return DRE_BUILD_TYPE; }
}

int main(int argc,char** argv) {
    try {
        const std::string_view subset=argc==6 ? argv[5] : "";
        if (argc!=1 && argc!=5 && subset!="--local" && subset!="--constant" && subset!="--detail" && subset!="--grazing" && subset!="--contact" && subset!="--phase-table")
            throw std::invalid_argument("usage: dre_cmr_bench [width height frames warmup [--local|--constant|--detail|--grazing|--contact|--phase-table]]");
        const bool audit=subset=="--detail" || subset=="--grazing" || subset=="--phase-table";
        const bool supplied=argc>=5;
        const unsigned width=supplied ? number(argv[1],16,1920) : 160;
        const unsigned height=supplied ? number(argv[2],16,1080) : 90;
        const unsigned frames=supplied ? number(argv[3],1,120) : 16;
        const unsigned warmup=supplied ? number(argv[4],0,30) : 4;
        if (subset=="--contact") {
            if (width>64 || height>64) throw std::invalid_argument("contact audit grid is limited to 64x64");
            cmr::audit::run(width,height,frames,warmup,build());
            return 0;
        }
        const auto machine=hardware();
        utsname system{};
        uname(&system);
        const auto suite=cases(subset);
        std::vector<std::uint32_t> pixels(std::size_t(width)*height), control(pixels.size());
        std::vector<float> depth(pixels.size()),ref_depth(pixels.size());
        std::cout<<"case,width,height,frames,warmup,workers,median_ms,p95_ms,p99_ms,render_median_ms,"
                    "compile_median_ms,scene_bytes,cache_bytes,field_evals,max_evals_per_ray,"
                    "harmonics,max_lod,cache_hits,exhausted,curve_segments,curve_worker_ms,max_residual,"
                    "rgb_mae,inv_depth_mae,inv_depth_max_error,coverage_disagreements,checksum,cpu,logical_threads,ram,os,compiler,build";
        if (audit) std::cout<<",max_rgb_error,temporal_rgb_error";
        if (subset=="--grazing") std::cout<<",retries,recovered_queries";
        if (subset=="--phase-table") std::cout<<",phase_steps,cold_compile_ms";
        std::cout<<'\n';
        chamber::Scene raster_scene;
        for (const auto& p:cmr::make_scene(9,12))
            raster_scene.boxes.push_back({p.center,p.half,p.color});
        raster_scene.stationary={{-3,8,1},{255,255,255},.9};
        chamber::State raster_state;
        raster_state.camera=cmr::camera(9);
        chamber::Reference reference(width,height);
        std::cout<<std::setprecision(10);
        for (unsigned c=0;c<suite.size()+unsigned(subset.empty());++c) {
            const bool raster=c==suite.size();
            const auto& test=suite[std::min<std::size_t>(c,suite.size()-1)];
            std::vector<std::uint32_t> prior_control,prior_image;
            cmr::Renderer renderer, oracle;
            double cold_compile=0;
            for (unsigned i=0;i<warmup;++i) {
                if (raster) reference.render(raster_scene,raster_state);
                else {
                    const auto warmed=renderer.render(pixels,width,height,pose_at(test,i),test.settings,
                                                        test.settings.animation ? double(i)/30 : 0,depth);
                    if (i==0) cold_compile=warmed.compile_ms;
                }
            }
            std::vector<double> total, render_time, compile;
            std::uint64_t evaluations=0, hits=0, exhausted=0, segments=0, maximum_evaluations=0;
            std::uint64_t checksum=14695981039346656037ull;
            std::uint64_t retries=0, recovered=0, phase_steps=0;
            double residual=0, curve_ms=0;
            unsigned max_lod=0, harmonics=0;
            std::size_t scene_bytes=raster_scene.payload_bytes(), cache_bytes=reference.payload_bytes();
            Measures image_error;
            for (unsigned i=0;i<frames;++i) {
                const auto pose=pose_at(test,i);
                const double seconds=test.settings.animation ? double(i)/30 : 0;
                const auto start=Clock::now();
                cmr::Stats stats;
                if (raster) reference.render(raster_scene,raster_state);
                else stats=renderer.render(pixels,width,height,pose,test.settings,seconds,depth);
                const auto duration=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
                total.push_back(duration);
                render_time.push_back(raster ? duration : stats.render_ms);
                compile.push_back(stats.compile_ms);
                if (raster) {
                    std::ranges::copy(reference.pixels(),pixels.begin());
                    std::ranges::copy(reference.inverse_depth(),depth.begin());
                } else {
                    scene_bytes=stats.scene_bytes;
                    cache_bytes=stats.cache_bytes+pixels.size()*sizeof(pixels[0])+depth.size()*sizeof(depth[0]);
                }
                evaluations+=stats.field_evaluations;
                maximum_evaluations=std::max(maximum_evaluations,stats.max_evaluations);
                hits+=stats.cache_hit;
                exhausted+=stats.exhausted;
                retries+=stats.retries;
                phase_steps+=stats.phase_steps;
                recovered+=stats.recovered_queries;
                segments+=stats.geodesic_segments;
                curve_ms+=stats.curve_worker_ms;
                residual=std::max(residual,stats.max_residual);
                harmonics=std::max(harmonics,stats.harmonics);
                max_lod=std::max(max_lod,stats.max_lod);
                checksum=(checksum^chamber::image_checksum(pixels))*1099511628211ull;
                if (raster || test.control!=c) {
                    // Re-render the control and compare outside the timed pass.
                    oracle.render(control,width,height,pose,suite[test.control].settings,seconds,ref_depth);
                    const auto comparison=error(control,pixels,ref_depth,depth,prior_control,prior_image);
                    if (audit) {
                        prior_control=control;
                        prior_image=pixels;
                        image_error.max_color=std::max(image_error.max_color,comparison.max_color);
                        if (i>0) image_error.temporal+=comparison.temporal/(frames-1);
                    }
                    image_error.color+=comparison.color/frames;
                    image_error.depth+=comparison.depth/frames;
                    image_error.max_depth=std::max(image_error.max_depth,comparison.max_depth);
                    image_error.misses+=comparison.misses;
                }
            }
            std::cout<<(raster ? "box_scene_raster" : test.name)<<','<<width<<','<<height<<','<<frames<<','<<warmup<<','
                     <<(raster ? 1 : test.settings.threads)<<','<<percentile(total,.5)<<','<<percentile(total,.95)<<','
                     <<percentile(total,.99)<<','<<percentile(render_time,.5)<<','<<percentile(compile,.5)<<','
                     <<scene_bytes<<','<<cache_bytes<<','<<evaluations<<','<<maximum_evaluations<<','<<harmonics<<','
                     <<max_lod<<','<<hits<<','<<exhausted<<','<<segments<<','<<curve_ms<<','<<residual<<','<<image_error.color<<','
                     <<image_error.depth<<','<<image_error.max_depth<<','<<image_error.misses<<','<<checksum<<','
                     <<std::quoted(machine.cpu)<<','<<machine.threads<<','<<machine.ram_bytes<<','
                     <<std::quoted(std::string(system.sysname)+" "+system.release)<<','
                     <<std::quoted(__VERSION__)<<','<<build();
            if (audit) std::cout<<','<<image_error.max_color<<','<<image_error.temporal;
            if (subset=="--grazing") std::cout<<','<<retries<<','<<recovered;
            if (subset=="--phase-table") std::cout<<','<<phase_steps<<','<<cold_compile;
            std::cout<<'\n';
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
