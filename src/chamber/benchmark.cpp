#include "driver.hpp"
#include "damage_benchmark.hpp"
#include "dre/core.hpp"
#include "dre/chamber/world_lab.hpp"

#include <bit>
#include <cmath>
#include <numbers>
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

State benchmark_state(const Options& options, std::uint64_t tick) {
    auto state = room_state(options.room,options.scenario,tick,options.maze);
    if (options.lab_route) {
        // A six-second closed route with translation, yaw and pitch on every lap.
        const double phase = 2*std::numbers::pi*double(tick%360)/360;
        state.camera.position = {-.57+.24*std::sin(phase),1.68,.65+3.8*(1-std::cos(phase))};
        state.camera.yaw = -.12+.63*std::sin(phase);
        state.camera.pitch = .09+.28*std::sin(2*phase);
    }
    return state;
}

void benchmark(const Options& options, Scene& scene, Reference& renderer, std::size_t display_start) {
    const auto environment = environment_id(options.room);
    const bool world = options.room == Room::throne || options.room == Room::labyrinth;
    const bool lab = options.room == Room::world_lab;
    StaticBackdrop backdrop(0,BackdropPolicy::full_frame);
    std::uint64_t revision = 0;
    std::optional<unsigned> readout;
    unsigned builds = 0, hits = 0;
    const auto update_readout = [&](unsigned frame) {
        if (!options.lab_readout) return;
        const unsigned selection = (frame/4)%2;
        if (readout == selection) return;
        const LabSelections text = selection ? LabSelections{"THE THRONE ROOM","STATIC","GEN-005 SCALAR VS SSE2"}
                                             : LabSelections{"THE LABYRINTH","CORRIDOR ROUTE","GEN-001 SCALAR MATH"};
        LabGraphicSteps settings{};
        settings[static_cast<unsigned>(LabGraphic::shine)] = selection;
        set_lab_display(scene,display_start,text,options.lab_open,&settings);
        readout = selection;
        ++revision;
        if (!options.lab_replay_readout) backdrop.invalidate();
    };
    const auto render = [&](const State& state) {
        if (options.row_bands) return renderer.render_banded(scene,state,options.diagnostic,options.lab_shading,lab ? 1 : 0);
        if (options.lab_layered) return renderer.render_layered(scene,state,options.diagnostic,options.lab_shading,1);
        return options.lab_retain
            ? renderer.render_backdrop_region(scene,state,{0,0,options.width,options.height},options.diagnostic,backdrop,options.lab_replay_readout ? 0 : revision,options.lab_shading,SIZE_MAX,
                options.lab_readout,options.lab_replay_readout ? BackdropSuffix{display_start,revision} : BackdropSuffix{SIZE_MAX,revision})
            : renderer.render_experimental(scene,state,options.diagnostic,options.lab_shading);
    };
    for (unsigned i = 0; i < options.warmup; ++i) {
        update_readout(i);
        render(benchmark_state(options,options.tick + (options.lab_stride == 1 ? i : (std::uint64_t(i)*options.lab_stride)%360)));
    }
    std::vector<double> times;
    times.reserve(options.frames);
    Work total;
    std::uint64_t checksum = 14695981039346656037ull;
    std::uint64_t depth_checksum = checksum;
    for (unsigned i = 0; i < options.frames; ++i) {
        // Use the same tick range regardless of how many warmup passes preceded it.
        update_readout(i);
        const auto state = benchmark_state(options,options.tick + (options.lab_stride == 1 ? i : (std::uint64_t(i)*options.lab_stride)%360));
        const auto begin = Clock::now();
        const auto work = render(state);
        const auto end = Clock::now();
        builds += backdrop.last_use() == ProjectionUse::built;
        hits += backdrop.last_use() == ProjectionUse::reused;
        times.push_back(std::chrono::duration<double,std::milli>(end-begin).count());
        checksum = (checksum ^ image_checksum(renderer.pixels()))*1099511628211ull;
        if (world || environment || lab) {
            for (const auto sample : renderer.inverse_depth())
                depth_checksum = (depth_checksum ^ std::bit_cast<std::uint32_t>(sample))*1099511628211ull;
        }
        total.faces_submitted += work.faces_submitted;
        total.faces_culled += work.faces_culled;
        total.triangles_rasterized += work.triangles_rasterized;
        total.samples_tested += work.samples_tested;
        total.samples_covered += work.samples_covered;
        total.depth_writes += work.depth_writes;
        total.samples_occluded += work.samples_occluded;
        total.box_depth_queries += work.box_depth_queries;
        total.box_depth_samples += work.box_depth_samples;
        total.boxes_occluded += work.boxes_occluded;
        total.surface_depth_queries += work.surface_depth_queries;
        total.surface_depth_samples += work.surface_depth_samples;
        total.surfaces_occluded += work.surfaces_occluded;
    }
    const auto machine = hardware();
    utsname system{};
    uname(&system);
    constexpr std::string_view views[]{"shaded","depth","wireframe"};
    std::cout << "renderer,mode,view,width,height,first_tick,frames,warmup,seed,stress_objects,boxes,tiles,"
                 "payload_bytes,median_ms,p95_ms,p99_ms,checksum,faces_submitted,faces_culled,triangles_rasterized,"
                 "samples_tested,samples_covered,depth_writes,cpu,logical_cpus,ram_bytes,os,compiler,build";
    if (world) std::cout << ",fixture,scenario,surfaces,geometry_faces,faces_after_clip,maze_size,maze_spacing,maze_height,"
                            "depth_checksum,row_occlusion,samples_occluded,box_occlusion,box_depth_queries,"
                            "box_depth_samples,boxes_occluded,cell_occlusion,surface_depth_queries,surface_depth_samples,"
                            "surfaces_occluded";
    if (lab) std::cout << ",route,retained,layered,gate_open,source_triangles,depth_checksum";
    if (environment) std::cout << ",detail_multiplier,source_triangles,surfaces,depth_checksum";
    if (options.row_bands) std::cout << ",row_bands";
    if (options.lab_readout) std::cout << ",readout_replay,backdrop_builds,backdrop_hits";
    std::cout << '\n' << std::setprecision(10) << std::quoted(reference_name) << ',';
    if (options.room == Room::chamber) std::cout << "TC-00" << static_cast<unsigned>(options.scenario);
    else if (environment) std::cout << "TC-0" << environment;
    else if (options.room == Room::labyrinth) std::cout << "labyrinth";
    else if (options.room == Room::throne) std::cout << "throne";
    else if (options.room == Room::world_lab) std::cout << "lab";
    else std::cout << (options.room == Room::street ? "street" : "forest");
    std::cout << ',' << views[static_cast<unsigned>(options.diagnostic)]
              << ',' << options.width << ',' << options.height << ',' << options.tick << ','
              << options.frames << ',' << options.warmup << ',' << options.seed << ','
              << ((world || options.room == Room::chamber) && options.scenario == Scenario::stress ? options.objects : 0) << ','
              << scene.boxes.size() << ',' << scene.tiles.size() << ','
              << scene.payload_bytes()+renderer.payload_bytes()+(options.lab_retain ? backdrop.payload_bytes() : 0) << ','
              << percentile(times,.5) << ',' << percentile(times,.95) << ',' << percentile(times,.99)
              << ',' << checksum << ',' << total.faces_submitted << ',' << total.faces_culled
              << ',' << total.triangles_rasterized << ',' << total.samples_tested << ','
              << total.samples_covered << ',' << total.depth_writes << ',' << std::quoted(machine.cpu)
              << ',' << machine.threads << ',' << machine.ram_bytes << ','
              << std::quoted(std::string(system.sysname)+" "+system.release) << ','
              << std::quoted(__VERSION__) << ',' << std::quoted(DRE_BUILD_TYPE);
    if (world) {
        const bool maze = options.room == Room::labyrinth;
        std::cout << (maze ? ",TC-02-v1," : ",TC-01-v2,") << static_cast<unsigned>(options.scenario)
                  << ',' << scene.surfaces.size() << ',' << scene.boxes.size()*6+scene.tiles.size()+scene.surfaces.size()
                  << ',' << total.faces_submitted-total.faces_culled;
        if (maze) std::cout << ',' << options.maze.size << ',' << options.maze.spacing << ',' << options.maze.height;
        else std::cout << ",,,";
        std::cout << ',' << depth_checksum << ',' << options.row_occlusion << ',' << total.samples_occluded;
        std::cout << ',' << options.box_occlusion << ',' << total.box_depth_queries << ','
                  << total.box_depth_samples << ',' << total.boxes_occluded;
        std::cout << ',' << options.cell_occlusion << ',' << total.surface_depth_queries << ','
                  << total.surface_depth_samples << ',' << total.surfaces_occluded;
    }
    if (lab)
        std::cout << ',' << options.lab_route << ',' << options.lab_retain << ',' << options.lab_layered << ',' << options.lab_open
                  << ',' << scene.source_triangles() << ',' << depth_checksum;
    if (environment)
        std::cout << ',' << static_cast<unsigned>(options.detail) << ',' << scene.source_triangles()
                  << ',' << scene.surfaces.size() << ',' << depth_checksum;
    if (options.row_bands) std::cout << ",1";
    if (options.lab_readout) std::cout << ',' << options.lab_replay_readout << ',' << builds << ',' << hits;
    std::cout << '\n';
    std::cout.flush();
    if (!std::cout) throw std::runtime_error("could not write benchmark output");
}
}

int main(int argc, char** argv) {
    using namespace dre::chamber;
    try {
        const auto options = parse(argc,argv,false);
        if (options.help) { help(false); return 0; }
        std::size_t display_start = 0;
        auto scene = options.room == Room::world_lab ? make_world_lab(options.lab_open,&display_start,options.lab_relief,options.lab_readout)
            : make_room(options.room,options.scenario,options.objects,options.seed,options.maze,options.detail);
        if (options.lab_open)
            set_lab_display(scene,display_start,{"THE LABYRINTH","CORRIDOR ROUTE","GEN-001 SCALAR MATH"},true);
        const auto occlusion = options.cell_occlusion ? OcclusionPolicy::cell_depth :
            options.box_occlusion ? OcclusionPolicy::box_depth :
            options.row_occlusion ? OcclusionPolicy::row_blocks : OcclusionPolicy::none;
        Reference renderer(options.width,options.height,occlusion);
        if (options.raster_damage) benchmark_regions(options,scene,renderer);
        else if (options.damage_edge) benchmark_damage(options,scene,renderer);
        else if (options.snapshot.empty()) benchmark(options,scene,renderer,display_start);
        else {
            const auto state = benchmark_state(options,options.tick);
            if (options.row_bands) renderer.render_banded(scene,state,options.diagnostic);
            else renderer.render(scene,state,options.diagnostic);
            snapshot(renderer,options.snapshot);
        }
    } catch (const std::exception& error) {
        std::cerr << "Chamber: " << error.what() << '\n';
        return 1;
    }
}
