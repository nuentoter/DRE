#pragma once
#include "road.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace wheel {
// One active vehicle slot. A parked record takes precedence over a new tour.
struct Garage {
  std::filesystem::path file;
  static bool inside(const Car &c) {
    return c.mode == Mode::county && c.x >= 8.4 && c.x < 14 &&
           std::abs(c.z - 1) < 3;
  }
  static bool enter(Car &c) {
    if (!inside(c))
      return false;
    auto build = c.handling.build;
    c = Car::start(Mode::county, c.surface);
    c.handling.build = build;
    c.x = 11;
    c.z = 1;
    c.yaw = std::numbers::pi / 2;
    return true;
  }
  static void leave(Car &c) {
    auto build = c.handling.build;
    c = Car::start(Mode::county, c.surface);
    c.handling.build = build;
    c.z = 1;
  }
  static bool inBay(const Car &car) {
    return car.mode == Mode::county && car.result != Result::missed &&
           car.speed == 0 &&
           ((car.z >= -1 && car.z <= 4 && std::abs(car.x) <= 1.1) ||
            (car.x == 11 && car.z == 1));
  }
  bool park(const Car &car, unsigned seed) const {
    if (!inBay(car) || std::filesystem::exists(file))
      return false;
    auto temp = file;
    temp += ".tmp";
    std::ofstream out(temp);
    auto b = car.handling.build;
    out << "WHEEL3 BF-00" << b.model + 1 << ' ' << b.low << ' ' << b.rearOnly
        << ' ' << b.locked << ' ' << b.shortGears << ' ' << b.finish.paint
        << ' ' << b.finish.panels << ' ' << b.finish.rims << ' ' << seed << ' '
        << int(car.surface) << ' ' << std::setprecision(17) << car.x << ' '
        << car.z << ' ' << car.yaw << '\n';
    out.close();
    if (!out)
      throw std::runtime_error("Could not save Birch Falls garage");
    std::filesystem::rename(temp, file);
    return true;
  }
  bool load(Car &car, Road &road) const {
    if (!std::filesystem::exists(file))
      return false;
    std::ifstream in(file);
    std::string version, id;
    unsigned seed;
    int surface;
    auto saved = Car::start(Mode::county);
    auto &b = saved.handling.build;
    in >> version >> id;
    if (version == "WHEEL2" || version == "WHEEL3") {
      if (id.size() == 6 && id.starts_with("BF-00"))
        b.model = unsigned(id.back() - '1');
      else
        in.setstate(std::ios::failbit);
      in >> b.low >> b.rearOnly >> b.locked >> b.shortGears;
      if (version == "WHEEL3")
        in >> b.finish.paint >> b.finish.panels >> b.finish.rims;
    } else if (version != "WHEEL1" || id != "BF-001")
      in.setstate(std::ios::failbit);
    if (!(in >> seed >> surface >> saved.x >> saved.z >> saved.yaw) ||
        b.model >= fleet.size() || !b.finish.valid() ||
        (!b.model && (b.low || b.rearOnly || b.locked)) ||
        (surface != 0 && surface != 1) || !inBay(saved) ||
        !std::isfinite(saved.yaw) || !(in >> std::ws).eof())
      throw std::runtime_error("Invalid Birch Falls garage record at " +
                               file.string());
    saved.surface = Surface(surface);
    road = Road::county(seed);
    car = saved;
    return true;
  }
  bool retrieve() const { return std::filesystem::remove(file); }
};
} // namespace wheel
