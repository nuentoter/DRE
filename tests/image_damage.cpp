#include "dre/chamber/reference.hpp"
#include "image_damage.hpp"

#include <algorithm>
#include <array>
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

void scripted_replay() {
    const TileGrid grid(127,93,16);
    Reference renderer(grid.width,grid.height);
    ImageDamage damage(grid);
    for (const auto scenario : {Scenario::static_room,Scenario::cube,Scenario::camera}) {
        const auto scene = make_scene(scenario);
        renderer.render(scene,sample(scenario,0));
        std::vector<std::uint32_t> previous(renderer.pixels().begin(),renderer.pixels().end());
        std::vector<bool> expected(grid.tiles());
        std::size_t changes = 0;
        for (unsigned tick = 1; tick <= 24; ++tick) {
            renderer.render(scene,sample(scenario,tick));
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
            damage.copy_dirty(current,previous);
            require(std::ranges::equal(previous,current),"script left stale output pixels");
            changes += damage.tiles().size();
        }
        require((changes == 0) == (scenario == Scenario::static_room),"unexpected temporal damage");
    }
}

} // namespace

int main() {
    try {
        partial_tiles();
        scripted_replay();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
