#pragma once
#include "atlas_scene.hpp"
#include "cockpit.hpp"
#include "landscape.hpp"
#include "offroad.hpp"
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
            Camera camera = Camera::chase, Look look = {},
            bool showroom = false, const atlas::County *county = nullptr) {
    std::fill(depth.begin(), depth.end(), 10000);
    for (int j = 0; j < h; j++)
      std::fill_n(rgb.begin() + j * w, w, astra::light(0x779eb2, j / 2));
    const bool inside = camera == Camera::cockpit;
    const float sn = std::sin(car.yaw + look.yaw),
                cs = std::cos(car.yaw + look.yaw);
    const float base = inside ? -.085f : -.27f;
    const float sp =
        look.pitch == 0 ? base : std::sin(std::asin(base) + look.pitch);
    const float cp = std::sqrt(1 - sp * sp);
    const float scale = std::exp2(look.zoom / 8);
    // Orbit about a point on the hatchback. The default boom projects to
    // seven metres horizontally and places the camera 3.2 m above the lane.
    const float boom =
        7 / std::sqrt(1 - .27f * .27f) / std::exp2(look.zoom / 14);
    const float back = inside ? 0 : boom * cp;
    float height =
        inside ? (car.handling.build.model ? 1.48f : 1.22f)
               : 3.2f - 7 * .27f / std::sqrt(1 - .27f * .27f) - boom * sp;
    if (!inside)
      height -= .38f * std::clamp(look.zoom / 6, 0.f, 1.f);
    const bool standard = !inside && look.pitch == 0 && look.zoom == 0;
    const float distance = standard ? 7 : back;
    if (standard)
      height = 3.2f;
    float x = car.x - distance * sn, z = car.z - distance * cs;
    if (inside) {
      // Head rotation must not rotate the driver's seat around the origin.
      x = car.x - .29f * std::cos(car.yaw) - .06f * std::sin(car.yaw);
      z = car.z + .29f * std::sin(car.yaw) - .06f * std::cos(car.yaw);
    }
    astra::View v{
        w,     h,       inside ? 258 * scale : 295,        135, sn, cs, rgb,
        depth, nullptr, standard ? 1.65f : height - 1.55f, sp,  cp};
    if (showroom)
      v.horizon = 112;
    auto box = [&](float a, float b, float c, float rx, float ry, float rz,
                   Pixel ink) { v.draw({a - x, b, c - z, rx, ry, rz, ink}); };
    if (showroom) {
      for (int j = 0; j < h; j++)
        std::fill_n(rgb.begin() + j * w, w, astra::light(0x15252f, j / 5));
      box(0, -.12, 0, 24, .12, 24, 0x465761);
      box(0, -.064, 0, 2.24, .08, 4.12, 0x303f48);
      for (int side : {-1, 1}) {
        box(side * 2.18, .02, 0, .035, .009, 4.1, 0xe8a649);
        for (int i = -4; i <= 4; i++)
          box(side * 2, .02, i * .86, .09, .01, .15, 0x80919a);
      }
      contact(v, car, x, z, height, 0, 0);
    } else if (car.mode == Mode::county) {
      if (!road)
        throw std::logic_error("missing county road");
      if (county)
        atlas::scene(v, car, *road, *county, x, z, height, !inside);
      else
        landscape(v, *road, car, x, z, !inside);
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
    if (!inside && car.mode != Mode::county)
      contact(v, car, x, z, height, 0, 0);
    // The world uses absolute heading. The car and cabin use local axes.
    v.sn = std::sin(look.yaw);
    v.cs = std::cos(look.yaw);
    if (camera == Camera::cockpit)
      cabin(v, car);
    else {
      x = -distance * v.sn;
      z = -distance * v.cs;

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
          return v.camera(cr * u - sr * y - x, sr * u + cr * y + .65f - height,
                          cp * d - sp * h - z);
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
      // Rotate tyre and hub together about each front kingpin.
      const auto &spec = car.handling.spec();
      const auto &finish = car.handling.build.finish;
      auto wheel = [&](int side, float axle, bool hub) {
        float angle = axle > 0 ? car.handling.wheelAngle(side) : 0;
        float sn = std::sin(angle), cs = std::cos(angle);
        auto local = v;
        local.sn = v.sn * cs - v.cs * sn;
        local.cs = v.cs * cs + v.sn * sn;
        float u = side * (spec.track * .5) - x, d = axle - z;
        if (car.mode != Mode::control) {
          // Faceted rotating tread, sidewall and alternating rim spokes.
          int index = (axle > 0 ? 2 : 0) + (side > 0);
          float radius = spec.radius, phase = car.handling.spin[index];
          auto point = [&](float offset, float angle, float scale) {
            return local.camera(
                u * cs - d * sn + offset,
                radius - height + radius * scale * std::cos(angle),
                u * sn + d * cs + radius * scale * std::sin(angle));
          };
          auto ink = [](Pixel c) {
            return [c](int, int, float) { return c | 0xff000000u; };
          };
          for (int j = 0; j < 12; j++) {
            float a = phase + j * .523598776f, b = a + .523598776f;
            float out = side * (car.handling.build.model ? .182f : .135f);
            if (hub) {
              auto centre = point(out * 1.02f, 0, 0);
              float size = finish.rims == 1   ? .68f
                           : finish.rims == 2 ? .61f
                                              : .55f;
              Pixel metal = finish.rims == 1   ? (j % 3 ? 0x392d25 : 0xffb44a)
                            : finish.rims == 2 ? (j % 2 ? 0xc8d0d4 : 0xfff9e8)
                                               : (j % 2 ? 0x595856 : 0xb4ae9f);
              local.face(centre, point(out * 1.02f, a, size),
                         point(out * 1.02f, b, size), centre, ink(metal));
            } else {
              auto centre = point(out, 0, 0);
              local.face(centre, point(out, a, 1), point(out, b, 1), centre,
                         ink(0x232325));
              local.face(point(out, a, 1), point(out, b, 1), point(-out, b, 1),
                         point(-out, a, 1), ink(j % 2 ? 0x131518 : 0x292829));
            }
          }
          return;
        }
        local.draw({u * cs - d * sn + (hub ? side * .122f : 0.f), .33f,
                    u * sn + d * cs, hub ? .02f : .115f, hub ? .177f : .33f,
                    hub ? .18f : .34f, hub ? 0x827d72u : 0x17171bu});
      };
      if (car.handling.build.model) {
        offroadBody(car.handling.build.model, finish, body);
        for (int side : {-1, 1})
          for (int end : {-1, 1})
            for (bool hub : {false, true})
              wheel(side, end * spec.base * .5, hub);
      } else {
        for (int side : {-1, 1}) {
          for (float axle : {-1.225f, 1.225f})
            wheel(side, axle, false);
          body(side * .88, 1, -.2, .09, .055, .12, finish.color(0xbd4325));
        }
        body(0, .61, 0, .85, .29, 1.9, finish.color(0xb74224));
        body(0, 1.09, -.21, .77, .26, 1.38, finish.color(0xd75a32));
        body(0, 1.13, -.24, .702, .201, 1.37, 0x273942);
        body(0, 1.38, -.23, .76, .058, 1.32, finish.color(0xd15426));
        // Retain the original fixed-view mesh for the Phase 01 control.
        if (car.mode != Mode::control || look.yaw != 0 || !standard) {
          // The orbit exposes both doors and the front of the car.
          for (int side : {-1, 1}) {
            for (float pillar : {-.87f, .5f})
              body(side * .775f, 1.11f, pillar, .012f, .187f, .53f, 0x263844);
            body(side * .861f, .84f, .2f, .025f, .021f, .108f, 0x302c2b);
            body(side * .854f, .46f, 0, .016f, .04f, .83f, 0x322f30);
            for (float axle : {-1.225f, 1.225f})
              wheel(side, axle, true);
            body(side * .58f, .745f, 1.91f, .2f, .09f, .02f, 0xffeda4);
            body(side * .76f, .74f, 1.94f, .042f, .08f, .015f, 0xff8c18);
          }
          body(0, .43f, 1.91f, .84f, .072f, .06f, 0x26252b);
          body(0, .72f, 1.912f, .35f, .11f, .02f, 0x282629);

          body(0, 1.11f, 1.18f, .69f, .19f, .02f, 0x273942);
        }
        body(0, .45, -1.91, .84, .085, .06, 0x272729);
        body(0, .62, -1.91, .21, .075, .016, 0xf3d796);
        for (int side : {-1, 1})
          body(side * .63, .739, -1.91, .18, .074, .018, 0xff3924);
      }
      // Paint and bolt-on panels follow body pitch and roll, never the tyres.
      if (finish.panels) {
        bool truck = car.handling.build.model != 0;
        float width = truck ? spec.track * .61f : .85f;
        float hood = truck ? 1.07f : .9f;
        float start =
            truck ? (car.handling.build.model == 5 ? .4f : 1.f) : 1.2f;
        float length = spec.front - start;
        for (int side : {-1, 1}) {
          if (finish.panels == 1) {
            body(side * .22f, hood + .009f, start + length * .5f, .105f, .009f,
                 length * .49f, 0xffedc3);
            body(side * (width + .008f), truck ? .96f : .71f, 0, .009f, .044f,
                 spec.base * .46f, 0xffedc3);
          } else {
            body(side * (width + .013f), truck ? .79f : .52f, 0, .023f, .118f,
                 spec.base * .5f - .51f, 0x272e32);
          }
        }
        if (finish.panels == 2)
          body(0, hood + .018f, start + length * .5f, width * .82f, .018f,
               length * .46f, 0x30383e);
      }
    }
    if (showroom)
      return;
    auto rect = [&](int left, int top, int width, int height, Pixel ink) {
      for (int j = top; j < top + height; j++)
        std::fill_n(rgb.begin() + w * j + left, width, 0xff000000u | ink);
    };
    if (camera == Camera::chase) {
      rect(12, 12, 120, 20, 0x172530);
      for (int i = 0; i < (car.mode == Mode::county ? 3 : 4); i++)
        rect(18 + i * 13, 18, 10, 8, i < car.lights() ? 0x66e7af : 0x596472);
      rect(76, 18,
           int(std::abs(car.speed) * (car.mode == Mode::control ? 2.8 : 2)), 8,
           0xffb343);
      if (car.mode != Mode::control) {
        rect(12, 32, 120, 10, 0x172530);
        if (car.handling.reversing)
          rect(18, 34, 23, 4, 0xff6348);
        else
          for (int i = 0; i < car.handling.gear; i++)
            rect(18 + i * 13, 34, 10, 4, 0xffcb64);
        rect(76, 34, std::min(48, int(car.handling.rpm / 125)), 4, 0x77c7e8);
      }
    }
    if (car.result != Result::running)
      rect(0, 0, w, 6, car.result == Result::finished ? 0x66e7af : 0xf43b2c);
  }
  void save(const std::string &name = "wheel.ppm") {
    std::ofstream out(name, std::ios::binary);
    out << "P6\n480 270\n255\n";
    for (auto p : rgb)
      for (int shift : {16, 8, 0})
        out.put(char(p >> shift));
    if (!out)
      throw std::runtime_error("snapshot failed");
  }
};
} // namespace wheel
