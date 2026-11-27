#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace dre::research {

struct TileGrid {
    const unsigned width, height, edge, columns, rows;
    TileGrid(unsigned width, unsigned height, unsigned edge);
    std::size_t pixels() const { return std::size_t(width) * height; }
    std::size_t tiles() const { return std::size_t(columns) * rows; }
};

struct TileFrame {
    std::span<const std::uint32_t> materials;
    std::uint32_t palette;
};

// Material descriptors and pixel storage have the extents declared by the grid.
void repaint(const TileGrid& grid, TileFrame frame, std::span<std::uint32_t> pixels);

class PersistentTiles {
    TileGrid grid;
    std::vector<std::uint32_t> pixels_, previous;
    std::uint32_t palette = 0;
    bool valid = false;

public:
    explicit PersistentTiles(TileGrid grid);
    std::size_t update(TileFrame frame);
    const std::vector<std::uint32_t>& pixels() const { return pixels_; }
    std::size_t payload_bytes() const;
};

} // namespace dre::research
