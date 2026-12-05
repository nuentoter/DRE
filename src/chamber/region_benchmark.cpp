#include "damage_benchmark.hpp"
#include "dre/core.hpp"
#include "predicted_damage.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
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
    double cached_ns = 0;
    ProjectionUse cache_use = ProjectionUse::skipped;
    ProjectionMetrics projection;
    double backdrop_ns = 0;
    ProjectionUse backdrop_use = ProjectionUse::skipped;
    BackdropMetrics backdrop_metrics;
    Work backdrop_work;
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

unsigned footprint_extension(unsigned frame) {
    switch (frame % 12) {
        case 4: return 32;
        case 8: return 192;
        default: return 0;
    }
}

} // namespace

void benchmark_regions(const Options& options, const Scene& scene, Reference& control) {
    const research::TileGrid grid(options.width, options.height, options.damage_edge);
    Reference persistent(grid.width,grid.height);
    const auto policy = options.projection_policy;
    const bool spatial = policy != ProjectionPolicy::linear;
    const auto state_at = [&](std::uint64_t tick) {
        const auto cycle = options.cache_cycle;
        const bool disturbed = cycle && tick%cycle >= cycle-cycle/4;
        return sample(disturbed ? Scenario::dynamic : options.scenario,tick);
    };
    const auto region_at = [&](const State& previous, const State& current, unsigned frame) {
        auto region = pixel_region(grid,predicted_damage(grid,scene,previous,current));
        if (options.varying_backdrop_footprint && region.pixels())
            region.right = std::min(grid.width,region.right+footprint_extension(frame));
        return region;
    };
    std::unique_ptr<Reference> cached;
    std::unique_ptr<ProjectionCache> cache;
    if (options.cache_projection) {
        cached = std::make_unique<Reference>(grid.width,grid.height);
        cache = std::make_unique<ProjectionCache>(32768,policy);
    }
    std::unique_ptr<Reference> restored;
    std::unique_ptr<StaticBackdrop> backdrop;
    if (options.static_backdrop) {
        restored = std::make_unique<Reference>(grid.width,grid.height);
        backdrop = std::make_unique<StaticBackdrop>(options.backdrop_tiles,options.backdrop_policy);
    }
    std::vector<Sample> samples;
    samples.reserve(options.frames);
    std::uint64_t checksum = 14695981039346656037ull;
    auto previous = state_at(options.tick);
    const auto rewind = [&] {
        previous = state_at(options.tick);
        control.render(scene,previous,options.diagnostic);
        persistent.render(scene,previous,options.diagnostic);
        if (cached) cached->render_cached_region(scene,previous,{0,0,grid.width,grid.height},options.diagnostic,*cache);
        if (restored) restored->render_backdrop_region(scene,previous,{0,0,grid.width,grid.height},
                                                       options.diagnostic,*backdrop);
    };
    const auto pass = [&](unsigned i) {
        const auto current = state_at(options.tick+i+1);
        Sample measurement;
        const auto full = [&] {
            measurement.full_ns = elapsed([&] { measurement.full_work = control.render(scene,current,options.diagnostic); });
        };
        PixelRegion region;
        measurement.predict_ns = elapsed([&] {
            region = region_at(previous,current,i);
        });
        measurement.pixels = region.pixels();
        const auto partial = [&] {
            measurement.region_ns = elapsed([&] {
                measurement.region_work = persistent.render_region(scene,current,region,options.diagnostic);
            });
        };
        const auto replay = [&] {
            measurement.cached_ns = elapsed([&] {
                cached->render_cached_region(scene,current,region,options.diagnostic,*cache);
            });
            measurement.cache_use = cache->last_use();
            measurement.projection = cache->metrics();
        };
        const auto restore = [&] {
            measurement.backdrop_ns = elapsed([&] {
                measurement.backdrop_work = restored->render_backdrop_region(scene,current,region,
                                                                            options.diagnostic,*backdrop);
            });
            measurement.backdrop_use = backdrop->last_use();
            measurement.backdrop_metrics = backdrop->metrics();
        };
        if (restored) {
            for (unsigned offset = 0; offset < 4; ++offset) {
                switch ((i+offset)%4) {
                    case 0: full(); break;
                    case 1: partial(); break;
                    case 2: replay(); break;
                    case 3: restore(); break;
                }
            }
        } else if (cached) {
            switch (i%3) {
                case 0: full(); partial(); replay(); break;
                case 1: partial(); replay(); full(); break;
                case 2: replay(); full(); partial(); break;
            }
        } else if (i%2 == 0) { full(); partial(); }
        else { partial(); full(); }
        if (!std::ranges::equal(control.pixels(),persistent.pixels()) || !same_depth(control,persistent))
            throw std::runtime_error("regional redraw differs in color or depth at tick " +
                                     std::to_string(options.tick+i+1));
        if (cached && (!std::ranges::equal(control.pixels(),cached->pixels()) || !same_depth(control,*cached)))
            throw std::runtime_error("cached redraw differs in color or depth at tick " +
                                     std::to_string(options.tick+i+1));
        if (restored && (!std::ranges::equal(control.pixels(),restored->pixels()) || !same_depth(control,*restored)))
            throw std::runtime_error("backdrop redraw differs in color or depth at tick " +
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

    std::vector<double> cold, backdrop_cold, backdrop_cold_build;
    std::size_t cold_triangles = 0;
    BackdropMetrics cold_backdrop_metrics;
    std::size_t peak_backdrop_scratch = 0;
    for (const auto& s : samples)
        peak_backdrop_scratch = std::max(peak_backdrop_scratch,s.backdrop_metrics.scratch_bytes);
    if (cached) {
        const auto initial = state_at(options.tick);
        const auto current = state_at(options.tick+1);
        const auto region = region_at(initial,current,0);
        if (region.pixels()) {
            control.render(scene,current,options.diagnostic);
            const unsigned trials = std::min(31u,options.frames);
            for (unsigned i = 0; i < trials; ++i) {
                cached->render(scene,initial,options.diagnostic);
                std::optional<ProjectionCache> fresh;
                cold.push_back(elapsed([&] {
                    fresh.emplace(32768,policy);
                    cached->render_cached_region(scene,current,region,options.diagnostic,*fresh);
                }));
                if (!std::ranges::equal(control.pixels(),cached->pixels()) || !same_depth(control,*cached))
                    throw std::runtime_error("cold projection cache redraw differs in color or depth");
                cold_triangles = fresh->triangles();
                if (restored) {
                    restored->render(scene,initial,options.diagnostic);
                    std::optional<StaticBackdrop> fresh_backdrop;
                    backdrop_cold.push_back(elapsed([&] {
                        fresh_backdrop.emplace(options.backdrop_tiles,options.backdrop_policy);
                        restored->render_backdrop_region(scene,current,region,options.diagnostic,*fresh_backdrop);
                    }));
                    if (!std::ranges::equal(control.pixels(),restored->pixels()) || !same_depth(control,*restored))
                        throw std::runtime_error("cold backdrop redraw differs in color or depth");
                    const auto m = fresh_backdrop->metrics();
                    if (m.build_ns) backdrop_cold_build.push_back(m.build_ns);
                    cold_backdrop_metrics.tile_misses += m.tile_misses;
                    cold_backdrop_metrics.static_passes += m.static_passes;
                    cold_backdrop_metrics.static_faces += m.static_faces;
                    cold_backdrop_metrics.capacity_bypasses += m.capacity_bypasses;
                    peak_backdrop_scratch = std::max(peak_backdrop_scratch,m.scratch_bytes);
                }
            }
        }
    }

    // Per-triangle profiling clocks perturb raster work. Collect phases in a separate replay.
    std::vector<RasterProfile> full_profiles, region_profiles;
    full_profiles.reserve(options.frames);
    region_profiles.reserve(options.frames);
    previous = state_at(options.tick);
    control.render(scene,previous,options.diagnostic);
    persistent.render(scene,previous,options.diagnostic);
    for (unsigned i = 0; i < options.frames; ++i) {
        const auto current = state_at(options.tick+i+1);
        const auto region = region_at(previous,current,i);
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

    constexpr const char* usage_names[]{"skipped","built","reused","bypassed","deferred"};
    if (!options.damage_trace.empty()) {
        std::ofstream out(options.damage_trace);
        out << "tick,region_pixels,full_ns,predict_ns,region_ns,full_samples_tested,region_samples_tested,"
               "full_clear_ns,full_geometry_ns,full_raster_ns,full_diagnostic_ns,"
               "region_clear_ns,region_geometry_ns,region_raster_ns,region_diagnostic_ns";
        if (cached) out << ",cached_ns,cache_use";
        if (spatial) out << ",index_build_ns,lookup_ns,submitted_static";
        if (restored) out << ",backdrop_ns,backdrop_use,backdrop_build_ns,restore_ns,animated_ns,restored_pixels";
        if (options.backdrop_tiles) out << ",tile_hits,tile_misses,tile_evictions,requested_tiles,capacity_bypasses,static_passes,static_faces,scratch_bytes";
        if (options.varying_backdrop_footprint) out << ",footprint_extension_px";
        out << '\n';
        const auto profile_values = [&](const RasterProfile& p) {
            out << ',' << p.clear_ns << ',' << p.geometry_ns << ',' << p.raster_ns << ',' << p.diagnostic_ns;
        };
        for (unsigned i = 0; i < samples.size(); ++i) {
            const auto& s = samples[i];
            out << options.tick+i+1 << ',' << s.pixels << ',' << s.full_ns << ',' << s.predict_ns << ','
                << s.region_ns << ',' << s.full_work.samples_tested << ',' << s.region_work.samples_tested;
            profile_values(full_profiles[i]);
            profile_values(region_profiles[i]);
            if (cached) {
                out << ',' << s.cached_ns << ',' << usage_names[static_cast<unsigned>(s.cache_use)];
            }
            if (spatial)
                out << ',' << s.projection.index_build_ns << ',' << s.projection.lookup_ns
                    << ',' << s.projection.submitted_static;
            if (restored) {
                const auto& m = s.backdrop_metrics;
                out << ',' << s.backdrop_ns << ',' << usage_names[static_cast<unsigned>(s.backdrop_use)]
                    << ',' << m.build_ns << ',' << m.restore_ns << ',' << m.animated_ns << ',' << m.restored_pixels;
                if (options.backdrop_tiles)
                    out << ',' << m.tile_hits << ',' << m.tile_misses << ',' << m.evictions
                        << ',' << m.requested_tiles << ',' << m.capacity_bypasses << ',' << m.static_passes
                        << ',' << m.static_faces << ',' << m.scratch_bytes;
            }
            if (options.varying_backdrop_footprint) out << ',' << footprint_extension(i);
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
                 "profile_region_median_raster_ns,profile_region_median_diagnostic_ns,cpu,compiler,build";
    if (cached)
        std::cout << ",cached_median_ns,cached_p95_ns,cached_p99_ns,"
                     "cached_total_median_ns,cached_total_p95_ns,cached_total_p99_ns,"
                     "cache_builds,cache_hits,cache_skips,cache_bypasses,cache_bytes,final_cached_triangles,"
                     "cold_trials,cold_triangles,cold_median_ns,cold_p95_ns,cold_p99_ns";
    if (spatial)
        std::cout << ",cache_deferred,index_bytes,index_builds,index_build_median_ns,index_lookups,lookup_median_ns,"
                     "lookup_median_static_submissions";
    if (cached && (spatial || options.cache_cycle)) std::cout << ",cache_cycle";
    if (restored)
        std::cout << ",backdrop_total_median_ns,backdrop_total_p95_ns,backdrop_total_p99_ns,"
                     "backdrop_builds,backdrop_hits,backdrop_skips,backdrop_bypasses,backdrop_deferred,"
                     "backdrop_payload_bytes,backdrop_median_restored_pixels,backdrop_median_restore_ns,"
                     "backdrop_median_animated_ns,backdrop_median_samples_tested,"
                     "backdrop_cold_trials,backdrop_cold_builds,backdrop_cold_median_build_ns,"
                     "backdrop_cold_median_ns,backdrop_cold_p95_ns,backdrop_cold_p99_ns";
    if (options.backdrop_tiles)
        std::cout << ",tile_slots,tile_hits,tile_misses,tile_evictions,backdrop_policy,requested_tiles,"
                     "capacity_bypasses,static_passes,static_faces,peak_backdrop_scratch_bytes,"
                     "cold_tile_misses,cold_static_passes,cold_static_faces,cold_capacity_bypasses";
    const auto id = options.varying_backdrop_footprint ? "GFX-011" :
                    options.backdrop_policy != BackdropPolicy::per_tile ? "GFX-010" :
                    options.backdrop_tiles ? "GFX-009" : restored ? "GFX-008" : policy == ProjectionPolicy::adaptive ? "GFX-007" :
                    spatial ? "GFX-006" : cached ? "GFX-005" : "GFX-004";
    std::cout << '\n' << std::setprecision(12) << id << ",v1,TC-00" << static_cast<unsigned>(options.scenario)
              << ',' << views[static_cast<unsigned>(options.diagnostic)] << ',' << grid.width << ',' << grid.height
              << ',' << grid.edge << ',' << options.tick+1 << ',' << samples.size() << ',' << options.warmup
              << ',' << options.seed << ',' << (options.scenario == Scenario::stress ? options.objects : 0)
              << ",0,0," << checksum << ',' << scene.payload_bytes()+control.payload_bytes()+persistent.payload_bytes()+
                            (cached ? cached->payload_bytes()+cache->payload_bytes() : 0)+
                            (restored ? restored->payload_bytes()+backdrop->payload_bytes() : 0)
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
              << ',' << std::quoted(DRE_BUILD_TYPE);
    if (cached) {
        stats([](const Sample& s) { return s.cached_ns; });
        stats([](const Sample& s) { return s.predict_ns+s.cached_ns; });
        for (auto usage : {ProjectionUse::built,ProjectionUse::reused,ProjectionUse::skipped,ProjectionUse::bypassed})
            std::cout << ',' << std::ranges::count(samples,usage,&Sample::cache_use);
        std::cout << ',' << cache->payload_bytes() << ',' << cache->triangles()
                  << ',' << cold.size() << ',' << cold_triangles;
        for (const double p : {.5,.95,.99}) {
            std::cout << ',';
            if (!cold.empty()) std::cout << percentile(cold,p);
        }
    }
    if (spatial) {
        std::vector<double> builds, lookups, submissions;
        for (const auto& s : samples) {
            if (s.projection.index_build_ns) builds.push_back(s.projection.index_build_ns);
            if (s.projection.lookup_ns) {
                lookups.push_back(s.projection.lookup_ns);
                submissions.push_back(s.projection.submitted_static);
            }
        }
        const auto median = [](const auto& values) { return values.empty() ? 0. : percentile(values,.5); };
        std::cout << ',' << std::ranges::count(samples,ProjectionUse::deferred,&Sample::cache_use)
                  << ',' << cache->index_bytes() << ',' << builds.size() << ',' << median(builds)
                  << ',' << lookups.size() << ',' << median(lookups) << ',' << median(submissions);
    }
    if (cached && (spatial || options.cache_cycle)) std::cout << ',' << options.cache_cycle;
    if (restored) {
        stats([](const Sample& s) { return s.predict_ns+s.backdrop_ns; });
        for (auto use : {ProjectionUse::built,ProjectionUse::reused,ProjectionUse::skipped,
                         ProjectionUse::bypassed,ProjectionUse::deferred})
            std::cout << ',' << std::ranges::count(samples,use,&Sample::backdrop_use);
        std::cout << ',' << backdrop->payload_bytes()
                  << ',' << quantile(samples,[](const Sample& s) { return s.backdrop_metrics.restored_pixels; },.5)
                  << ',' << quantile(samples,[](const Sample& s) { return s.backdrop_metrics.restore_ns; },.5)
                  << ',' << quantile(samples,[](const Sample& s) { return s.backdrop_metrics.animated_ns; },.5)
                  << ',' << quantile(samples,[](const Sample& s) { return s.backdrop_work.samples_tested; },.5)
                  << ',' << backdrop_cold.size() << ',' << backdrop_cold_build.size() << ',';
        if (!backdrop_cold_build.empty()) std::cout << percentile(backdrop_cold_build,.5);
        for (const double p : {.5,.95,.99}) {
            std::cout << ',';
            if (!backdrop_cold.empty()) std::cout << percentile(backdrop_cold,p);
        }
    }
    if (options.backdrop_tiles) {
        const auto sum = [&](auto member) {
            std::uint64_t count = 0;
            for (const auto& s : samples) count += s.backdrop_metrics.*member;
            return count;
        };
        std::cout << ',' << options.backdrop_tiles << ',' << sum(&BackdropMetrics::tile_hits)
                  << ',' << sum(&BackdropMetrics::tile_misses) << ',' << sum(&BackdropMetrics::evictions);
        constexpr const char* policies[]{"per-tile","shared","shared-bypass"};
        std::cout << ',' << policies[static_cast<unsigned>(options.backdrop_policy)]
                  << ',' << sum(&BackdropMetrics::requested_tiles) << ',' << sum(&BackdropMetrics::capacity_bypasses)
                  << ',' << sum(&BackdropMetrics::static_passes) << ',' << sum(&BackdropMetrics::static_faces)
                  << ',' << peak_backdrop_scratch << ',' << cold_backdrop_metrics.tile_misses
                  << ',' << cold_backdrop_metrics.static_passes << ',' << cold_backdrop_metrics.static_faces
                  << ',' << cold_backdrop_metrics.capacity_bypasses;
    }
    std::cout << '\n';
    std::cout.flush();
    if (!std::cout) throw std::runtime_error("could not write regional redraw benchmark output");
}

} // namespace dre::chamber
