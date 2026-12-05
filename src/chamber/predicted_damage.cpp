#include "predicted_damage.hpp"
#include "view_geometry.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace dre::chamber {
namespace {

using research::TileGrid;

TileRegion full(const TileGrid& grid) { return {0,0,grid.columns,grid.rows}; }

TileRegion envelope(TileRegion a, TileRegion b) {
    if (!a.tiles()) return b;
    if (!b.tiles()) return a;
    return {std::min(a.left,b.left),std::min(a.top,b.top),
            std::max(a.right,b.right),std::max(a.bottom,b.bottom)};
}

TileRegion projected(const TileGrid& grid, const ViewGeometry& view, const Camera& camera,
                     const Box& box, double angle) {
    YawRotation rotation(angle);
    std::array<Vec3,8> points;
    double nearest = std::numeric_limits<double>::infinity();
    double farthest = -nearest;
    for (unsigned i = 0; i < points.size(); ++i) {
        points[i] = view.to_view(box_corner(box,rotation,i)-camera.position);
        nearest = std::min(nearest,points[i].z);
        farthest = std::max(farthest,points[i].z);
    }
    if (farthest < camera.near_z || nearest > camera.far_z) return {};
    // A near-plane crossing may introduce extrema at clipped vertices.
    if (nearest <= camera.near_z) return full(grid);
    double min_x = std::numeric_limits<double>::infinity(), min_y = min_x;
    double max_x = -min_x, max_y = -min_y;
    for (const auto p : points) {
        const double x = (1+p.x/(p.z*view.tx))*.5*grid.width;
        const double y = (1-p.y/(p.z*view.ty))*.5*grid.height;
        min_x = std::min(min_x,x); max_x = std::max(max_x,x);
        min_y = std::min(min_y,y); max_y = std::max(max_y,y);
    }
    // One pixel of padding covers subpixel snap and projection roundoff.
    const auto lo = [&](double coordinate, unsigned extent) {
        return static_cast<unsigned>(std::clamp(std::floor(coordinate-1),0.0,double(extent)))/grid.edge;
    };
    const auto hi = [&](double coordinate, unsigned extent) {
        return (static_cast<unsigned>(std::clamp(std::ceil(coordinate+1),0.0,double(extent)))+
                grid.edge-1)/grid.edge;
    };
    if (max_x < -1 || max_y < -1 || min_x > grid.width+1. || min_y > grid.height+1.) return {};
    return {lo(min_x,grid.width),lo(min_y,grid.height),hi(max_x,grid.width),hi(max_y,grid.height)};
}

} // namespace

bool TileRegion::covers(std::size_t tile, unsigned columns) const {
    const auto x = tile%columns, y = tile/columns;
    return x >= left && x < right && y >= top && y < bottom;
}

TileRegion predicted_damage(const TileGrid& grid, const Scene& scene,
                            const State& previous, const State& current) {
    if (previous.camera != current.camera || previous.moving != current.moving ||
        previous.lift_fraction != current.lift_fraction) return full(grid);
    if (previous.cube_angle == current.cube_angle) return {};
    const ViewGeometry view(current.camera,grid.width,grid.height);
    TileRegion region;
    for (const auto& box : scene.boxes) {
        if (!box.animated) continue;
        region = envelope(region,projected(grid,view,current.camera,box,box_yaw(box,previous)));
        region = envelope(region,projected(grid,view,current.camera,box,box_yaw(box,current)));
    }
    return region;
}

PixelRegion pixel_region(const TileGrid& grid, TileRegion region) {
    return {region.left*grid.edge,region.top*grid.edge,
            std::min(grid.width,region.right*grid.edge),std::min(grid.height,region.bottom*grid.edge)};
}

void copy_region(const TileGrid& grid, TileRegion region,
                 std::span<const std::uint32_t> source, std::span<std::uint32_t> destination) {
    if (source.size() != grid.pixels() || destination.size() != grid.pixels())
        throw std::invalid_argument("prediction image extent mismatch");
    if (!region.tiles()) return;
    if (region.left == 0 && region.top == 0 && region.right == grid.columns && region.bottom == grid.rows) {
        std::ranges::copy(source,destination.begin());
        return;
    }
    const auto area = pixel_region(grid,region);
    for (auto y = area.top; y < area.bottom; ++y) {
        const auto offset = std::size_t(y)*grid.width+area.left;
        std::copy_n(source.data()+offset,area.right-area.left,destination.data()+offset);
    }
}

} // namespace dre::chamber
