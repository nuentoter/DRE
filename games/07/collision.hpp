#pragma once
#include <cmath>

namespace wheel {
struct Obstacle {
  double x, z, rx, rz;
};
// The vehicle origin is between the axles. Long beds extend farther aft.
struct Footprint {
  double x, z, s, c, width, front, rear;
  bool hits(Obstacle box) const {
    double offset = (front - rear) * .5, length = (front + rear) * .5;
    double dx = box.x - x - offset * s, dz = box.z - z - offset * c;
    double a = std::abs(c), b = std::abs(s);
    // Separating axes of the roadside box and the rotated body.
    return std::abs(dx) < box.rx + a * width + b * length &&
           std::abs(dz) < box.rz + b * width + a * length &&
           std::abs(dx * c - dz * s) < width + box.rx * a + box.rz * b &&
           std::abs(dx * s + dz * c) < length + box.rx * b + box.rz * a;
  }
};
inline constexpr double shoulder = 7, markerOffset = 6.4, gantryOffset = 6.9;
inline constexpr Obstacle door{6.96, 1, .04, 2.85};
inline constexpr Obstacle workshopWalls[]{{14.9, 1, .15, 4.6},
                                          {11, -3.45, 4, .15},
                                          {11, 5.45, 4, .15},
                                          {7.1, -2.725, .15, .875},
                                          {7.1, 4.725, .15, .875}};
inline bool hasMarker(int i, int side) {
  return !(i == 0 && side == 1) && i != 48;
}
inline constexpr Obstacle bollard(int side) {
  return {6.9, 1 + side * 3.1, .12, .12};
}
inline constexpr Obstacle marker(double x, double z, int side) {
  return {x + side * markerOffset, z, .09, .11};
}
inline constexpr Obstacle gantry(double x, double z, int side) {
  return {x + side * gantryOffset, z, .18, .18};
}
} // namespace wheel
