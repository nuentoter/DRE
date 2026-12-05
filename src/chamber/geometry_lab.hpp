#pragma once

#include "dre/chamber/reference.hpp"
#include "geometry_cells.hpp"

#include <array>

namespace dre::chamber {

enum class GeometryEngine { sphere_orchard, torus_reef, nebula, cell_vault, count };
enum class ReefTraversal {
    full, bounded, quartic, hybrid, guarded, bounded_guard, adaptive_guard, squared_guard, polynomial_guard,
    interval_guard, adaptive_interval, annular_guard, adaptive_annular, banded_guard
};
inline constexpr std::array<std::string_view,4> geometry_engines{
    "SPHERE ORCHARD", "TORUS REEF", "POLYNOMIAL NEBULA", "APOLLONIUS VAULT"
};
inline constexpr Camera geometry_camera{{0,0,0},0,0};
inline constexpr std::array<std::string_view,6> lab_view_names{
    "SHADED","DEPTH","WIRE","CONTOUR","EDGES","WORK"
};

inline constexpr unsigned lab_scene_view_count = 5;

struct GeometryWork {
    std::uint64_t queries{}, covered{}, pruned{}, fallbacks{};
    bool bounded{};
    bool intervals{};
};

enum class ReefFallback { grazing, exit, exhaustion, count };
struct ReefProfile {
    struct Stage { std::uint64_t rays{}, quartics{}, nanoseconds{}; };
    std::array<Stage,static_cast<unsigned>(ReefFallback::count)> stages{};
};

GeometryWork render_geometry(GeometryEngine engine, Diagnostic view, const Camera& camera,
                             unsigned width, unsigned height, std::span<std::uint32_t> pixels,
                             std::span<float> depth = {}, ReefTraversal reef = ReefTraversal::full,
                             ReefProfile* profile = nullptr, CellTraversal cells = CellTraversal::analytic);
void render_depth_diagnostic(Diagnostic view, unsigned width, unsigned height,
                             std::span<const float> depth, std::span<std::uint32_t> pixels);

}
