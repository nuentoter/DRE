#pragma once
#include "fleet.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace wheel {
constexpr int hz = 120;
enum class Surface { pavement, gravel, grass };
struct Input {
  int turn = 0;
  bool gas = false, brake = false, reset = false, down = false;
};

// Small-angle body response about the axles. State is radians and rad/s.
struct Spring {
  double angle = 0, rate = 0;
  bool operator==(const Spring &) const = default;
  void settle(double target, const Vehicle &v) {
    if (v.low) {
      // Digressive damping and progressive bump stop from Hill demake.
      double speed = std::abs(rate);
      double fast = std::max(0., speed - .6);
      double damping = std::copysign(
          v.damper * (std::min(speed, .6) + (rate >= 0 ? .25 : .65) * fast) *
              (rate >= 0 ? .7 : 1.15),
          rate);
      double bump = std::max(0., std::abs(angle) - .08) / .02;
      double stop = std::copysign(
          .02 * (bump * bump + 4 * std::max(0., bump - 1)), angle);
      rate +=
          (v.spring * (target - angle - stop) - damping) * 4 / (v.mass * hz);
      angle += rate / hz;
      return;
    }
    rate += (144 * (target - angle) - 17 * rate) / hz;
    angle += rate / hz;
  }
};
struct Handling {
  // Virtual front axle, in radians. Keyboard lock falls as speed rises.
  Build build;
  const Vehicle &spec() const { return fleet[build.model]; }
  bool reversing = false, wasDown = false;
  std::array<double, 4> omega{}, spin{};
  int lockTicks = 0;
  bool stopped() const {
    return std::all_of(omega.begin(), omega.end(),
                       [](double w) { return w == 0; });
  }
  static constexpr double wheelbase = 2.45;
  double steer = 0;
  static double lock(double speed) {
    return std::atan(wheelbase / (4.1 + speed * speed / 8.4));
  }
  double wheelAngle(int side) const {
    double t = std::tan(steer);
    return std::atan(t / (1 - side * spec().track * .5 * t / spec().base));
  }
  int gear = 1;
  double rpm = 850;
  Spring pitch, roll;
  bool operator==(const Handling &) const = default;
  double gearing() const {
    const auto &p = spec();
    double ratio = reversing   ? p.reverse
                   : gear == 1 ? p.first
                   : gear == 2 ? p.second
                               : 1.35;
    return ratio * (build.low ? p.low : p.high) *
           (build.shortGears ? 1.22 : 1.);
  }
  double shaft(double speed) const {
    return std::max(build.model ? 750. : 850.,
                    std::abs(speed) * gearing() * 60 /
                        (6.283185307179586 * spec().radius));
  }
  double drive(double speed) {
    const auto &p = spec();
    if (reversing)
      gear = 1;
    else if (shaft(speed) > (build.model ? 4200 : 4900) &&
             gear < (build.model ? 2 : 3))
      ++gear;
    else if (shaft(speed) < 2200 && gear > 1)
      --gear;
    rpm = shaft(speed);
    double torque =
        std::max(.45 * p.torque,
                 p.torque - std::abs(rpm - (build.model ? 2750 : 3350)) * .008);
    return torque * gearing() * .88 / (p.mass * p.radius);
  }
  static double grip(Surface surface) {
    return 9.81 * (surface == Surface::pavement ? .91 : surface == Surface::grass ? .38 : .46);
  }
  // Hill demake axle_forces and axle_engagement, expressed as force / mass.
  std::array<double, 2> delivery{};
  double axle(int index, double request, double left, double right) {
    double capacity = build.locked ? left + right : 2 * std::min(left, right);
    double &value = delivery[index];
    value = std::min(value, capacity);
    double target = std::min(request, capacity);
    value += (target - value) *
             (1 - std::exp(-1. / (hz * (target > value ? .08 : .04))));
    return value;
  }
  double update(double &speed, Input in, Surface surface, double grade = 0) {
    double limit = grip(surface);
    const auto &p = spec();
    // A brake press cannot turn into reverse simply because it was held.
    if (in.down && !wasDown && !in.gas && !in.brake && stopped())
      reversing = true;
    wasDown = in.down;
    if (in.gas && speed >= 0)
      reversing = false;
    bool braking = in.brake || (in.down && !reversing) || (in.gas && speed < 0);
    bool powering = !braking && (reversing ? in.down : in.gas);
    double power = drive(speed);
    double before = speed;
    if (!powering)
      delivery = {};
    if (powering) {
      // Equal torque on an open axle is limited by the less loaded side.
      double transfer = std::min(.38, std::abs(roll.angle) * 3);
      double capacity = limit * (build.rearOnly ? .5 : 1.) *
                        (build.locked ? 1. : 1. - transfer);
      double top = reversing ? 6. : p.top;
      if (build.low)
        top = std::min(top, 5000 * p.radius * .104719755 / gearing());
      double accel = std::min(power, capacity);
      if (build.model) {
        double rear = std::clamp(.5 + pitch.angle * 2, .35, .65);
        double request = build.rearOnly ? power : power * .5;
        auto force = [&](int index, double load) {
          double half = limit * load * .5;
          return axle(index, request, half * (1 - transfer),
                      half * (1 + transfer));
        };
        accel = force(0, rear) + (build.rearOnly ? 0 : force(1, 1 - rear));
      }
      speed += (reversing ? -1 : 1) * accel / hz;
      if (std::abs(speed) > top && std::abs(speed) > std::abs(before))
        speed =
            std::copysign(std::max(top, std::abs(before) - .25 / hz), speed);
    } else {
      double decel = braking ? std::min(7.5, limit) : .25;
      speed = std::copysign(std::max(0., std::abs(speed) - decel / hz), speed);
    }
    if (surface == Surface::grass && !braking) {
      double drag = .52 + .004 * speed * speed;
      speed = std::copysign(std::max(0., std::abs(speed) - drag / hz), speed);
    }
    if (build.model && speed != 0) {
      double uphill = 9.81 * grade / std::sqrt(1 + grade * grade);
      speed -= uphill / hz;
      // Hold a hill start until the driven axles have taken up the load.
      if (powering && before == 0 && (reversing ? speed > 0 : speed < 0))
        speed = 0;
      if (!powering && before * speed <= 0)
        speed = 0;
    }
    rpm = shaft(speed);
    double longitudinal = (speed - before) * hz;
    double available =
        std::sqrt(std::max(0., limit * limit - longitudinal * longitudinal));
    double maxAngle = build.model
                          ? std::atan(p.base / (p.base / std::tan(p.lock) +
                                                speed * speed / 8.4))
                          : lock(speed);
    double target = in.turn * maxAngle;
    double step = maxAngle * (in.turn ? 4. : 6.) / hz;
    steer += std::clamp(target - steer, -step, step);
    double desired = speed * speed * std::tan(steer) / p.base;
    double lateral = std::clamp(desired, -available, available);
    pitch.settle(longitudinal * .008, p);
    roll.settle(-lateral * .009, p);
    double yawRate = speed != 0 ? lateral / speed : 0;
    // Brake torque arrests tyre rotation faster than a sliding chassis.
    // Keep a brief lock during pedal transfer, then roll up to road speed.
    if (braking)
      lockTicks = hz / 8;
    else if (powering)
      lockTicks = 0;
    else if (lockTicks)
      --lockTicks;
    for (int i = 0; i < 4; i++) {
      int side = i % 2 ? 1 : -1;
      double rolling = (speed - side * yawRate * p.track * .5) / p.radius;
      bool driven = i < 2 || !build.rearOnly;
      double target = build.locked && driven ? speed / p.radius : rolling;
      if (braking) {
        omega[i] = std::copysign(
            std::max(0., std::abs(omega[i]) - 18 / (p.radius * hz)), omega[i]);
        if (speed == 0)
          omega[i] = 0;
      } else if (powering && reversing && driven && speed > 0) {
        omega[i] = std::max(-6 / p.radius, omega[i] - power / (p.radius * hz));
      } else if (speed == 0)
        omega[i] = 0;
      else if (!lockTicks || omega[i] != 0)
        omega[i] += (target - omega[i]) * (1 - std::exp(-18. / hz));
      spin[i] = std::remainder(spin[i] + omega[i] / hz, 6.283185307179586);
    }
    return yawRate / hz;
  }
};
} // namespace wheel
