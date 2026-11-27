#pragma once

#include "dre/chamber/reference.hpp"
#include "tile_replay.hpp"

namespace dre::chamber {

struct TileRegion {
    unsigned left = 0, top = 0, right = 0, bottom = 0;
    std::size_t tiles() const { return std::size_t(right-left)*(bottom-top); }
    bool covers(std::size_t tile, unsigned columns) const;
};

// States refer to the same immutable scene. Dimensions are unchanged between states.
TileRegion predicted_damage(const research::TileGrid& grid, const Scene& scene,
                            const State& previous, const State& current);
PixelRegion pixel_region(const research::TileGrid& grid, TileRegion region);
void copy_region(const research::TileGrid& grid, TileRegion region,
                 std::span<const std::uint32_t> source, std::span<std::uint32_t> destination);

} // namespace dre::chamber
