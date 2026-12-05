#pragma once
#include "math_geometry.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>
namespace dre::experiment {
using namespace math_geometry;
using math_geometry::intersect;
enum class Engine { Pythagorean, Euclidean };
struct Object {
    Radial radial;
    std::array<Plane, 6> planes;
    std::uint32_t color;
};
inline Vec unit(Vec v) { return v * (1 / std::sqrt(dot(v, v))); }
inline Object construct(Vec c, double base, unsigned n, unsigned d, std::uint32_t color) {
    if (!(base > 0) || !n || !d)
        throw std::invalid_argument("ratio");
    double r = base * n / d;
    Object o{{c, base, n, d}, {}, color};
    o.planes = {Plane{{1, 0, 0}, c.x + r}, Plane{{-1, 0, 0}, -c.x + r},
                Plane{{0, 1, 0}, c.y + r}, Plane{{0, -1, 0}, -c.y + r},
                Plane{{0, 0, 1}, c.z + r}, Plane{{0, 0, -1}, -c.z + r}};
    return o;
}
class Scene {
  public:
    using Objects = std::vector<Object>;
    const std::shared_ptr<const Objects> &snapshot() const { return objects; }
    void rebuild(unsigned phase) {
        auto next = std::make_shared<Objects>();
        next->reserve(36);
        for (int y = -2; y <= 2; ++y)
            for (int x = -3; x <= 3; ++x) {
                const int distance = x * x + y * y;
                next->push_back(construct({x * 1.7, y * 1.7, 9 + 0.35 * (distance % 4)}, 0.65,
                                          unsigned(3 + distance % 3), 4, 0x80b0d0));
            }
        next->push_back(construct({std::sin(phase * .1) * 2, 0, 5}, 1, 3, 4, 0xe5a050));
        objects = std::move(next);
    }

  private:
    std::shared_ptr<const Objects> objects;
};
struct Frame {
    unsigned w, h;
    std::vector<std::uint32_t> pixels;
};
class Renderer {
    Frame frame;
    bool valid = false;
    Engine last{};
    double last_camera = 0;
    // Holding the immutable snapshot keeps its address unique until the cache is replaced.
    std::shared_ptr<const Scene::Objects> last_objects;

  public:
    std::uint64_t queries = 0;
    Renderer(unsigned w, unsigned h) : frame{w, h, {}} {
        if (!w || !h || w > 8192 || h > 8192)
            throw std::invalid_argument("dimensions");
        frame.pixels.resize(std::size_t(w) * h);
    }
    const Frame &render(const Scene &scene, Engine engine, double camera = 0, bool reuse = true) {
        const auto &objects = scene.snapshot();
        queries = 0;
        if (reuse && valid && last_objects == objects && last == engine && last_camera == camera)
            return frame;
        Vec light = unit({-1, 2, -3});
        for (unsigned y = 0; y < frame.h; ++y)
            for (unsigned x = 0; x < frame.w; ++x) {
                Ray ray{{camera, 0, 0},
                        {(2.0 * x + 1 - frame.w) / frame.h, (frame.h - 2.0 * y - 1) / frame.h, 1}};
                Hit best;
                std::uint32_t color = 0;
                if (objects)
                    for (const auto &o : *objects) {
                        ++queries;
                        Hit h = engine == Engine::Pythagorean
                                    ? intersect(ray, o.radial)
                                    : intersect(ray, std::span<const Plane>(o.planes));
                        if (h.found && h.t < best.t) {
                            best = h;
                            color = o.color;
                        }
                    }
                std::uint32_t p = 0xff101820;
                if (best.found) {
                    double s = .18 + .82 * std::max(0.0, dot(best.normal, light));
                    p = 0xff000000;
                    for (unsigned shift : {0u, 8u, 16u})
                        p |= std::uint32_t(((color >> shift) & 255) * s) << shift;
                }
                frame.pixels[std::size_t(y) * frame.w + x] = p;
            }
        valid = true;
        last_objects = objects;
        last = engine;
        last_camera = camera;
        return frame;
    }
};
} // namespace dre::experiment
