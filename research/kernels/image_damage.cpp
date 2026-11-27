#include "image_damage.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace dre::research {
namespace {

struct Bounds { unsigned x, y, width, height; };

Bounds bounds(const TileGrid& grid, std::size_t index) {
    const unsigned x = (index % grid.columns)*grid.edge;
    const unsigned y = (index / grid.columns)*grid.edge;
    return {x,y,std::min(grid.edge,grid.width-x),std::min(grid.edge,grid.height-y)};
}

void check(const TileGrid& grid, std::size_t a, std::size_t b) {
    if (a != grid.pixels() || b != grid.pixels())
        throw std::invalid_argument("damage image extent mismatch");
}

} // namespace

ImageDamage::ImageDamage(TileGrid geometry) : grid(geometry) {
    dirty.reserve(grid.tiles());
}

void ImageDamage::discover(std::span<const std::uint32_t> before, std::span<const std::uint32_t> after) {
    check(grid,before.size(),after.size());
    dirty.clear();
    covered = 0;
    for (std::size_t i = 0; i < grid.tiles(); ++i) {
        const auto r = bounds(grid,i);
        auto offset = std::size_t(r.y)*grid.width+r.x;
        for (unsigned row = 0; row < r.height; ++row, offset += grid.width) {
            if (std::memcmp(before.data()+offset,after.data()+offset,r.width*sizeof(after[0])) == 0) continue;
            dirty.push_back(i);
            covered += std::size_t(r.width)*r.height;
            break;
        }
    }
}

void ImageDamage::copy_dirty(std::span<const std::uint32_t> after,
                             std::span<std::uint32_t> destination) const {
    check(grid,after.size(),destination.size());
    for (const auto index : dirty) {
        const auto r = bounds(grid,index);
        auto offset = std::size_t(r.y)*grid.width+r.x;
        for (unsigned row = 0; row < r.height; ++row, offset += grid.width)
            std::copy_n(after.data()+offset,r.width,destination.data()+offset);
    }
}
} // namespace dre::research
