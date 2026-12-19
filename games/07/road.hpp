#pragma once
#include "lane.hpp"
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
                       steps = length / spacing, end = count * length;
  using Sector = std::array<Row, steps + 1>;
  unsigned seed;
  std::array<Sector, count> sectors;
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
  explicit Road(unsigned seed = 7) : seed(seed) {
    for (int i = 0; i < count; i++)
      sectors[i] = generate(seed, i);
  }
  const Row &row(int i) const {
    i = std::clamp(i, 0, count * steps);
    return sectors[std::min(count - 1, i / steps)]
                  [i == count * steps ? steps : i % steps];
  }
  struct Centre {
    double x, y, dx, dy;
  };
  Centre at(double z) const {
    double u = std::clamp(z, 0., double(end)) / spacing;
    int i = int(u);
    double t = u - i;
    auto &a = row(i), &b = row(i + 1);
    Centre out{};
    out.x = std::lerp(a.x, b.x, t);
    out.y = std::lerp(a.y, b.y, t);
    out.dx = std::lerp(a.dx, b.dx, t);
    out.dy = std::lerp(a.dy, b.dy, t);
    return out;
  }
  Input pilot(const Car &c) const {
    double target = std::atan2(at(c.z + 12).x - c.x, 12.);
    double error = target - c.yaw;
    return {int(error > .007) - int(error < -.007), c.speed < 13};
  }
  void drive(Car &c, Input input) const {
    c.step(input);
    if (c.result != Result::running)
      return;
    auto r = at(c.z);
    double angle = c.yaw - std::atan(r.dx);
    double margin = halfWidth * std::abs(std::cos(angle)) +
                    halfLength * std::abs(std::sin(angle));
    if (c.z < -4 || std::abs(c.x - r.x) + margin > 6.5)
      c.result = Result::missed;
    else if (c.z >= end)
      c.result = Result::finished;
    c.passed = std::clamp(int(c.z / length), 0, count);
  }
};
} // namespace wheel
