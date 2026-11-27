#include "dre/chamber/reference.hpp"
#include "image_damage.hpp"
#include "predicted_damage.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
using namespace dre::research;
using namespace dre::chamber;

void require(bool truth, const char* message) {
    if (!truth) throw std::runtime_error(message);
}

void partial_tiles() {
    const TileGrid grid(5,3,2);
    ImageDamage damage(grid);
    std::array<std::uint32_t,15> previous{}, current{};
    current[1] = 1;
    current[5] = 2;
    current[14] = 3;
    damage.discover(previous,current);
    const std::array<std::size_t,2> expected{0,5};
    require(std::ranges::equal(damage.tiles(),expected),"incorrect tile IDs");
    require(damage.covered_pixels() == 5,"incorrect partial tile area");
    damage.copy_dirty(current,previous);
    require(previous == current,"incorrect partial tile copy");
    damage.discover(previous,current);
    require(damage.tiles().empty() && damage.covered_pixels() == 0,"identical image marked dirty");
    current.fill(7);
    damage.discover(previous,current);
    require(damage.tiles().size() == 6 && damage.covered_pixels() == 15,"full damage");
    damage.copy_dirty(current,previous);
    require(previous == current,"incorrect full damage copy");
}

void projected_edges() {
    const TileGrid grid(127,93,16);
    Reference renderer(grid.width,grid.height);
    ImageDamage exact(grid);
    State previous, current;
    previous.camera = current.camera = {{0,0,0},0,0};
    current.cube_angle = .8;
    Scene scene;
    scene.boxes.push_back({{100,0,3},{.42,.42,.42},{150,160,170},0,true});
    require(predicted_damage(grid,scene,previous,current).tiles() == 0,"offscreen prediction");
    scene.boxes[0].center = {1.8,0,2.8};
    const auto edge = predicted_damage(grid,scene,previous,current);
    require(edge.tiles() > 0 && edge.right == grid.columns && edge.tiles() < grid.tiles(),
            "screen-edge projection");
    renderer.render(scene,previous);
    std::vector<std::uint32_t> output(renderer.pixels().begin(),renderer.pixels().end());
    renderer.render(scene,current);
    exact.discover(output,renderer.pixels());
    require(!exact.tiles().empty() &&
            std::ranges::all_of(exact.tiles(),[&](auto i) { return edge.covers(i,grid.columns); }),
            "screen-edge missed damage");
    copy_region(grid,edge,renderer.pixels(),output);
    require(std::ranges::equal(output,renderer.pixels()),"screen-edge update");
    scene.boxes[0].center = {.2,0,.4};
    require(predicted_damage(grid,scene,previous,current).tiles() == grid.tiles(),"near-plane fallback");
    scene.boxes[0].center.z = -4;
    require(predicted_damage(grid,scene,previous,current).tiles() == 0,"behind-camera box");
    current.moving.power = .4;
    require(predicted_damage(grid,scene,previous,current).tiles() == grid.tiles(),"moving light fallback");
}

void scripted_replay() {
    const TileGrid grid(127,93,16);
    Reference renderer(grid.width,grid.height);
    ImageDamage damage(grid);
    for (const auto scenario : {Scenario::static_room,Scenario::cube,Scenario::camera}) {
        const auto scene = make_scene(scenario);
        renderer.render(scene,sample(scenario,0));
        std::vector<std::uint32_t> previous(renderer.pixels().begin(),renderer.pixels().end());
        auto predicted = previous;
        auto old = sample(scenario,0);
        std::vector<bool> expected(grid.tiles());
        std::size_t changes = 0;
        for (unsigned tick = 1; tick <= 24; ++tick) {
            const auto state = sample(scenario,tick);
            renderer.render(scene,state);
            const auto current = renderer.pixels();
            std::fill(expected.begin(),expected.end(),false);
            for (std::size_t i = 0; i < current.size(); ++i) {
                if (current[i] != previous[i])
                    expected[(i/grid.width/grid.edge)*grid.columns + (i%grid.width/grid.edge)] = true;
            }
            damage.discover(previous,current);
            require(damage.tiles().size() == std::size_t(std::ranges::count(expected,true)) &&
                    std::ranges::all_of(damage.tiles(),[&](auto tile) { return expected[tile]; }),
                    "discovery differs from independent per-pixel oracle");
            const auto region = predicted_damage(grid,scene,old,state);
            require(std::ranges::all_of(damage.tiles(),[&](auto i) { return region.covers(i,grid.columns); }),
                    "script prediction missed dirty tiles");
            copy_region(grid,region,current,predicted);
            require(std::ranges::equal(predicted,current),"script prediction left stale pixels");
            old = state;
            damage.copy_dirty(current,previous);
            require(std::ranges::equal(previous,current),"script left stale output pixels");
            changes += damage.tiles().size();
        }
        require((changes == 0) == (scenario == Scenario::static_room),"unexpected temporal damage");
    }
}

void regional_redraw() {
    const TileGrid grid(127,93,16);
    Reference full(grid.width,grid.height), reuse(grid.width,grid.height);
    const auto identical = [&] {
        const auto a = full.inverse_depth(), b = reuse.inverse_depth();
        require(std::ranges::equal(full.pixels(),reuse.pixels()) &&
                std::memcmp(a.data(),b.data(),a.size_bytes()) == 0,
                "regional redraw left stale color or depth");
    };
    for (auto mode : {Diagnostic::shaded,Diagnostic::wireframe,Diagnostic::depth}) {
        for (auto scenario : {Scenario::static_room,Scenario::cube,Scenario::camera,Scenario::light}) {
            const auto scene = make_scene(scenario);
            auto previous = sample(scenario,0);
            full.render(scene,previous,mode);
            reuse.render(scene,previous,mode);
            bool saved = false;
            for (unsigned tick = 1; tick <= 24; ++tick) {
                const auto state = sample(scenario,tick);
                auto region = pixel_region(grid,predicted_damage(grid,scene,previous,state));
                const auto control = full.render(scene,state,mode);
                RasterProfile profile;
                const auto candidate = reuse.render_region(scene,state,region,mode,&profile);
                identical();
                saved |= candidate.samples_tested < control.samples_tested;
                if (scenario == Scenario::static_room)
                    require(candidate.faces_submitted == 0 && candidate.depth_writes == 0 &&
                            profile.clear_ns == 0 && profile.geometry_ns == 0 && profile.raster_ns == 0,
                            "static replay must skip raster work");
                previous = state;
            }
            require(saved == (scenario == Scenario::static_room || scenario == Scenario::cube),
                    "unexpected regional work reduction");
        }
    }
    const auto room = make_scene(Scenario::static_room);
    const auto state = sample(Scenario::static_room,0);
    full.render(room,state,Diagnostic::shaded);
    reuse.render_region(room,state,{},Diagnostic::shaded);
    identical(); // Changing the view invalidates the whole image, even with an empty rectangle.
    Reference unseeded(grid.width,grid.height);
    unseeded.render_region(room,state,{});
    require(std::ranges::equal(full.pixels(),unseeded.pixels()),"initial regional frame not initialized");
    try {
        reuse.render_region(room,state,{0,0,grid.width+1,grid.height});
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error("out-of-range scissor accepted");
}

} // namespace

int main() {
    try {
        partial_tiles();
        projected_edges();
        scripted_replay();
        regional_redraw();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
