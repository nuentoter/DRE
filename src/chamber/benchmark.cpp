#include "driver.hpp"
#include "damage_benchmark.hpp"
#include "dre/core.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <sys/utsname.h>

#ifndef DRE_BUILD_TYPE
#define DRE_BUILD_TYPE "unknown"
#endif

namespace {
using namespace dre;
using namespace chamber;

void snapshot(const Reference& renderer, const std::string& path) {
    std::ofstream file(path,std::ios::binary);
    file << "P6\n" << renderer.width() << ' ' << renderer.height() << "\n255\n";
    for (auto argb : renderer.pixels()) {
        const unsigned char rgb[]{static_cast<unsigned char>(argb >> 16),
            static_cast<unsigned char>(argb >> 8), static_cast<unsigned char>(argb)};
        file.write(reinterpret_cast<const char*>(rgb),sizeof(rgb));
    }
    file.close();
    if (!file) throw std::runtime_error("could not write snapshot");
}

void benchmark(const Options& options, const Scene& scene, Reference& renderer) {
    for (unsigned i = 0; i < options.warmup; ++i)
        renderer.render(scene,room_state(options.room,options.scenario,options.tick+i),options.diagnostic);
    std::vector<double> times;
    times.reserve(options.frames);
    Work total;
    std::uint64_t checksum = 14695981039346656037ull;
    for (unsigned i = 0; i < options.frames; ++i) {
        // Use the same tick range regardless of how many warmup passes preceded it.
        const auto state = room_state(options.room,options.scenario,options.tick+i);
        const auto begin = Clock::now();
        const auto work = renderer.render(scene,state,options.diagnostic);
        const auto end = Clock::now();
        times.push_back(std::chrono::duration<double,std::milli>(end-begin).count());
        checksum = (checksum ^ image_checksum(renderer.pixels()))*1099511628211ull;
        total.faces_submitted += work.faces_submitted;
        total.faces_culled += work.faces_culled;
        total.triangles_rasterized += work.triangles_rasterized;
        total.samples_tested += work.samples_tested;
        total.samples_covered += work.samples_covered;
        total.depth_writes += work.depth_writes;
    }
    const auto machine = hardware();
    utsname system{};
    uname(&system);
    constexpr std::string_view views[]{"shaded","depth","wireframe"};
    std::cout << "renderer,mode,view,width,height,first_tick,frames,warmup,seed,stress_objects,boxes,tiles,"
                 "payload_bytes,median_ms,p95_ms,p99_ms,checksum,faces_submitted,faces_culled,triangles_rasterized,"
                 "samples_tested,samples_covered,depth_writes,cpu,logical_cpus,ram_bytes,os,compiler,build\n"
              << std::setprecision(10) << std::quoted(reference_name) << ',';
    if (options.room == Room::chamber) std::cout << "TC-00" << static_cast<unsigned>(options.scenario);
    else std::cout << (options.room == Room::street ? "street" : "forest");
    std::cout << ',' << views[static_cast<unsigned>(options.diagnostic)]
              << ',' << options.width << ',' << options.height << ',' << options.tick << ','
              << options.frames << ',' << options.warmup << ',' << options.seed << ','
              << (options.room == Room::chamber && options.scenario == Scenario::stress ? options.objects : 0) << ','
              << scene.boxes.size() << ',' << scene.tiles.size() << ','
              << scene.payload_bytes()+renderer.payload_bytes() << ','
              << percentile(times,.5) << ',' << percentile(times,.95) << ',' << percentile(times,.99)
              << ',' << checksum << ',' << total.faces_submitted << ',' << total.faces_culled
              << ',' << total.triangles_rasterized << ',' << total.samples_tested << ','
              << total.samples_covered << ',' << total.depth_writes << ',' << std::quoted(machine.cpu)
              << ',' << machine.threads << ',' << machine.ram_bytes << ','
              << std::quoted(std::string(system.sysname)+" "+system.release) << ','
              << std::quoted(__VERSION__) << ',' << std::quoted(DRE_BUILD_TYPE) << '\n';
    std::cout.flush();
    if (!std::cout) throw std::runtime_error("could not write benchmark output");
}
}

int main(int argc, char** argv) {
    using namespace dre::chamber;
    try {
        const auto options = parse(argc,argv,false);
        if (options.help) { help(false); return 0; }
        const auto scene = make_room(options.room,options.scenario,options.objects,options.seed);
        Reference renderer(options.width,options.height);
        if (options.raster_damage) benchmark_regions(options,scene,renderer);
        else if (options.damage_edge) benchmark_damage(options,scene,renderer);
        else if (options.snapshot.empty()) benchmark(options,scene,renderer);
        else {
            renderer.render(scene,room_state(options.room,options.scenario,options.tick),options.diagnostic);
            snapshot(renderer,options.snapshot);
        }
    } catch (const std::exception& error) {
        std::cerr << "Chamber: " << error.what() << '\n';
        return 1;
    }
}
