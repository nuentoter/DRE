#include "microscope.hpp"
#include "tile_replay.hpp"

#include <algorithm>
#include <numeric>

namespace dre::research {
namespace {

void one_case(Microscope& scope, TileGrid grid, unsigned percent, bool scattered, bool replace) {
    const auto start = Clock::now();
    Random random(scope.options.seed);
    std::vector<std::uint32_t> initial(grid.tiles());
    for (auto& material : initial) material = random.next() & 0xffffffu;
    auto changed = initial;
    const std::size_t count = grid.tiles()*percent/100;
    if (replace) {
        for (auto& material : changed) material = random.next() & 0xffffffu;
    } else if (scattered) {
        std::vector<std::size_t> indices(grid.tiles());
        std::iota(indices.begin(),indices.end(),std::size_t{0});
        for (std::size_t i = 0; i < count; ++i) {
            std::swap(indices[i],indices[i+random.next()%(indices.size()-i)]);
            changed[indices[i]] ^= 0x35ac67u;
        }
    } else {
        const auto first = (grid.tiles()-count)/2;
        for (std::size_t i = first; i < first+count; ++i) changed[i] ^= 0x35ac67u;
    }

    const TileFrame frames[]{{initial,0}, {changed,replace ? 0xa05231u : 0u}};
    std::vector<std::uint32_t> control(grid.pixels());
    PersistentTiles persistent(grid);
    repaint(grid,frames[0],control);
    persistent.update(frames[0]);
    std::size_t dirty = 0;
    auto label = "edge_" + std::to_string(grid.edge) + "_";
    if (replace) label += "scene_replace";
    else label += std::string(scattered ? "scattered_" : "clustered_") + std::to_string(percent) + "pct";
    const auto input_bytes = (initial.capacity()+changed.capacity())*sizeof(initial[0]);
    scope.pair({"GFX-001",label,"full_repaint","discover_and_update",grid.pixels(),
                input_bytes+control.capacity()*sizeof(control[0]),input_bytes+persistent.payload_bytes(),start},
        [&](unsigned pass) { repaint(grid,frames[(pass+1)%2],control); },
        [&](unsigned pass) { dirty = persistent.update(frames[(pass+1)%2]); },
        [&] {
            if (dirty != (replace ? grid.tiles() : count))
                throw std::runtime_error("unexpected dirty tile count");
            return equal_outputs(control,persistent.pixels());
        });
}
}

void run_tile_replay(Microscope& microscope) {
    const auto suite = [&](unsigned edge) {
        const TileGrid grid(1366,768,edge);
        for (const unsigned percent : {0,1,10,50,100}) {
            one_case(microscope,grid,percent,false,false);
            if (percent != 0 && percent != 100) one_case(microscope,grid,percent,true,false);
        }
        one_case(microscope,grid,0,false,true);
    };
    if (microscope.options.size) suite(static_cast<unsigned>(microscope.options.size));
    else for (const unsigned edge : {8,16,32}) suite(edge);
}
} // namespace dre::research
