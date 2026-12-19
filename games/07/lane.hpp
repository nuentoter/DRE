#pragma once
#include "collision.hpp"
#include "handling.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace wheel {

struct Gate {
  double x, z;
};
constexpr std::array<Gate, 4> gates{
    {{2.5, 25.6}, {-.5, 33.1}, {2.5, 40.5}, {-.5, 47.7}}};
constexpr double opening = 2, halfWidth = .85, halfLength = 1.9;
// Tick-indexed tape, including a stopped hold before the reset edge.
constexpr Input tape(int tick) {
  if (tick < 360)
    return {0, true};
  if (tick < 680)
    return {std::array{1, -1, -1, 1, 1, -1, -1, 1}[(tick - 360) / 40]};
  if (tick == 1080)
    return {0, false, false, true};
  return {0, false, tick >= 760};
}
enum class Result { running, missed, finished };
enum class Mode { slalom, control, braking, county };
struct Car {
  Surface surface = Surface::pavement;
  Mode mode = Mode::slalom;
  Handling handling;
  static Car start(Mode mode, Surface surface = Surface::pavement) {
    Car car;
    car.mode = mode;
    car.surface = surface;
    if (mode == Mode::braking) {
      car.speed = 12;
      car.handling.drive(12);
    }
    return car;
  }
  double x = 0, z = 0, speed = 0, yaw = 0;
  int passed = 0;
  int lights() const {
    return mode == Mode::county && passed > 0 ? 1 + (passed - 1) % 3 : passed;
  }
  int steering = 0;
  Result result = Result::running;
  bool operator==(const Car &) const = default;
  Footprint footprint() const {
    const auto &p = handling.spec();
    return {x,
            z,
            std::sin(yaw),
            std::cos(yaw),
            handling.build.model ? p.track * .61 : halfWidth,
            p.front,
            p.rear};
  }
  void stopImpact() {
    speed = 0;
    handling.omega = {};
    handling.delivery = {};
    handling.gear = 1;
    handling.rpm = handling.shaft(0);
  }
  void step(Input in, double grade = 0) {
    if (in.reset) {
      *this = start(mode, surface);
      return;
    }
    if (result != Result::running)
      return;
    double oldX = x, oldYaw = yaw;
    steering = in.turn;
    if (mode == Mode::control) {
      speed = std::clamp(speed + (in.brake ? -6.
                                  : in.gas ? 4.
                                           : -.25) /
                                     hz,
                         0., 18.);
      yaw += speed / hz * std::tan(in.turn * .32) / 2.45;
    } else
      yaw += handling.update(speed, in, surface, grade);
    double ds = speed / hz, prev = z;
    double s = std::sin(yaw), c = std::cos(yaw);
    x += ds * s;
    z += ds * c;
    if (mode == Mode::braking || mode == Mode::county)
      return;
    if (std::abs(x) + halfWidth * std::abs(c) + halfLength * std::abs(s) > 7 ||
        z < -4 || z > 70)
      result = Result::missed;
    auto hull = footprint();
    for (auto gate : gates)
      for (int side : {-1, 1})
        if (hull.hits({gate.x + side * opening, gate.z, .17, .17}))
          result = Result::missed;
    if (result == Result::missed) {
      x = oldX;
      z = prev;
      yaw = oldYaw;
      stopImpact();
      return;
    }
    if (passed < int(gates.size()) && prev < gates[passed].z &&
        z >= gates[passed].z) {
      if (std::abs(x - gates[passed].x) > opening)
        result = Result::missed;
      else
        ++passed;
    }
    if (result == Result::running && passed == 4 && z >= 62 && speed == 0)
      result = Result::finished;
  }
};
// Distance-triggered steering allows the same demonstration on both surfaces.
inline Input demonstration(const Car &c) {
  int turn = c.z < 16.85   ? 0
             : c.z < 20    ? 1
             : c.z < 27.65 ? -1
             : c.z < 35.30 ? 1
             : c.z < 42.95 ? -1
             : c.z < 47.65 ? 1
                           : 0;
  return {turn, c.speed < 5.25 && c.z < 62, c.z >= 62};
}
// Accumulate integer nanoseconds scaled by the tick frequency. Rendering
// can run less or more frequently than the input tape.
struct Clock {
  std::int64_t remainder = 0;
  template <class F> void advance(std::int64_t ns, F tick) {
    remainder += ns * hz;
    while (remainder >= 1000000000) {
      remainder -= 1000000000;
      tick();
    }
  }
};
} // namespace wheel
