#pragma once
#include "fleet.hpp"
#include <cstdint>
namespace wheel {
// Port of Hill demake's native classic_body panels. The enclosed wagons
// are new designs using the same panel convention.
template <class Draw>
void offroadBody(unsigned model, const Finish &finish, Draw body) {
  const auto &p = fleet[model];
  float w = p.track * .61f, f = p.front, r = -p.rear;
  auto panel = [&](float x0, float x1, float y0, float y1, float z0, float z1,
                   uint32_t paint) {
    body((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2,
         (y1 - y0) / 2, (z1 - z0) / 2, paint);
  };
  auto paint = std::array{0u,        0x396d77u, 0xb55c36u,
                          0x747d91u, 0xb08c56u, 0x758c64u}[model];
  paint = finish.color(paint);
  panel(-w, w, .64, 1.07, r, f, paint);
  panel(-.6, .6, .48, .65, r + .25, f - .25, 0x303438);
  if (model == 4) {
    panel(-w * .92, w * .92, 1.07, 1.47, -.65, .83, 0x495e64);
    panel(-w * .95, w * .95, 1.47, 1.6, -.74, .92, paint);
    for (int side : {-1, 1}) {
      body(side * (w - .06), 1.17, (r - .75) / 2, .06, .1, (-.75 - r) / 2,
           paint);
      for (float z : {-.64f, .8f})
        body(side * w * .92, 1.27, z, .035, .2, .045, paint);
    }
    panel(-w, w, 1.07, 1.27, r, r + .13, paint);
    panel(-w + .12, w - .12, 1.07, 1.08, r + .13, -.75, 0x594531);
  } else if (model == 5) {
    float mid = p.base * .12;
    panel(-w * .87, w * .87, 1.07, 1.51, mid, mid + .11, 0x556f76);
    for (int side : {-1, 1}) {
      body(side * w * .84, 1.325, -.84, .055, .275, .055, 0x394543);
      body(side * .37, 1.19, -.54, .24, .19, .075, 0x352e28);
    }
    body(0, 1.6, -.84, w * .84, .055, .055, 0x394543);
  } else {
    float roof = model == 2 ? 1.99 : 1.78;
    panel(-w * .93, w * .93, 1.07, roof, r + .09, .93, 0x273c49);
    panel(-w * .98, w * .98, roof, roof + .09, r + .04, 1,
          model == 2 ? 0xe0d5b9 : paint);
    for (int s : {-1, 1}) {
      for (float z : {r + .14f, -.38f, .88f})
        body(s * w * .93, (roof + 1.07) / 2, z, .045, (roof - 1.07) / 2, .058,
             paint);
      if (model == 2)
        body(s * w * .94, 1.54, -1.18, .035, .46, .68, paint);
      if (model == 3)
        body(s * w * .76, roof + .16, -.9, .04, .07, 1.6, 0x232b31);
    }
  }
  for (int s : {-1, 1}) {
    body(s * w, .705, 0, .045, .06, .47, 0x37383a);
    for (int end : {-1, 1}) {
      float axle = end * p.base * .5;
      body(s * w, .915, axle, .065, .052, .5, 0x323437);
      for (int edge : {-1, 1})
        body(s * w, .78, axle + edge * .47, .067, .14, .046, 0x323437);
    }
    if (model != 5) {
      body(s * w, 1.17, .8, .105, .067, .09, 0x303436);
      body(s * w, .997, -.23, .025, .024, .115, 0x292c2d);
    }
    body(0, .63, s > 0 ? f : r, w, .06, .09, 0x555e60);
    body(s * w * .72, .91, f, .1, .08, .03, 0xe6d9a3);
    body(s * w * .78, .87, r, .09, .135, .03, 0xe14331);
  }
  body(0, .85, r, .24, .072, .017, 0xe8d7ac);
  for (int i = -2; i <= 2; i++)
    body(i * .15, .85, f + .033, .018, .11, .013, 0x757574);
  body(0, .85, f, .42, .11, .025, 0x282929);
}
} // namespace wheel
