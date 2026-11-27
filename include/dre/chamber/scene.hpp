#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace dre::chamber {

struct Vec3 { double x, y, z; bool operator==(const Vec3&) const = default; };
Vec3 operator+(Vec3 a, Vec3 b);
Vec3 operator-(Vec3 a, Vec3 b);
Vec3 operator*(Vec3 v, double scale);
double dot(Vec3 a, Vec3 b);

struct Color { std::uint8_t r, g, b; bool operator==(const Color&) const = default; };
struct Box {
    Vec3 center, half_extent;
    Color color;
    std::uint16_t phase = 0;
    bool animated = false;
    bool emissive = false;
    bool solid = true;
};
struct Tile { Vec3 center; Color color; };
struct Light { Vec3 position; Color color; double power; bool operator==(const Light&) const = default; };
struct LocalLight { Light light; double radius; };
struct Surface {
    std::array<Vec3,3> vertices;
    Vec3 normal;
    Color color;
    bool emissive = false;
    bool walkable = false;
};
struct Camera {
    Vec3 position{0, 2.2, 2.1};
    double yaw = 0, pitch = -0.075;
    double vertical_fov = 1.0471975511965976;
    double near_z = 0.1, far_z = 60;
    bool operator==(const Camera&) const = default;
};

enum class Room { chamber, street, forest };

enum class Scenario : unsigned {
    static_room = 1, cube, camera, light, camera_cube, cube_light, dynamic, stress
};
inline constexpr std::uint32_t baseline_seed = 12345;
inline constexpr unsigned max_stress_objects = 4096;
inline constexpr unsigned ticks_per_second = 60;

struct Scene {
    std::vector<Box> boxes;
    std::vector<Tile> tiles;
    std::vector<Surface> surfaces;
    std::vector<LocalLight> lights;
    Light stationary{};
    std::size_t payload_bytes() const;
};
struct State {
    Camera camera;
    Light moving{};
    double cube_angle = 0;
};

Scene make_scene(Scenario scenario, unsigned stress_objects = 256, std::uint32_t seed = baseline_seed);
State sample(Scenario scenario, std::uint64_t tick);
Scene make_room(Room room, Scenario scenario, unsigned stress_objects, std::uint32_t seed);
State room_state(Room room, Scenario scenario, std::uint64_t tick);
double box_yaw(const Box& box, const State& state);

} // namespace dre::chamber
