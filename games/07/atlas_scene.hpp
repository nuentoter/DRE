#pragma once
#include "atlas.hpp"
#include "landscape.hpp"

namespace wheel::atlas {
using astra::Pixel;
constexpr std::array<Pixel, 12> ground{0x919b55, 0x8a8272, 0x54664c, 0x777576,
                                       0x957745, 0x88745b, 0xb5a354, 0x909554,
                                       0xb2a798, 0x527976, 0x546752, 0x88724a};
// Local atlas sheets use 40 metres per unit.
inline bool water(double x, double z) {
  int d = district(x, z);
  if (d != 10 && d != 2 && d != 5)
    return false;
  double u = std::fmod((z + 4760) / 40, 100.),
         v = std::fmod((x + 4960) / 40, 80.);
  auto oval = [&](double a, double b, double rx, double ry) {
    double dx = (u - a) / rx, dy = (v - b) / ry;
    return dx * dx + dy * dy < 1;
  };
  if (d == 10)
    return oval(50, 36, 24, 16) && !oval(56, 30, 3, 2);
  if (d == 2)
    return v >= 66 || (u >= 87 && v >= 36);
  return oval(9, 21, 6, 3) || oval(32, 43, 6, 3) || oval(82, 57, 6, 3) ||
         oval(39, 69, 6, 3) || oval(68, 16, 6, 3) || oval(59, 54, 6, 3);
}
inline Pixel roadInk(char t) {
  switch (t) {
  case 'g':
    return 0xaa906b;
  case 't':
    return 0x795333;
  case 'h':
    return 0x343d49;
  default:
    return 0x51565b;
  }
}
inline void scene(astra::View v, const Car &car, const Road &road,
                  const County &county, float cx, float cz, float eye,
                  bool shade) {
  int region = district(car.x, car.z);
  auto vertex = [&](double x, float y, double z) {
    return v.camera(x - cx, y - eye, z - cz);
  };
  auto box = [&](double x, float y, double z, float a, float b, float c,
                 Pixel color) {
    v.draw({float(x - cx), y, float(z - cz), a, b, c, color});
  };
  auto fill = [](Pixel ink) {
    return [ink](int, int, float) { return ink | 0xff000000u; };
  };
  auto quad = [&](auto a, auto b, auto c, auto d, Pixel ink) {
    v.face(a, b, c, d, fill(ink));
  };
  auto land = ground[region - 1];
  box(cx, -.22f, cz, 490, .17f, 490, land);
  // Only nearby portions of the centre lines need rasterization.
  for (auto e : links) {
    if (e.type == 'w')
      continue;
    auto p = project(cx, cz, e);
    if (p.d > 340)
      continue;
    auto a = nodes[e.a], b = nodes[e.b];
    double len = length(e), dx = (b.x - a.x) / len, dz = (b.z - a.z) / len;
    double low = std::max(0., p.t * len - 340),
           high = std::min(len, p.t * len + 340);
    auto strip = [&](double l, double r, double start, double end, float y,
                     Pixel color) {
      auto corner = [&](double f, double u) {
        return vertex(a.x + dx * f + dz * u, y, a.z + dz * f - dx * u);
      };
      quad(corner(start, l), corner(start, r), corner(end, r), corner(end, l),
           color);
    };
    double w = width(e.type);
    strip(-w - 2, w + 2, low - 2, high + 2, -.025f, 0x978065);
    strip(-w, w, low - w * .7, high + w * .7,
          e.type == 'h'   ? .009f
          : e.type == 'p' ? .005f
          : e.type == 'g' ? .001f
                          : -.004f,
          roadInk(e.type));
    if (e.type == 'p' || e.type == 'h') {
      for (int side : {-1, 1})
        strip(side * (w - .3), side * (w - .15), low + 7, high - 7, .012f,
              0xf0e6c9);
      for (double f = std::floor(low / 12) * 12 + 8; f < high - 8; f += 12)
        strip(-.09, .09, f, f + 4, .014f, 0xfcc957);
    }
    for (double f = std::floor(low / 32) * 32 + 16; f < high - 15; f += 32) {
      double x = a.x + f * dx, z = a.z + f * dz;
      if (std::hypot(x - cx, z - cz) > 185)
        continue;
      for (int side : {-1, 1}) {
        double u = side * (w + 1.85);
        box(x + dz * u, .43, z - dx * u, .08, .44, .08, 0xe4d7b8);
        box(x + dz * u, .74, z - dx * u, .09, .08, .09, 0xe97826);
        if (e.type == 'h' && side > 0) {
          box(x + dz * (u + 2), 4, z - dx * (u + 2), .12, 4, .12, 0x454551);
          box(x + dz * (u + 2), 8, z - dx * (u + 2), 1, .13, .42, 0xffcf63);
        }
      }
    }
  }
  if (std::abs(cx) < 160 && std::abs(cz) < 160) {
    box(3, -.04, 0, 10, .047, 8, 0x706d65);
    workshopScene(car, road, box,
                  [&](Obstacle o, float y, float h, Pixel color) {
                    box(o.x, y, o.z, o.rx, h, o.rz, color);
                  });
  }
  auto pine = [&](double x, double z, float h, Pixel ink) {
    box(x, h * .2, z, .23, h * .2, .23, 0x503529);
    for (int layer = 0; layer < 2; layer++) {
      float r = h * (.24f - layer * .055f), y = h * (.23f + layer * .25f);
      auto top = vertex(x, h * (.86f + layer * .21f), z);
      auto a = vertex(x - r, y, z - r), b = vertex(x + r, y, z - r),
           c = vertex(x + r, y, z + r), d = vertex(x - r, y, z + r);
      quad(a, b, top, top, ink);
      quad(b, c, top, top, astra::light(ink, -13));
      quad(c, d, top, top, ink);
      quad(d, a, top, top, astra::light(ink, 13));
    }
  };
  auto building = [&](double x, double z, float r, int floors, Pixel paint) {
    float height = 3.4f * floors;
    box(x, height / 2 - .1f, z, r, height / 2 + .1f, r, paint);
    box(x, height + .18f, z, r + .42, .23, r + .42, 0x303946);
    if (std::hypot(x - cx, z - cz) > 105)
      return;
    for (int i = 0; i < floors; i++) {
      auto glass = i % 3 ? 0x385365 : 0xe6bf7d;
      box(x, 2 + i * 3.4, z + (cz > z ? r : -r), r * .79, .69, .07, glass);
      box(x + (cx > x ? r : -r), 2 + i * 3.4, z, .07, .69, r * .79, glass);
    }
    for (int j = -1; j <= 1; j++) {
      box(x + j * r * .51, height / 2, z + (cz > z ? r : -r), .12, height / 2,
          .1, paint);
      box(x + (cx > x ? r : -r), height / 2, z + j * r * .51, .1, height / 2,
          .12, paint);
    }
  };
  // A deterministic grid keeps the same scenery when driving back.
  std::array<int, segments> nearby{};
  int n = 0;
  for (int i = 0; i < segments; i++)
    if (links[i].type != 'w' && project(cx, cz, links[i]).d < 310)
      nearby[n++] = i;
  auto clearance = [&](double x, double z) {
    double best = 1e6;
    for (int k = 0; k < n; k++) {
      auto e = links[nearby[k]];
      best = std::min(best, project(x, z, e).d - width(e.type));
    }
    return best;
  };
  int gx = int(std::floor(cx / 22)), gz = int(std::floor(cz / 22));
  for (int i = gx - 10; i <= gx + 10; i++)
    for (int j = gz - 10; j <= gz + 10; j++) {
      unsigned hash = noise(71, i, j);
      if (water(i * 22, j * 22)) {
        box(i * 22, -.09, j * 22, 11, .055, 11, 0x326375);
        continue;
      }
      double x = i * 22.0 + (hash % 15), z = j * 22.0 + ((hash >> 8) % 15);
      if (std::hypot(x - cx, z - cz) > 218 || std::hypot(x, z) < 26 ||
          clearance(x, z) < 12)
        continue;
      bool town = false;
      for (int k = 1; k < places; k++)
        if (std::abs(nodes[k].x - x) < 35 && distance(x, z, k) < 35) {
          town = true;
          break;
        }
      if (town)
        continue;
      int d = district(x, z);
      float h = 6 + hash % 9;
      if (d == 4) {
        building(x, z, 6, 2 + hash % 7, hash % 2 ? 0x88584a : 0x77767a);
      } else if (d == 2 || d == 6) {
        if (hash % 3 == 0)
          building(x, z, 6, 2, 0x687b89);
        else
          for (unsigned m = 0; m < 1 + hash % 4; m++)
            box(x, m * 2.5f + 1.2f, z, 5, 1.23, 1.8,
                (hash + m) % 2 ? 0xa54c35 : 0x315f70);
        if (d == 6 && hash % 7 == 0)
          box(x, h, z, 1, h, 1, 0x9e5443);
      } else if (d == 9) {
        for (int m = 0; m < 3; m++)
          box(x, h * .22 * m, z, 8 - m, h * .13, 8 - m,
              astra::light(0x99928b, m * 13));
      } else if (d == 7) {
        if (hash % 5 == 0)
          box(x, .8, z, 1.35, .85, 1, 0xc39745);
        else
          for (int k = -2; k <= 2; k++)
            box(x + k * 2, .03, z, .52, .1, 7, 0x918244);
      } else if (d == 5 || d == 10) {
        if (hash % 3 && d == 5)
          box(x, .29, z, 2, .32, 1, 0x675e36);
        else
          pine(x, z, h, 0x294f47);
      } else if (d == 1 && hash % 4 == 0)
        building(x, z, 4, 1 + hash % 2, 0xac6953);
      else {
        pine(x, z, d == 3 ? h * 1.5 : h, hash % 6 ? 0x265444 : 0xa15b2e);
        if (d == 11 && hash % 19 == 0) {
          box(x, 14, z, .36, 14, .36, 0xa74537);
          box(x, 28, z, .7, .7, .7, 0xff5544);
        }
      }
    }
  for (int k = 1; k < places; k++) {
    auto a = nodes[k];
    if (distance(cx, cz, k) > 190)
      continue;
    // Put landmarks on the clearest side of their junction.
    double x = 0, z = 0, clear = -1;
    for (int i = 0; i < 16; i++) {
      double u = a.x + 24 * std::sin(i * .3926990817),
             v = a.z + 24 * std::cos(i * .3926990817);
      double score = clearance(u, v);
      if (score > clear) {
        clear = score;
        x = u;
        z = v;
      }
    }
    building(x, z, 5.6, k == 2 ? 2 : 1 + k % 3, k % 2 ? 0xa74935 : 0xb4a679);
    box(x, 12, z, .15, 12, .15, 0x574c43);
    box(x + 1.5, 23, z, 1.6, .95, .11,
        county.route.target == k ? 0xffca44 : 0xcb402b);
    if (k == 3) {
      box(x - 7, 6, z, 1.3, 6, 1.3, 0xded9bd);
      box(x - 7, 12, z, 1.45, .45, 1.45, 0x90412c);
    }
    if (k == 19 || k == 2)
      box(x, 13, z, 1.7, 4, 1.7, 0x925748);
  }
  for (int i = 0; i < v.w * v.h; i++)
    if (v.depth[i] > 65 && v.depth[i] < 9999) {
      unsigned t = std::min(256.f, (v.depth[i] - 65) * 1.36f),
               ink = v.pixels[i];
      auto channel = [&](int shift) {
        return ((((ink >> shift) & 255) * (256 - t) +
                 ((0xc3d3cbu >> shift) & 255) * t) >>
                8)
               << shift;
      };
      v.pixels[i] = 0xff000000u | channel(16) | channel(8) | channel(0);
    }
  if (shade)
    contact(v, car, cx, cz, eye, 0, 0);
}
} // namespace wheel::atlas
