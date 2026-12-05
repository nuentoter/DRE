#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace dre::chamber {

struct Vec3 { double x, y, z; bool operator==(const Vec3&) const = default; };
constexpr Vec3 operator+(Vec3 a, Vec3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
constexpr Vec3 operator-(Vec3 a, Vec3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
constexpr Vec3 operator*(Vec3 v, double scale) { return {v.x*scale,v.y*scale,v.z*scale}; }
constexpr double dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }

struct Color { std::uint8_t r, g, b; bool operator==(const Color&) const = default; };
enum class MaterialPattern : std::uint8_t { flat, stone };
struct Box {
    Vec3 center, half_extent;
    Color color;
    std::uint16_t phase = 0;
    bool animated = false;
    bool emissive = false;
    bool solid = true;
    MaterialPattern pattern = MaterialPattern::flat;
    float lift = 0;
};
struct Tile { Vec3 center; Color color; MaterialPattern pattern = MaterialPattern::flat; };
struct Light { Vec3 position; Color color; double power; bool operator==(const Light&) const = default; };
struct LocalLight { Light light; double radius; };
struct Surface {
    std::array<Vec3,3> vertices;
    Vec3 normal;
    Color color;
    bool emissive = false;
    bool walkable = false;
    MaterialPattern pattern = MaterialPattern::flat;
};
struct Camera {
    Vec3 position{0, 2.2, 2.1};
    double yaw = 0, pitch = -0.075;
    double vertical_fov = 1.0471975511965976;
    double near_z = 0.1, far_z = 60;
    bool operator==(const Camera&) const = default;
};

enum class Room { chamber, street, forest, throne, labyrinth, neon_district, horizon, chaos_chamber, wilderness, world_lab, dimensional_passage };
enum class Detail : unsigned { double_density = 2, triple_density, quadruple_density };
inline constexpr Detail default_detail = Detail::double_density;

constexpr unsigned environment_id(Room room) {
    switch (room) {
        case Room::neon_district: return 4;
        case Room::horizon: return 5;
        case Room::chaos_chamber: return 6;
        case Room::wilderness: return 3;
        default: return 0;
    }
}
constexpr Detail next_detail(Detail detail) {
    return detail == Detail::quadruple_density ? default_detail
                                              : static_cast<Detail>(static_cast<unsigned>(detail)+1);
}

enum class Scenario : unsigned {
    static_room = 1, cube, camera, light, camera_cube, cube_light, dynamic, stress
};
inline constexpr std::uint32_t baseline_seed = 12345;
inline constexpr unsigned max_stress_objects = 4096;
inline constexpr unsigned ticks_per_second = 60;

struct MazeConfig {
    unsigned size = 16;
    double spacing = 4;
    double height = 3.5;
};

struct MazeTopology {
    MazeConfig config;
    // Row-major cells. Low bits mark passages in +Z, +X, -Z, -X order.
    // The gate can temporarily block a passage without altering this topology.
    std::vector<unsigned char> exits;
};

// Sorted, disjoint runs of decorative surfaces with conservative world-space bounds.
struct DecorativeSurfaceBatch {
    std::size_t first, count;
    Vec3 center, half_extent;
};

struct Scene {
    std::vector<Box> boxes;
    std::vector<Tile> tiles;
    std::vector<Surface> surfaces;
    std::vector<DecorativeSurfaceBatch> decorative_batches;
    std::vector<LocalLight> lights;
    Light stationary{};
    MazeTopology maze;
    std::size_t payload_bytes() const;
    std::size_t source_triangles() const { return 12*boxes.size()+2*tiles.size()+surfaces.size(); }
};
struct State {
    Camera camera;
    Light moving{};
    double cube_angle = 0;
    double lift_fraction = 0;
    bool operator==(const State&) const = default;
};

Scene make_scene(Scenario scenario, unsigned stress_objects = 256, std::uint32_t seed = baseline_seed);
State sample(Scenario scenario, std::uint64_t tick);
Scene make_room(Room room, Scenario scenario, unsigned stress_objects, std::uint32_t seed,
                MazeConfig maze = {}, Detail detail = default_detail);
State room_state(Room room, Scenario scenario, std::uint64_t tick, MazeConfig maze = {});
Vec3 box_center(const Box& box, const State& state);
inline bool box_dynamic(const Box& box) { return box.animated || box.lift != 0; }
double box_yaw(const Box& box, const State& state);

} // namespace dre::chamber
