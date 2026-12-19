#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace wheel {
constexpr int hz = 120;
enum class Surface { pavement, gravel };
struct Input {
  int turn = 0;
  bool gas = false, brake = false, reset = false;
};

// Small-angle body response about the axles. State is radians and rad/s.
struct Spring {
  double angle = 0, rate = 0;
  bool operator==(const Spring &) const = default;
  void settle(double target) {
    rate += (144 * (target - angle) - 17 * rate) / hz;
    angle += rate / hz;
  }
};
struct Handling {
  // Virtual front axle, in radians. Keyboard lock falls as speed rises.
  static constexpr double wheelbase = 2.45, halfTrack = .74;
  double steer = 0;
  static double lock(double speed) {
    return std::atan(wheelbase / (4.1 + speed * speed / 8.4));
  }
  double wheelAngle(int side) const {
    double t = std::tan(steer);
    return std::atan(t / (1 - side * halfTrack * t / wheelbase));
  }
  int gear = 1;
  double rpm = 850;
  Spring pitch, roll;
  bool operator==(const Handling &) const = default;
  static constexpr std::array ratios{3.55, 2.06, 1.35};
  static constexpr double tire = .30, finalDrive = 4.1, mass = 1080;
  double gearing() const { return ratios[gear - 1] * finalDrive; }
  double shaft(double speed) const {
    return std::max(850., speed * gearing() * 60 / (6.283185307179586 * tire));
  }
  // Ideal automatic clutch at idle. Hysteresis avoids alternating gears.
  double drive(double speed) {
    if (shaft(speed) > 4900 && gear < 3)
      ++gear;
    else if (shaft(speed) < 2200 && gear > 1)
      --gear;
    rpm = shaft(speed);
    double torque = 124 - std::abs(rpm - 3350) * .008;
    return torque * gearing() * .88 / (mass * tire);
  }
  static double grip(Surface surface) {
    return 9.81 * (surface == Surface::pavement ? .91 : .46);
  }
  double update(double &speed, Input in, Surface surface) {
    double limit = grip(surface);
    double power = drive(speed);
    double requested = in.brake ? -7.5 : in.gas ? power : -.25;
    double before = speed;
    speed =
        std::clamp(speed + std::clamp(requested, -limit, limit) / hz, 0., 24.);
    rpm = shaft(speed);
    double longitudinal = (speed - before) * hz;
    double available =
        std::sqrt(std::max(0., limit * limit - longitudinal * longitudinal));
    double maxAngle = lock(speed);
    double target = in.turn * maxAngle;
    double step = maxAngle * (in.turn ? 4. : 6.) / hz;
    steer += std::clamp(target - steer, -step, step);
    double desired = speed * speed * std::tan(steer) / wheelbase;
    double lateral = std::clamp(desired, -available, available);
    pitch.settle(longitudinal * .008);
    roll.settle(-lateral * .009);
    return speed > 0 ? lateral / (speed * hz) : 0;
  }
};
} // namespace wheel
