#pragma once

#include "tile_replay.hpp"

namespace dre::research {

// Both images are tightly packed and use four bytes per pixel.
class ImageDamage {
    const TileGrid grid;
    std::vector<std::size_t> dirty;
    std::size_t covered = 0;

public:
    explicit ImageDamage(TileGrid grid);
    void discover(std::span<const std::uint32_t> before, std::span<const std::uint32_t> after);
    // Copies the last discovered set from the same source into a disjoint previous image.
    void copy_dirty(std::span<const std::uint32_t> after, std::span<std::uint32_t> destination) const;
    std::span<const std::size_t> tiles() const { return dirty; }
    std::size_t covered_pixels() const { return covered; }
    std::size_t payload_bytes() const { return dirty.capacity()*sizeof(dirty[0]); }
};

} // namespace dre::research
