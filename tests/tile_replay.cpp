#include "tile_replay.hpp"

#include <array>
#include <iostream>
#include <stdexcept>

int main() {
    using namespace dre::research;
    try {
        const TileGrid grid(5,3,2);
        PersistentTiles candidate(grid);
        std::vector<std::uint32_t> control(grid.pixels());
        std::array<std::uint32_t,6> descriptors{1,2,3,4,5,6};
        auto compare = [&](std::uint32_t palette, std::size_t expected_writes) {
            repaint(grid,{descriptors,palette},control);
            if (candidate.update({descriptors,palette}) != expected_writes || candidate.pixels() != control)
                throw std::runtime_error("tile update mismatch");
        };
        compare(0,6);
        if (control[4] != (0xff000003u ^ 0x151515u) ||
            control[14] != (0xff000006u ^ 0x151515u))
            throw std::runtime_error("incorrect partial-edge tile geometry");
        compare(0,0);
        descriptors.back() = 0xa0u;
        compare(0,1);
        auto saved = candidate.pixels();
        try {
            candidate.update({std::span(descriptors).first(5),0});
            throw std::runtime_error("accepted incomplete frame");
        } catch (const std::invalid_argument&) {}
        if (candidate.pixels() != saved) throw std::runtime_error("invalid frame modified saved pixels");
        compare(0x123456,6);
        compare(0x123456,0);
        descriptors.front() = 0xc0u;
        descriptors.back() = 6;
        compare(0x123456,2);
        compare(0,6);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
