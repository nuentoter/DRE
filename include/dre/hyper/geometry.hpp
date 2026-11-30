#pragma once
#include "dre/hyper/math.hpp"
#include <span>
#include <string_view>
#include <vector>
#include <optional>
#include <cstdint>

namespace dre::hyper {
using Point = Vector<3>;
using Point4 = Vector<4>;
enum class Kind { sphere, cube, simplex };
enum class View { section, orthographic, perspective };
struct Provider {
    Kind kind;
    std::string_view name, representation, parameters, operations, limits;
    unsigned dimensions, vertices, edges, faces, cells;
    double unit_bound;
};
std::span<const Provider> providers();
struct Settings {
    Kind kind = Kind::sphere;
    View view = View::section;
    double w = 0, radius = 1, eye = 4;
    std::array<double,6> angles{};
    unsigned rings = 10;
    bool operator==(const Settings&) const = default;
};
struct Polytope {
    std::vector<Point4> vertices;
    std::vector<std::array<unsigned,2>> edges;
    std::vector<std::uint16_t> faces, cells; // Vertex membership masks.
};
const Polytope& polytope(Kind kind);
struct Triangle { Point a,b,c; bool operator==(const Triangle&) const = default; };
struct Mesh { std::vector<Triangle> triangles; unsigned intersections = 0; };
std::optional<double> sphere_section(double radius, double w);
double sphere_distance(Point4 point, double radius);
Point4 transformed(Point4 point, const Settings& settings);
Mesh generate(const Settings& settings);

class Cache {
    std::optional<Settings> key_;
    Mesh mesh_;
public:
    std::uint64_t hits{}, misses{}, invalidations{}, intersections{};
    const Mesh& get(const Settings& settings, bool retain);
    void invalidate();
    std::size_t bytes() const { return sizeof(*this)+mesh_.triangles.capacity()*sizeof(Triangle); }
};
} // namespace dre::hyper
