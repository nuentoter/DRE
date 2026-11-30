#include "dre/core.hpp"
#include "dre/chamber/reference.hpp"
#include "dre/hyper/chamber.hpp"

#include <algorithm>
#include <bit>
#include <charconv>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
using namespace dre;
using namespace dre::hyper;
using namespace dre::chamber;

struct Sample {
    std::vector<double> generation, rendering, frame;
    std::uint64_t checksum=14695981039346656037ull;
    std::uint64_t depth=14695981039346656037ull;
    Cache cache;
    std::size_t triangles{}, memory{};
};

Sample run(Kind kind,View view,bool retain,unsigned objects,bool moving) {
    constexpr unsigned samples=32,warmup=6;
    Sample result;
    std::vector<Cache> caches(objects);
    auto scene=hyper::make_chamber();
    Reference renderer(320,240);
    const auto base=scene.surfaces.size();
    Settings parameters;
    parameters.kind=kind;
    parameters.view=view;
    for (unsigned i=0;i<samples+warmup;++i) {
        const auto tick = i<warmup ? i : i-warmup;
        parameters.w = moving ? double(tick%11)*.09-.45 : .25;
        parameters.angles[3]=moving ? .04*tick : .4;
        const auto begin=Clock::now();
        for (unsigned object=0;object<objects;++object) {
            const auto& mesh=caches[object].get(parameters,retain);
            append_mesh(scene,mesh,{(double(object%4)-1.5)*1.6,1.72,5.+2.4*(object/4)});
        }
        const auto projected=Clock::now();
        renderer.render(scene,hyper::chamber_state(),Diagnostic::shaded);
        const auto end=Clock::now();
        result.triangles=scene.surfaces.size();
        auto payload=scene.payload_bytes()+renderer.payload_bytes();
        for (const auto& cache : caches) payload+=cache.bytes();
        result.memory=std::max(result.memory,payload);
        scene.surfaces.resize(base);
        if (i<warmup) continue;
        const auto ms=[](auto duration) { return std::chrono::duration<double,std::milli>(duration).count(); };
        result.generation.push_back(ms(projected-begin));
        result.rendering.push_back(ms(end-projected));
        result.frame.push_back(ms(end-begin));
        result.checksum=(result.checksum^image_checksum(renderer.pixels()))*1099511628211ull;
        for (float depth : renderer.inverse_depth())
            result.depth=(result.depth^std::bit_cast<std::uint32_t>(depth))*1099511628211ull;
    }
    for (const auto& cache : caches) {
        result.cache.hits+=cache.hits;
        result.cache.misses+=cache.misses;
        result.cache.invalidations+=cache.invalidations;
        result.cache.intersections+=cache.intersections;
    }
    return result;
}

void print(const Hardware& cpu, Kind kind,View view,bool retain,unsigned objects,bool moving,const Sample& sample) {
    std::cout << "HYP-001," << std::quoted(std::string(providers()[static_cast<unsigned>(kind)].name)) << ','
              << (view==View::section ? "section" : view==View::orthographic ? "ortho" : "perspective")
              << ',' << retain << ',' << objects << ',' << moving << ",320,240,32,6";
    for (const auto* series : {&sample.generation,&sample.rendering,&sample.frame})
        for (const double p : {.5,.95,.99}) std::cout << ',' << percentile(*series,p);
    const auto& c=sample.cache;
    std::cout << ',' << sample.memory << ',' << c.hits << ',' << c.misses << ',' << c.invalidations << ','
              << c.intersections << ',' << sample.triangles << ',' << sample.checksum << ',' << sample.depth
              << ",0," << std::quoted(cpu.cpu) << ',' << cpu.threads << ',' << cpu.ram_bytes << ','
              << std::quoted(__VERSION__) << ',' << DRE_BUILD_TYPE << '\n';
}
}

int main(int argc,char** argv) try {
    std::vector<unsigned> object_counts{1,8};
    if (argc==2) {
        const std::string_view value=argv[1];
        unsigned count=0;
        const auto parsed=std::from_chars(value.data(),value.data()+value.size(),count);
        if (parsed.ec!=std::errc{} || parsed.ptr!=value.data()+value.size() || count<1 || count>16)
            throw std::invalid_argument("object count must be 1 through 16");
        object_counts={count};
    } else if (argc!=1) throw std::invalid_argument("usage: dre_hyper_bench [object_count]");
    const auto machine=dre::hardware();
    std::cout << std::setprecision(9)
              << "experiment,shape,view,cache,objects,moving,width,height,samples,warmup,"
                 "geometry_median_ms,geometry_p95_ms,geometry_p99_ms,render_median_ms,render_p95_ms,render_p99_ms,"
                 "frame_median_ms,frame_p95_ms,frame_p99_ms,payload_bytes,hits,misses,invalidations,edge_tests,"
                 "final_triangles,color_hash,depth_hash,output_error,cpu,threads,ram_bytes,compiler,build\n";
    for (const auto kind : {dre::hyper::Kind::cube,dre::hyper::Kind::sphere})
        for (auto view : {dre::hyper::View::section,dre::hyper::View::orthographic,dre::hyper::View::perspective})
        for (const auto n : object_counts) for (const bool moving : {false,true}) {
            auto full=run(kind,view,false,n,moving);
            auto cached=run(kind,view,true,n,moving);
            if (full.checksum!=cached.checksum || full.depth!=cached.depth)
                throw std::runtime_error("cached geometry differs from full rebuild");
            print(machine,kind,view,false,n,moving,full);
            print(machine,kind,view,true,n,moving,cached);
        }
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
