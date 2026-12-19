#pragma once
#include <array>
namespace wheel {
// SI parameters rounded from Hill demake's stock and native build tables.
// Stable indices are part of the Birch Falls save format.
struct Vehicle {
  const char *name;
  double mass, radius, base, track, front, rear, spring, damper, torque, first,
      second, reverse, high, low, lock, top;
};
inline constexpr std::array fleet{
    Vehicle{"Hatchback", 1080, .30, 2.45, 1.48, 1.9, 1.9, 38880, 4590, 124,
            3.55, 2.06, 3.2, 4.1, 0, .54, 24},
    Vehicle{"Alder Wagon", 1600, .43, 2.464, 1.416, 2.04, 2.02, 37000, 4400,
            100, 4.2, 2.5, 4.2, 8, 20, .663, 7.5},
    Vehicle{"Falls Utility", 1600, .40, 2.53, 1.51, 2.03, 1.95, 37000, 4400,
            100, 4.2, 2.5, 4.2, 8, 20, .663, 7.5},
    Vehicle{"Boreal Long", 2000, .44, 2.96, 1.644, 2.24, 2.90, 34000, 4000, 125,
            4.7, 2.6, 4.5, 8, 20, .611, 8},
    Vehicle{"Timber Pickup", 2250, .44, 3.167, 1.644, 2.40, 3.10, 42000, 5100,
            138, 4.7, 2.6, 4.5, 8, 21, .60, 8},
    Vehicle{"Mesa Scout", 1320, .43, 2.045, 1.416, 1.69, 1.68, 31000, 3650, 98,
            4.2, 2.5, 4.2, 8, 24, .71, 7.5}};
struct Build {
  unsigned model = 0;
  bool low = false, rearOnly = false, locked = false, shortGears = false;
  bool operator==(const Build &) const = default;
};
} // namespace wheel
