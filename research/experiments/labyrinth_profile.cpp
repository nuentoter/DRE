#include "dre/chamber/reference.hpp"
#include "worlds.hpp"

#include <bit>
#include <chrono>
#include <iostream>
#include <vector>

using namespace dre::chamber;
using Clock = std::chrono::steady_clock;

int main() {
    constexpr unsigned frames = 1820;
    constexpr unsigned warmup = 10;
    constexpr unsigned width = 640, height = 480;
    constexpr auto scenario = Scenario::dynamic;
    const MazeConfig maze;
    const auto scene = make_labyrinth(scenario,0,12345,maze);
    Reference renderer(width,height);
    struct Sample {
        std::uint64_t elapsed;
        RasterProfile profile;
        Work work;
        std::uint64_t color, depth;
    };
    std::vector<Sample> samples;
    samples.reserve(frames);
    std::cout << "pass,profiled,tick,elapsed_ns,clear_ns,geometry_ns,coverage_depth_ns,material_ns,"
                 "diagnostic_ns,triangles,samples_covered,depth_writes,color_checksum,depth_checksum,"
                 "row_setup_ns,row_draw_ns,raster_rows\n";
    for (unsigned pass = 0; pass < 4; ++pass) {
        const bool profiled = pass == 1 || pass == 2;
        samples.clear();
        for (unsigned tick = 0; tick < warmup; ++tick)
            renderer.render(scene,labyrinth_state(scenario,tick,maze));
        for (unsigned tick = 0; tick < frames; ++tick) {
            const auto state = labyrinth_state(scenario,tick,maze);
            RasterProfile profile;
            const auto start = Clock::now();
            const auto work = renderer.render(scene,state,Diagnostic::shaded,profiled ? &profile : nullptr);
            const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start);
            const auto color = image_checksum(renderer.pixels());
            std::uint64_t depth = 14695981039346656037ull;
            for (float value : renderer.inverse_depth())
                depth = (depth ^ std::bit_cast<std::uint32_t>(value))*1099511628211ull;
            samples.push_back({static_cast<std::uint64_t>(elapsed.count()),profile,work,color,depth});
        }
        for (unsigned tick = 0; tick < frames; ++tick) {
            const auto& s = samples[tick];
            const auto& p = s.profile;
            std::cout << pass << ',' << profiled << ',' << tick << ',' << s.elapsed << ','
                      << p.clear_ns << ',' << p.geometry_ns << ',' << p.raster_ns-p.material_ns << ','
                      << p.material_ns << ',' << p.diagnostic_ns << ',' << s.work.triangles_rasterized << ','
                      << s.work.samples_covered << ',' << s.work.depth_writes << ',' << s.color << ','
                      << s.depth << ',' << p.row_setup_ns << ',' << p.row_draw_ns << ','
                      << p.raster_rows << '\n';
        }
        std::cout.flush();
    }
}
