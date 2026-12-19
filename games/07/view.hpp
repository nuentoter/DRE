#pragma once
#include "cockpit.hpp"
#include "landscape.hpp"
#include "solids.hpp"
#include <fstream>
#include <stdexcept>
namespace wheel {
using astra::Pixel;
struct Frame {
  static constexpr int w = 480, h = 270;
  std::vector<Pixel> rgb = std::vector<Pixel>(w * h);
  std::vector<float> depth = std::vector<float>(w * h);
  void draw(const Car &car, const Road *road = nullptr,
            Camera camera = Camera::chase) {
    std::fill(depth.begin(), depth.end(), 10000);
    for (int j = 0; j < h; j++)
      std::fill_n(rgb.begin() + j * w, w, astra::light(0x779eb2, j / 2));
    float sn = std::sin(car.yaw), cs = std::cos(car.yaw);
    float x = car.x - 7 * sn, z = car.z - 7 * cs;
    astra::View v{w,       h,     295,   135,
                  sn,      cs,    rgb,   depth,
                  nullptr, 1.65f, -.27f, std::sqrt(1 - .27f * .27f)};
    if (camera == Camera::cockpit) {
      x = car.x - .29f * cs - .06f * sn;
      z = car.z + .29f * sn - .06f * cs;
      v.focal = 258;
      v.elevation = 1.22f - 1.55f;
      v.sp = -.085f;
      v.cp = std::sqrt(1 - v.sp * v.sp);
    }
    auto box = [&](float a, float b, float c, float rx, float ry, float rz,
                   Pixel ink) { v.draw({a - x, b, c - z, rx, ry, rz, ink}); };
    if (car.mode == Mode::county) {
      if (!road)
        throw std::logic_error("missing county road");
      landscape(v, *road, car, x, z);
    } else {
      box(0, -.18, 35, 180, .14, 180, 0x788254);
      bool gravel = car.surface == Surface::gravel;
      box(0, -.05, 35, 7, .05, 49, gravel ? 0x96795b : 0x484d51);
      if (gravel)
        for (int i = 0; i < 240; i++) {
          box((i * 47 % 127 - 63) * .1f, .004f, (i * 239 % 750) * .1f, .07f,
              .004f, .12f, i % 2 ? 0x80644d : 0xb09373);
        }
      if (car.mode == Mode::braking)
        for (int j = 0; j <= 20; j++)
          for (int side : {-1, 1})
            box(side * 2, .015, j, j % 5 ? .35f : 1.f, .012f, .05f, 0xffedcc);
      box(0, .005, 66, 6.8, .005, 4, 0x357c6e);
      for (int i = 0; i < 28; i++)
        for (int j = 0; j < 2; j++)
          box(-6.75f + i * .5f, .018, 62 + j * .5f, .25, .008, .25,
              (i + j) % 2 ? 0xe5dec8 : 0x212327);
      for (int side : {-1, 1}) {
        box(side * 6.6f, .01, 35, .07, .01, 49, 0xefe4be);
        box(side * 7.8f, .64, 35, .1, .15, 47, 0xc4c2b4);
        for (int i = -2; i <= 20; i++) {
          box(side * 7.8f, .33, i * 4, .09, .33, .09, 0x625441);
          box(side * 6.9f, .025, i * 4, .14, .025, 2,
              i % 2 ? 0xd45238 : 0xf4e3c9);
        }
        for (int i = 0; i < 60; i++) {
          float a = side * (12 + (i * 23 % 39)), c = i * 2 - 16,
                b = 3 + (i * 7 % 5);
          box(a, b * .5, c, .27, b * .5, .27, 0x5e4438);
          for (int k = 0; k < 3; k++)
            box(a, b * .6 + k * 1.6, c, 1.85 - k * .48, 1, 1.85 - k * .48,
                astra::light(0x254d43, (i % 5) * 6 + k * 5));
        }
        for (int i = 0; i < 8; i++)
          box(side * (6 + i * 13), 0, 116, 10, 8 + (i * 19) % 17, 10, 0x788b87);
      }
      if (car.mode != Mode::braking)
        for (auto g : gates)
          for (int side : {-1, 1}) {
            float a = g.x + side * opening;
            box(a, .04, g.z, .23, .04, .23, 0x27272b);
            for (int i = 0; i < 5; i++)
              box(a, .14 + i * .13, g.z, .17 - i * .027, .066, .17 - i * .027,
                  i % 2 ? 0xffeed1 : 0xff6415);
          }
    }
    if (camera == Camera::cockpit)
      cabin(v, car);
    else {
      // Car axes coincide with the follow camera. Keep geometry in local space.
      v.sn = 0;
      v.cs = 1;
      x = 0;
      z = -7;
      box(0, .025, 0, .94, .015, 2, 0x272c30);
      auto body = [&](float a, float b, float c, float rx, float ry, float rz,
                      Pixel ink) {
        if (car.mode == Mode::control) {
          box(a, b, c, rx, ry, rz, ink);
          return;
        }
        // Apply the same sprung-body transform to every corner. Wheels stay on
        // the lane.
        float sp = std::sin(car.handling.pitch.angle),
              cp = std::cos(car.handling.pitch.angle);
        float sr = std::sin(car.handling.roll.angle),
              cr = std::cos(car.handling.roll.angle);
        auto corner = [&](int i) {
          float u = a + (i & 1 ? rx : -rx), h = b - .65f + (i & 2 ? ry : -ry),
                d = c + (i & 4 ? rz : -rz);
          float y = cp * h + sp * d;
          return v.camera(cr * u - sr * y, sr * u + cr * y + .65f - 3.2f,
                          cp * d - sp * h + 7);
        };
        std::array<astra::View::Vertex, 8> pts;
        for (int i = 0; i < 8; i++)
          pts[i] = corner(i);
        auto face = [&](int i, int j, int k, int l, int shade) {
          auto color = astra::light(ink, shade);
          v.face(pts[i], pts[j], pts[k], pts[l],
                 [color](int, int, float) { return color; });
        };
        face(0, 1, 3, 2, 0);
        face(4, 5, 7, 6, -12);
        face(2, 3, 7, 6, 20);
        face(0, 1, 5, 4, -32);
        face(0, 2, 6, 4, -20);
        face(1, 3, 7, 5, -14);
      };
      for (int side : {-1, 1}) {
        for (float axle : {-1.225f, 1.225f})
          box(side * .74, .33, axle, .115, .33, .34, 0x17171b);
        body(side * .88, 1, -.2, .09, .055, .12, 0xbd4325);
      }
      body(0, .61, 0, .85, .29, 1.9, 0xb74224);
      body(0, 1.09, -.21, .77, .26, 1.38, 0xd75a32);
      body(0, 1.13, -.24, .702, .201, 1.37, 0x273942);
      body(0, 1.38, -.23, .76, .058, 1.32, 0xd15426);
      body(0, .45, -1.91, .84, .085, .06, 0x272729);
      body(0, .62, -1.91, .21, .075, .016, 0xf3d796);
      for (int side : {-1, 1})
        body(side * .63, .739, -1.91, .18, .074, .018, 0xff3924);
    }
    auto rect = [&](int left, int top, int width, int height, Pixel ink) {
      for (int j = top; j < top + height; j++)
        std::fill_n(rgb.begin() + w * j + left, width, 0xff000000u | ink);
    };
    if (camera == Camera::chase) {
      rect(12, 12, 120, 20, 0x172530);
      for (int i = 0; i < (car.mode == Mode::county ? 3 : 4); i++)
        rect(18 + i * 13, 18, 10, 8, i < car.passed ? 0x66e7af : 0x596472);
      rect(76, 18, int(car.speed * (car.mode == Mode::control ? 2.8 : 2)), 8,
           0xffb343);
      if (car.mode != Mode::control) {
        rect(12, 32, 120, 10, 0x172530);
        for (int i = 0; i < car.handling.gear; i++)
          rect(18 + i * 13, 34, 10, 4, 0xffcb64);
        rect(76, 34, std::min(48, int(car.handling.rpm / 125)), 4, 0x77c7e8);
      }
    }
    if (car.result != Result::running)
      rect(0, 0, w, 6, car.result == Result::finished ? 0x66e7af : 0xf43b2c);
  }
  void save() {
    std::ofstream out("wheel.ppm", std::ios::binary);
    out << "P6\n480 270\n255\n";
    for (auto p : rgb)
      for (int shift : {16, 8, 0})
        out.put(char(p >> shift));
    if (!out)
      throw std::runtime_error("snapshot failed");
  }
};
} // namespace wheel
