#include "damage_benchmark.hpp"
#include "dre/core.hpp"
#include "image_damage.hpp"
#include "predicted_damage.hpp"

#include <algorithm>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <sys/utsname.h>

#ifndef DRE_BUILD_TYPE
#define DRE_BUILD_TYPE "unknown"
#endif

namespace dre::chamber {
namespace {

struct Observation {
    double render, full_copy, discover, dirty_copy;
    std::size_t dirty_tiles, dirty_pixels;
    std::uint64_t checksum;
    double predict, predicted_copy;
    std::size_t predicted_tiles, extra_tiles;
};

double milliseconds(Clock::duration elapsed) {
    return std::chrono::duration<double,std::milli>(elapsed).count();
}

template<class Function>
double measure(Function run) {
    const auto start = Clock::now();
    run();
    return milliseconds(Clock::now()-start);
}

double quantile(const std::vector<Observation>& frames, auto value, double fraction) {
    std::vector<double> values;
    values.reserve(frames.size());
    for (const auto& frame : frames) values.push_back(std::invoke(value,frame));
    return percentile(std::move(values),fraction);
}

void trace(const std::string& path, std::uint64_t start_tick, const std::vector<Observation>& frames, bool prediction) {
    std::ofstream out(path);
    out << "tick,dirty_tiles,copied_pixels,render_ms,full_copy_ms,discover_ms,dirty_copy_ms,checksum";
    if (prediction) out << ",predicted_tiles,extra_tiles,predict_ms,predicted_copy_ms";
    out << '\n' << std::setprecision(10);
    for (const auto& f : frames) {
        out << ++start_tick << ',' << f.dirty_tiles << ',' << f.dirty_pixels << ',' << f.render << ','
            << f.full_copy << ',' << f.discover << ',' << f.dirty_copy << ',' << f.checksum;
        if (prediction) out << ',' << f.predicted_tiles << ',' << f.extra_tiles << ',' << f.predict << ',' << f.predicted_copy;
        out << '\n';
    }
    out.close();
    if (!out) throw std::runtime_error("could not write damage trace");
}

} // namespace

void benchmark_damage(const Options& options, const Scene& scene, Reference& renderer) {
    const research::TileGrid grid(options.width, options.height, options.damage_edge);
    research::ImageDamage damage(grid);
    std::vector<std::uint32_t> full(grid.pixels()), persistent(grid.pixels());
    std::vector<std::uint32_t> predicted(options.predict_damage ? grid.pixels() : 0);
    State previous;
    std::vector<Observation> frames;
    frames.reserve(options.frames);
    std::uint64_t checksum = 14695981039346656037ull;
    const auto rewind = [&] {
        previous = sample(options.scenario,options.tick);
        renderer.render(scene,previous,options.diagnostic);
        std::ranges::copy(renderer.pixels(),persistent.begin());
        if (options.predict_damage) std::ranges::copy(renderer.pixels(),predicted.begin());
    };
    const auto transition = [&](unsigned i) {
        const auto state = sample(options.scenario,options.tick+i+1);
        Observation f{};
        f.render = measure([&] { renderer.render(scene,state,options.diagnostic); });
        const auto current = renderer.pixels();
        const auto control = [&] {
            f.full_copy = measure([&] { std::ranges::copy(current,full.begin()); });
        };
        const auto candidate = [&] {
            f.discover = measure([&] { damage.discover(persistent,current); });
            f.dirty_copy = measure([&] { damage.copy_dirty(current,persistent); });
        };
        TileRegion region;
        const auto predict = [&] {
            f.predict = measure([&] { region = predicted_damage(grid,scene,previous,state); });
            f.predicted_copy = measure([&] { copy_region(grid,region,current,predicted); });
        };
        if (options.predict_damage) {
            switch (i%3) {
                case 0: control(); candidate(); predict(); break;
                case 1: candidate(); predict(); control(); break;
                case 2: predict(); control(); candidate(); break;
            }
            if (!std::ranges::all_of(damage.tiles(),[&](auto tile) { return region.covers(tile,grid.columns); }))
                throw std::runtime_error("predicted damage missed an exact tile at tick " +
                                         std::to_string(options.tick+i+1));
            if (predicted != full) throw std::runtime_error("predicted output differs from full image");
            f.predicted_tiles = region.tiles();
            f.extra_tiles = region.tiles()-damage.tiles().size();
        } else if (i%2 == 0) { control(); candidate(); }
        else { candidate(); control(); }
        previous = state;
        if (full != persistent)
            throw std::runtime_error("damage update differs from full image at tick " +
                                     std::to_string(options.tick+i+1));
        f.dirty_tiles = damage.tiles().size();
        f.dirty_pixels = damage.covered_pixels();
        f.checksum = image_checksum(current);
        return f;
    };
    if (options.warmup) {
        rewind();
        for (unsigned i = 0; i < options.warmup; ++i) transition(i);
    }
    rewind();
    for (unsigned i = 0; i < options.frames; ++i) {
        const auto f = transition(i);
        checksum = (checksum ^ f.checksum)*1099511628211ull;
        frames.push_back(f);
    }
    if (!options.damage_trace.empty()) trace(options.damage_trace,options.tick,frames,options.predict_damage);

    const auto cpu = hardware();
    utsname system{};
    uname(&system);
    constexpr std::string_view views[]{"shaded","depth","wireframe"};
    const auto zero_frames = std::ranges::count_if(frames,[](const auto& f) { return f.dirty_tiles == 0; });
    const auto max_tiles = std::ranges::max_element(frames,{},&Observation::dirty_tiles)->dirty_tiles;
    const auto stats = [&](auto value) {
        for (const double p : {.5,.95,.99}) std::cout << ',' << quantile(frames,value,p);
    };
    std::cout << "id,fixture,mode,view,width,height,edge,first_transition_tick,frames,warmup,seed,stress_objects,"
                 "tiles,zero_frames,median_dirty_tiles,p95_dirty_tiles,max_dirty_tiles,median_copied_pixels,"
                 "max_abs_channel_error,checksum,payload_bytes,full_output_bytes,dirty_output_bytes,damage_list_bytes,"
                 "render_median_ms,render_p95_ms,render_p99_ms,"
                 "full_copy_median_ms,full_copy_p95_ms,full_copy_p99_ms,"
                 "discover_median_ms,discover_p95_ms,discover_p99_ms,"
                 "dirty_copy_median_ms,dirty_copy_p95_ms,dirty_copy_p99_ms,"
                 "dirty_total_median_ms,dirty_total_p95_ms,dirty_total_p99_ms,cpu,os,compiler,build";
    if (options.predict_damage)
        std::cout << ",median_predicted_tiles,median_extra_tiles,missed_tiles,"
                     "predict_median_ms,predict_p95_ms,predict_p99_ms,"
                     "predicted_copy_median_ms,predicted_copy_p95_ms,predicted_copy_p99_ms,"
                     "predicted_total_median_ms,predicted_total_p95_ms,predicted_total_p99_ms";
    std::cout << '\n' << std::setprecision(10)
              << (options.predict_damage ? "GFX-003" : "GFX-002") << ",v1,TC-00"
              << static_cast<unsigned>(options.scenario)
              << ',' << views[static_cast<unsigned>(options.diagnostic)]
              << ',' << grid.width << ',' << grid.height << ',' << grid.edge << ',' << options.tick+1
              << ',' << frames.size() << ',' << options.warmup << ',' << options.seed << ','
              << (options.scenario == Scenario::stress ? options.objects : 0) << ',' << grid.tiles() << ',' << zero_frames
              << ',' << quantile(frames,&Observation::dirty_tiles,.5)
              << ',' << quantile(frames,&Observation::dirty_tiles,.95)
              << ',' << max_tiles << ',' << quantile(frames,&Observation::dirty_pixels,.5) << ",0," << checksum
              << ',' << scene.payload_bytes()+renderer.payload_bytes()+damage.payload_bytes()+
                        (full.capacity()+persistent.capacity()+predicted.capacity())*sizeof(full[0])
              << ',' << full.capacity()*sizeof(full[0]) << ',' << persistent.capacity()*sizeof(persistent[0])
              << ',' << damage.payload_bytes();
    stats(&Observation::render);
    stats(&Observation::full_copy);
    stats(&Observation::discover);
    stats(&Observation::dirty_copy);
    stats([](const Observation& f) { return f.discover+f.dirty_copy; });
    std::cout << ',' << std::quoted(cpu.cpu) << ',' << std::quoted(std::string(system.sysname)+" "+system.release)
              << ',' << std::quoted(__VERSION__) << ',' << std::quoted(DRE_BUILD_TYPE);
    if (options.predict_damage) {
        std::cout << ',' << quantile(frames,&Observation::predicted_tiles,.5)
                  << ',' << quantile(frames,&Observation::extra_tiles,.5) << ",0";
        stats(&Observation::predict);
        stats(&Observation::predicted_copy);
        stats([](const Observation& f) { return f.predict+f.predicted_copy; });
    }
    std::cout << '\n';
    std::cout.flush();
    if (!std::cout) throw std::runtime_error("could not write damage benchmark output");
}

} // namespace dre::chamber
