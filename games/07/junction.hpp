#pragma once
#include "lane.hpp"
namespace wheel {
// One local crossing driver. Positions are relative to the seeded junction.
struct Junction {
  static constexpr double z = 96;
  double offset = 16;
  int wait = 0;
  bool active = false, committed = false, stalled = false;
  Obstacle van(double centre) const { return {centre + offset, z, 2.25, .97}; }
  bool occupiesRoad() const { return active && std::abs(offset) < 10; }
  bool yield(const Car &c) const {
    double ahead = (z - c.z) * (std::cos(c.yaw) < 0 ? -1 : 1);
    return occupiesRoad() && ahead > 0 &&
           ahead < 10 + c.speed * c.speed /
                            (c.surface == Surface::gravel ? 8. : 13.);
  }
  void update(const Car &c, double centre) {
    if (std::abs(c.z - z) > 52) {
      *this = {};
      return;
    }
    active = true;
    if (wait) {
      --wait;
      return;
    }
    if (!committed && offset <= 11) {
      double dz = z - c.z, v = c.speed * std::cos(c.yaw);
      if (std::abs(dz) < 8 ||
          (dz * v > 0 && std::abs(dz) < 8 + 2.5 * std::abs(v)))
        return;
      committed = true;
    }
    double old = offset;
    offset -= 7. / hz;
    if (c.footprint().hits(van(centre))) {
      offset = old;
      return;
    }
    if (!stalled && offset <= 0) {
      stalled = true;
      wait = 3 * hz;
    }
    if (offset < -30) {
      offset = 30;
      committed = false;
      wait = hz * 2;
    }
  }
};
} // namespace wheel
