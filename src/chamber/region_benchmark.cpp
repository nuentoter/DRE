#include "damage_benchmark.hpp"
#include "dre/core.hpp"
#include "predicted_damage.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

#ifndef DRE_BUILD_TYPE
#define DRE_BUILD_TYPE "unknown"
#endif

namespace dre::chamber {
namespace {

struct Sample {
    double full_ns = 0, predict_ns = 0, region_ns = 0;
    std::size_t pixels = 0;
    Work full_work, region_work;
};

template<class Function>
double elapsed(Function run) {
    const auto start = Clock::now();
    run();
    return std::chrono::duration<double,std::nano>(Clock::now()-start).count();
}

bool same_depth(const Reference& a, const Reference& b) {
    const auto x = a.inverse_depth(), y = b.inverse_depth();
    return std::memcmp(x.data(),y.data(),x.size_bytes()) == 0;
}

} // namespace

void benchmark_regions(const Options& options, const Scene& scene, Reference& control) {
    const research::TileGrid grid(options.width, options.height, options.damage_edge);
    Reference persistent(grid.width,grid.height);
    std::vector<Sample> samples;
    samples.reserve(options.frames);
    std::uint64_t checksum = 14695981039346656037ull;
    auto previous = sample(options.scenario,options.tick);
    const auto rewind = [&] {
        previous = sample(options.scenario,options.tick);
        control.render(scene,previous,options.diagnostic);
        persistent.render(scene,previous,options.diagnostic);
    };
    const auto pass = [&](unsigned i) {
        const auto current = sample(options.scenario,options.tick+i+1);
        Sample measurement;
        const auto full = [&] {
            measurement.full_ns = elapsed([&] { measurement.full_work = control.render(scene,current,options.diagnostic); });
        };
        const auto partial = [&] {
            PixelRegion region;
            measurement.predict_ns = elapsed([&] {
                region = pixel_region(grid,predicted_damage(grid,scene,previous,current));
            });
            measurement.pixels = region.pixels();
            measurement.region_ns = elapsed([&] {
                measurement.region_work = persistent.render_region(scene,current,region,options.diagnostic);
            });
        };
        if (i%2 == 0) { full(); partial(); }
        else { partial(); full(); }
        if (!std::ranges::equal(control.pixels(),persistent.pixels()) || !same_depth(control,persistent))
            throw std::runtime_error("regional redraw differs in color or depth at tick " +
                                     std::to_string(options.tick+i+1));
        previous = current;
        return measurement;
    };
    if (options.warmup) {
        rewind();
        for (unsigned i = 0; i < options.warmup; ++i) pass(i);
    }
    rewind();
    for (unsigned i = 0; i < options.frames; ++i) {
        samples.push_back(pass(i));
        checksum = (checksum ^ image_checksum(control.pixels()))*1099511628211ull;
    }

    // Per-triangle profiling clocks perturb raster work. Collect phases in a separate replay.
    std::vector<RasterProfile> full_profiles, region_profiles;
    full_profiles.reserve(options.frames);
    region_profiles.reserve(options.frames);
    rewind();
    for (unsigned i = 0; i < options.frames; ++i) {
        const auto current = sample(options.scenario,options.tick+i+1);
        const auto region = pixel_region(grid,predicted_damage(grid,scene,previous,current));
        RasterProfile a, b;
        if (i%2 == 0) {
            control.render(scene,current,options.diagnostic,&a);
            persistent.render_region(scene,current,region,options.diagnostic,&b);
        } else {
            persistent.render_region(scene,current,region,options.diagnostic,&b);
            control.render(scene,current,options.diagnostic,&a);
        }
        full_profiles.push_back(a);
        region_profiles.push_back(b);
        previous = current;
    }

    if (!options.damage_trace.empty()) {
        std::ofstream out(options.damage_trace);
        out << "tick,region_pixels,full_ns,predict_ns,region_ns,full_samples_tested,region_samples_tested,"
               "full_clear_ns,full_geometry_ns,full_raster_ns,full_diagnostic_ns,"
               "region_clear_ns,region_geometry_ns,region_raster_ns,region_diagnostic_ns\n";
        const auto profile_values = [&](const RasterProfile& p) {
            out << ',' << p.clear_ns << ',' << p.geometry_ns << ',' << p.raster_ns << ',' << p.diagnostic_ns;
        };
        for (unsigned i = 0; i < samples.size(); ++i) {
            const auto& s = samples[i];
            out << options.tick+i+1 << ',' << s.pixels << ',' << s.full_ns << ',' << s.predict_ns << ','
                << s.region_ns << ',' << s.full_work.samples_tested << ',' << s.region_work.samples_tested;
            profile_values(full_profiles[i]);
            profile_values(region_profiles[i]);
            out << '\n';
        }
        out.close();
        if (!out) throw std::runtime_error("could not write regional redraw trace");
    }

    const auto quantile = [](const auto& series, auto fn, double p) {
        std::vector<double> values;
        values.reserve(series.size());
        for (const auto& value : series) values.push_back(fn(value));
        return percentile(std::move(values),p);
    };
    const auto stats = [&](auto fn) {
        for (const double p : {.5,.95,.99}) std::cout << ',' << quantile(samples,fn,p);
    };
    const auto phases = [&](const auto& profiles) {
        const auto median = [&](auto member) {
            std::cout << ',' << quantile(profiles,[=](const RasterProfile& p) { return p.*member; },.5);
        };
        median(&RasterProfile::clear_ns);
        median(&RasterProfile::geometry_ns);
        median(&RasterProfile::raster_ns);
        median(&RasterProfile::diagnostic_ns);
    };
    constexpr std::string_view views[]{"shaded","depth","wireframe"};
    const auto cpu = hardware();
    std::cout << "id,fixture,mode,view,width,height,edge,first_transition_tick,frames,warmup,seed,stress_objects,"
                 "color_error,depth_bit_mismatches,checksum,payload_bytes,"
                 "median_region_pixels,full_median_samples_tested,region_median_samples_tested,"
                 "full_median_ns,full_p95_ns,full_p99_ns,predict_median_ns,predict_p95_ns,predict_p99_ns,"
                 "region_median_ns,region_p95_ns,region_p99_ns,total_median_ns,total_p95_ns,total_p99_ns,"
                 "profile_full_median_clear_ns,profile_full_median_geometry_ns,profile_full_median_raster_ns,"
                 "profile_full_median_diagnostic_ns,profile_region_median_clear_ns,profile_region_median_geometry_ns,"
                 "profile_region_median_raster_ns,profile_region_median_diagnostic_ns,cpu,compiler,build\n"
              << std::setprecision(12) << "GFX-004,v1,TC-00" << static_cast<unsigned>(options.scenario)
              << ',' << views[static_cast<unsigned>(options.diagnostic)] << ',' << grid.width << ',' << grid.height
              << ',' << grid.edge << ',' << options.tick+1 << ',' << samples.size() << ',' << options.warmup
              << ',' << options.seed << ',' << (options.scenario == Scenario::stress ? options.objects : 0)
              << ",0,0," << checksum << ',' << scene.payload_bytes()+control.payload_bytes()+persistent.payload_bytes()
              << ',' << quantile(samples,[](const Sample& s) { return s.pixels; },.5)
              << ',' << quantile(samples,[](const Sample& s) { return s.full_work.samples_tested; },.5)
              << ',' << quantile(samples,[](const Sample& s) { return s.region_work.samples_tested; },.5);
    stats([](const Sample& s) { return s.full_ns; });
    stats([](const Sample& s) { return s.predict_ns; });
    stats([](const Sample& s) { return s.region_ns; });
    stats([](const Sample& s) { return s.predict_ns+s.region_ns; });
    phases(full_profiles);
    phases(region_profiles);
    std::cout << ',' << std::quoted(cpu.cpu) << ',' << std::quoted(__VERSION__)
              << ',' << std::quoted(DRE_BUILD_TYPE) << '\n';
    std::cout.flush();
    if (!std::cout) throw std::runtime_error("could not write regional redraw benchmark output");
}

} // namespace dre::chamber
