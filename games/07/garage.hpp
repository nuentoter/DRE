#pragma once
#include "road.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace wheel {
// One owned starter car. A parked record takes precedence over a new tour.
struct Garage {
  std::filesystem::path file;
  static bool inBay(const Car &car) {
    return car.mode == Mode::county && car.result != Result::missed &&
           car.speed == 0 && car.z >= -1 && car.z <= 4 &&
           std::abs(car.x) <= 1.1;
  }
  bool park(const Car &car, unsigned seed) const {
    if (!inBay(car) || std::filesystem::exists(file))
      return false;
    auto temp = file;
    temp += ".tmp";
    std::ofstream out(temp);
    out << "WHEEL1 BF-001 " << seed << ' ' << int(car.surface) << ' '
        << std::setprecision(17) << car.x << ' ' << car.z << ' ' << car.yaw
        << '\n';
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
    if (!(in >> version >> id >> seed >> surface >> saved.x >> saved.z >>
          saved.yaw) ||
        version != "WHEEL1" || id != "BF-001" ||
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
