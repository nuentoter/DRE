#pragma once
#include "lane.hpp"
#include <numbers>
#include <vector>
namespace wheel {
// All random choices are addressed by seed, global sample and purpose.
// Sectors share their end row without relying on a neighbour's cache.
inline unsigned noise(unsigned seed, int index, unsigned channel) {
  unsigned v = seed + unsigned(index) * 0x9e3779b9u + channel * 0x85ebca6bu;
  v = (v ^ (v >> 16)) * 0x7feb352du;
  v = (v ^ (v >> 15)) * 0x846ca68bu;
  return v ^ (v >> 16);
}
struct Row {
  double x, y, dx, dy;
  std::array<double, 6> terrain{};
  bool operator==(const Row &) const = default;
};
struct Road {
  static constexpr int length = 128, count = 3, spacing = 2,
                       steps = length / spacing, countyCount = 64, slots = 4;
  using Sector = std::array<Row, steps + 1>;
  unsigned seed;
  int total;
  struct Slot {
    int id = -1;
    Sector samples{};
  };
  // Consecutive IDs occupy distinct slots throughout the visible window.
  // Keep generation synchronous so a rapid reversal never exposes a hole.
  mutable std::vector<Slot> cache;
  mutable int loads = 0, evictions = 0;
  int end() const { return total * length; }
  bool resident(int id) const { return cache[id % cache.size()].id == id; }
  const Sector &sector(int id) const {
    auto &slot = cache[id % cache.size()];
    if (slot.id != id) {
      if (slot.id >= 0)
        ++evictions;
      slot.samples = generate(seed, id);
      slot.id = id;
      ++loads;
    }
    return slot.samples;
  }
  static Row sample(unsigned seed, int z) {
    auto curve = [&](unsigned channel, double amplitude) {
      int k = z / 64;
      double t = (z % 64) / 64.;
      auto value = [&](int i) {
        if (i <= 0)
          return 0.;
        return amplitude * (double(noise(seed, i, channel) % 2001) / 1000 - 1);
      };
      double a = value(k - 1), b = value(k), c = value(k + 1), d = value(k + 2);
      double m = (c - a) * .5, n = (d - b) * .5;
      double p = 3 * (c - b) - 2 * m - n, q = 2 * (b - c) + m + n;
      return std::array{b + t * (m + t * (p + t * q)),
                        (m + t * (2 * p + t * 3 * q)) / 64};
    };
    auto [x, dx] = curve(1, 15);
    auto [y, dy] = curve(2, 3.5);
    Row r{x, y, dx, dy};
    for (unsigned i = 0; i < 6; i++) {
      double u = z % 16 / 16.;
      auto h = [&](int j) {
        return double(noise(seed, j, 10 + i) % 1000) / 1000;
      };
      r.terrain[i] = y + (.1 + std::lerp(h(z / 16), h(z / 16 + 1), u)) *
                             (i % 3 == 0   ? 1.5
                              : i % 3 == 1 ? 8
                                           : 29);
    }
    return r;
  }
  static Sector generate(unsigned seed, int index) {
    Sector rows;
    for (int i = 0; i <= steps; i++)
      rows[i] = sample(seed, index * length + i * spacing);
    return rows;
  }
  explicit Road(unsigned seed = 7, int n = count, bool stream = false)
      : seed(seed), total(n), cache(stream ? slots : n) {
    if (!stream)
      for (int id = 0; id < n; id++)
        sector(id);
  }
  static Road county(unsigned seed) { return Road(seed, countyCount, true); }
  // Copy across the cache boundary so eviction cannot invalidate a sample.
  Row row(int i) const {
    i = std::clamp(i, 0, total * steps);
    return sector(
        std::min(total - 1, i / steps))[i == total * steps ? steps : i % steps];
  }
  struct Centre {
    double x, y, dx, dy;
  };
  Centre at(double z) const {
    double u = std::clamp(z, 0., double(end())) / spacing;
    int i = int(u);
    double t = u - i;
    auto a = row(i), b = row(i + 1);
    Centre out{};
    out.x = std::lerp(a.x, b.x, t);
    out.y = std::lerp(a.y, b.y, t);
    out.dx = std::lerp(a.dx, b.dx, t);
    out.dy = std::lerp(a.dy, b.dy, t);
    return out;
  }
  // A turnaround is a navigation shortcut, preserving speed and position.
  static void turnAround(Car &c) {
    if (c.mode != Mode::county || c.result == Result::missed)
      return;
    c.yaw = std::remainder(c.yaw + std::numbers::pi, 2 * std::numbers::pi);
    c.result = Result::running;
  }
  Input pilot(const Car &c) const {
    double ahead = std::cos(c.yaw) < 0 ? -12. : 12.;
    double target = std::atan2(at(c.z + ahead).x - c.x, ahead);
    double error = std::remainder(target - c.yaw, 2 * std::numbers::pi);
    return {int(error > .007) - int(error < -.007), c.speed < 13};
  }
  void drive(Car &c, Input input) const {
    c.step(input, c.handling.build.model ? at(c.z).dy * std::cos(c.yaw) : 0);
    if (c.result != Result::running)
      return;
    auto r = at(c.z);
    double angle = c.yaw - std::atan(r.dx);
    const auto &p = c.handling.spec();
    double width = c.handling.build.model ? p.track * .61 : halfWidth;
    double extent =
        c.handling.build.model ? std::max(p.front, p.rear) : halfLength;
    double margin =
        width * std::abs(std::cos(angle)) + extent * std::abs(std::sin(angle));
    if (c.z < -60 || c.z > end() + 60 || std::abs(c.x - r.x) + margin > 6.5)
      c.result = Result::missed;
    else if ((c.z >= end() && std::cos(c.yaw) > 0) ||
             (c.z <= 0 && std::cos(c.yaw) < 0))
      c.result = Result::finished;
    c.passed = std::clamp(int(c.z / length), 0, total);
  }
};
} // namespace wheel
