#include "tile_replay.hpp"

#include <algorithm>
#include <stdexcept>

namespace dre::research {
namespace {

unsigned dimension(unsigned value) {
    if (value == 0 || value > 4096) throw std::invalid_argument("tile-grid dimension must be 1..4096");
    return value;
}

unsigned tile_edge(unsigned value) {
    if (value == 0 || value > 128) throw std::invalid_argument("tile edge must be 1..128");
    return value;
}

void paint_tile(const TileGrid& grid, std::size_t index, std::uint32_t material,
                std::uint32_t palette, std::span<std::uint32_t> pixels) {
    const unsigned left = (index % grid.columns) * grid.edge;
    const unsigned top = (index / grid.columns) * grid.edge;
    const unsigned right = std::min(left + grid.edge, grid.width);
    const unsigned bottom = std::min(top + grid.edge, grid.height);
    const auto color = (material ^ palette) & 0xffffffu;
    for (auto y = top; y < bottom; ++y) {
        const auto row = std::size_t(y) * grid.width;
        for (auto x = left; x < right; ++x) {
            // Eight-pixel checker modulation gives edges and interiors observable color.
            const std::uint32_t pattern = ((x ^ y) & 4u) ? 0x151515u : 0u;
            pixels[row + x] = 0xff000000u | (color ^ pattern);
        }
    }
}

void check_frame(const TileGrid& grid, TileFrame frame) {
    if (frame.materials.size() != grid.tiles()) throw std::invalid_argument("tile descriptor count mismatch");
}
}

TileGrid::TileGrid(unsigned w, unsigned h, unsigned e)
    : width(dimension(w)), height(dimension(h)), edge(tile_edge(e)),
      columns((width+edge-1)/edge), rows((height+edge-1)/edge) {}

void repaint(const TileGrid& grid, TileFrame frame, std::span<std::uint32_t> pixels) {
    check_frame(grid,frame);
    if (pixels.size() != grid.pixels()) throw std::invalid_argument("tile image extent mismatch");
    for (std::size_t i = 0; i < grid.tiles(); ++i)
        paint_tile(grid,i,frame.materials[i],frame.palette,pixels);
}

PersistentTiles::PersistentTiles(TileGrid geometry)
    : grid(geometry), pixels_(grid.pixels()), previous(grid.tiles()) {}

std::size_t PersistentTiles::update(TileFrame frame) {
    check_frame(grid,frame);
    if (!valid || palette != frame.palette) {
        repaint(grid,frame,pixels_);
        std::ranges::copy(frame.materials, previous.begin());
        palette = frame.palette;
        valid = true;
        return grid.tiles();
    }
    std::size_t repainted = 0;
    for (std::size_t i = 0; i < grid.tiles(); ++i) {
        const auto material = frame.materials[i];
        if (material == previous[i]) continue;
        paint_tile(grid,i,material,palette,pixels_);
        previous[i] = material;
        ++repainted;
    }
    return repainted;
}

std::size_t PersistentTiles::payload_bytes() const {
    return (pixels_.capacity() + previous.capacity()) * sizeof(std::uint32_t);
}

} // namespace dre::research
