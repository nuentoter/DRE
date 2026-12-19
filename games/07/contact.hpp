#pragma once
#include "lane.hpp"
#include "solids.hpp"

namespace wheel {
// Shade only visible ground. Never add a polygon or write depth. Limit
// reconstruction to the projected bounds of the patch beneath the tyres.
inline void contact(astra::View v, const Car &car, float cx, float cz,
                    float eye, float ground, float grade) {
  float dx = car.x - cx, dz = car.z - cz;
  float sn = std::sin(car.yaw), cs = std::cos(car.yaw);
  int left = v.w, right = 0, top = v.h, bottom = 0;
  for (float u : {-1.2f, 1.2f})
    for (float f : {-2.15f, 2.15f})
      for (float allowance : {-.16f, .16f}) {
        float z = f * cs - u * sn;
        auto a = v.camera(dx + u * cs + f * sn,
                          ground - eye + grade * z + allowance, dz + z);
        if (a.d < .04f)
          return;
        int x = int(v.w * .5f + v.focal * a.x / a.d),
            y = int(v.horizon - v.focal * a.y / a.d);
        left = std::min(left, x);
        right = std::max(right, x + 2);
        top = std::min(top, y);
        bottom = std::max(bottom, y + 2);
      }
  for (int y = std::max(0, top); y < std::min(v.h, bottom); y++) {
    float up = (v.horizon - y - .5f) / v.focal;
    for (int x = std::max(0, left); x < std::min(v.w, right); x++) {
      int index = y * v.w + x;
      float d = v.depth[index];
      float lateral = (x + .5f - v.w * .5f) * d / v.focal;
      float forward = d * (v.cp - up * v.sp);
      float z = forward * v.cs - lateral * v.sn - dz;
      if (std::abs(eye - ground + d * (v.sp + up * v.cp) - grade * z) > .085f)
        continue;
      float a = forward * v.sn + lateral * v.cs - dx;
      float s = (a * cs - z * sn) / 1.12f, t = (a * sn + z * cs) / 2.1f;
      float falloff = 1 - s * s - t * t;
      if (falloff <= 0)
        continue;
      auto ink = v.pixels[index];
      unsigned light = 256 - unsigned(122 * falloff);
      v.pixels[index] = 0xff000000u |
                        ((((ink & 0xff00ffu) * light) >> 8) & 0xff00ffu) |
                        ((((ink & 0xff00u) * light) >> 8) & 0xff00u);
    }
  }
}
} // namespace wheel
