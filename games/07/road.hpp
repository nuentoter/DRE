#pragma once
#include "junction.hpp"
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
  double shutter = 0;
  Junction traffic;
  void animate(const Car &car) {
    bool near = car.x > 1.0 && std::abs(car.z - 1) < 6;
    shutter = std::clamp(shutter + (near ? 2.5 : -1.) / hz, 0., 1.);
    if (std::abs(car.z - Junction::z) <= 52)
      traffic.update(car, at(Junction::z).x);
    else
      traffic = {};
  }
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
  void turnAround(Car &c) const {
    if (c.mode != Mode::county || c.result == Result::missed)
      return;
    double before = c.yaw;
    c.yaw = std::remainder(c.yaw + std::numbers::pi, 2 * std::numbers::pi);
    if (blocked(c.footprint())) {
      c.yaw = before;
      return;
    }
    c.result = Result::running;
  }
  Input pilot(const Car &c) const {
    if (traffic.yield(c))
      return {0, false, true};
    double ahead = std::cos(c.yaw) < 0 ? -12. : 12.;
    double target = std::atan2(at(c.z + ahead).x - c.x, ahead);
    double error = std::remainder(target - c.yaw, 2 * std::numbers::pi);
    return {int(error > .007) - int(error < -.007), c.speed < 13};
  }
  bool blocked(const Footprint &h) const {
    if (h.z < -60 || h.z > end() + 60)
      return true;
    // Most ticks are well inside both shoulders. Bound the local centreline
    // over the actual length of the car, including samples across a seam.
    double reach =
        std::max(h.front, h.rear) * std::abs(h.c) + h.width * std::abs(h.s);
    double span =
        std::max(h.front, h.rear) * std::abs(h.s) + h.width * std::abs(h.c);
    int first = int(std::floor((h.z - reach - .18) / spacing));
    int last = int(std::ceil((h.z + reach + .18) / spacing));
    bool near = false;
    for (int i = first; i <= last; i++) {
      double x = row(i).x;
      if (std::abs(x - h.x) + span > 6.3)
        near = true;
      if (i % 4 == 0)
        for (int side : {-1, 1}) {
          if (hasMarker(i, side) && h.hits(marker(x, i * spacing, side)))
            return true;
          if (i > 0 && i <= total * steps && i % steps == 0 &&
              h.hits(gantry(x, i * spacing, side)))
            return true;
        }
    }
    if (traffic.active && std::abs(h.z - Junction::z) < 6 &&
        h.hits(traffic.van(at(Junction::z).x)))
      return true;
    if (h.z < 10 && h.x > 3) {
      for (auto wall : workshopWalls)
        if (h.hits(wall))
          return true;
      if ((shutter < .75 && h.hits(door)) || h.hits(bollard(-1)) ||
          h.hits(bollard(1)))
        return true;
      // The side walls enclose the service floor beyond the shoulder.
      if (h.z >= -1.85 && h.z <= 3.85 && shutter >= .75)
        return false;
    }
    if (!near)
      return false;
    // Each edge and road strip is linear. Test corners and strip breaks.
    auto edge = [&](double u, double v, double du, double dv) {
      double x = h.x + u * h.c + v * h.s, z = h.z - u * h.s + v * h.c;
      if (std::abs(x - at(z).x) > shoulder)
        return true;
      double dx = du * h.c + dv * h.s, dz = dv * h.c - du * h.s;
      if (dz != 0)
        for (int i = first; i <= last; i++) {
          double t = (i * spacing - z) / dz;
          if (t > 0 && t < 1 && std::abs(x + t * dx - row(i).x) > shoulder)
            return true;
        }
      return false;
    };
    return edge(-h.width, -h.rear, 2 * h.width, 0) ||
           edge(h.width, h.front, -2 * h.width, 0) ||
           edge(h.width, -h.rear, 0, h.front + h.rear) ||
           edge(-h.width, h.front, 0, -h.front - h.rear);
  }
  void drive(Car &c, Input input) const {
    double x = c.x, z = c.z, yaw = c.yaw;
    c.step(input, c.handling.build.model ? at(c.z).dy * std::cos(c.yaw) : 0);
    if (c.result != Result::running)
      return;
    if (blocked(c.footprint())) {
      double dx = c.x - x, dz = c.z - z, da = c.yaw - yaw;
      auto place = [&](double t) {
        c.x = x + t * dx;
        c.z = z + t * dz;
        c.yaw = yaw + t * da;
      };
      place(0);
      if (blocked(c.footprint()))
        c.result = Result::missed;
      else {
        double lo = 0, hi = 1;
        for (int i = 0; i < 10; i++) {
          double mid = (lo + hi) * .5;
          place(mid);
          if (blocked(c.footprint()))
            hi = mid;
          else
            lo = mid;
        }
        place(lo);
      }
      c.stopImpact();
    } else if ((c.z >= end() && std::cos(c.yaw) > 0) ||
               (c.z <= 0 && std::cos(c.yaw) < 0))
      c.result = Result::finished;
    c.passed = std::clamp(int(c.z / length), 0, total);
  }
};
} // namespace wheel
