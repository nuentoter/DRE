#pragma once
#include "contact.hpp"
#include "road.hpp"
#include "solids.hpp"
namespace wheel {
inline void landscape(astra::View v, const Road &road, const Car &car, float cx,
                      float cz, bool shade) {
  using astra::Pixel;
  auto here = road.at(car.z);
  float angle = std::asin(v.sp) + std::atan(here.dy * v.cs);
  v.sp = std::sin(angle);
  v.cp = std::cos(angle);
  float eye = here.y + (1.55f + v.elevation) + (cz - car.z) * here.dy;
  v.elevation = eye - 1.55f;
  for (int j = 0; j < v.h; j++) {
    auto color = astra::light(0x7296ac, std::min(94, j));
    std::fill_n(v.pixels.begin() + j * v.w, v.w, color);
  }
  auto vertex = [&](float x, float y, float z) {
    return v.camera(x - cx, y - eye, z - cz);
  };
  auto solid = [&](Pixel ink) {
    return [ink](int, int, float) { return ink | 0xff000000u; };
  };
  auto box = [&](float x, float y, float z, float a, float b, float c,
                 Pixel color) { v.draw({x - cx, y, z - cz, a, b, c, color}); };
  auto solidBox = [&](Obstacle o, float y, float h, Pixel color) {
    box(o.x, y, o.z, o.rx, h, o.rz, color);
  };
  // Birch Falls workshop and its striped starting apron.
  if (car.z < 160) {
    solidBox(workshop, 2, 2, 0x754030);
    box(10, 4.1f, 1, 3.1f, .17f, 4.9f, 0x343c42);
    box(7.06f, 1.55f, 1, .07f, 1.55f, 2.85f, 0x596972);
    for (int i = 1; i <= 8; i++)
      solidBox(door, .34f * i, .025f, 0x343c42);
    box(6.92f, 3.46f, 1, .12f, .085f, 2.45f, 0xffdf8b);
    for (int side : {-1, 1})
      solidBox(bollard(side), .52f, .52f, 0xffad27);
  }
  bool gravel = car.surface == Surface::gravel;
  auto pine = [&](float x, float y, float z, float scale, unsigned hash) {
    box(x, y + scale, z, .14f, scale, .14f, 0x563f34);
    for (int layer = 0; layer < 3; layer++) {
      float r = (1.8f - layer * .36f) * scale;
      float base = y + scale * (1.25f + layer * 1.52f);
      auto top = vertex(x, base + scale * 3.8f, z);
      auto a = vertex(x - r, base, z - r), b = vertex(x + r, base, z - r);
      auto c = vertex(x + r, base, z + r), d = vertex(x - r, base, z + r);
      Pixel color = astra::light(hash % 6 ? 0x254d43 : 0xb66226,
                                 layer * 6 + int(hash % 19));
      v.face(a, b, top, top, solid(color));
      v.face(b, c, top, top, solid(astra::light(color, -14)));
      v.face(c, d, top, top, solid(color));
      v.face(d, a, top, top, solid(astra::light(color, 14)));
    }
  };
  static_assert(80 + 90 + 1 <= (Road::slots - 1) * Road::steps,
                "visible rows must fit even with a partial first sector");
  int centre = int(car.z / Road::spacing);
  // Short approach and run-out sections frame the start and finish.
  for (int i = std::max(-80, centre - 80);
       i <= std::min(Road::steps * road.total + 90, centre + 90); i++) {
    auto a = road.row(i), b = road.row(i + 1);
    float z = i * Road::spacing;
    auto strip = [&](float left, float right, float rise, Pixel color) {
      v.face(vertex(a.x + left, a.y + rise, z),
             vertex(a.x + right, a.y + rise, z),
             vertex(b.x + right, b.y + rise, z + Road::spacing),
             vertex(b.x + left, b.y + rise, z + Road::spacing), solid(color));
    };
    unsigned hash = noise(road.seed, i, 27);
    strip(-5, 5, 0,
          astra::light(gravel ? 0x98785c : 0x484d50, int(hash % 5) - 2));
    if (i >= -2 && i < 3) {
      for (int side : {-1, 1})
        strip(side * 2.5f, side * 2.62f, .02f, 0xffcb57);
    } else if (!gravel && i % 4 == 0)
      strip(-.074f, .074f, .014f, 0xf5cf73);
    if (i == 3 || i == road.total * Road::steps)
      for (int k = 0; k < 20; k++)
        strip(-5 + k * .5f, -4.5f + k * .5f, .025f,
              k % 2 ? 0xeee8cf : 0x212322);
    for (int side : {-1, 1}) {
      strip(side * 5, side * shoulder, 0, 0xa58b68);
      strip(side * 4.72f, side * 4.84f, .014f, 0xffe8b9);
      int offset = side < 0 ? 0 : 3;
      float x = shoulder, y0 = a.y, y1 = b.y;
      for (int k = 0; k < 3; k++) {
        float next = std::array{13.f, 32.f, 86.f}[k];
        float h0 = a.terrain[offset + k], h1 = b.terrain[offset + k];
        auto p = vertex(a.x + x * side, y0, z),
             q = vertex(a.x + next * side, h0, z);
        auto r = vertex(b.x + next * side, h1, z + 2),
             s = vertex(b.x + x * side, y1, z + 2);
        Pixel ink = astra::light(std::array{0x909048u, 0x59704cu, 0x546965u}[k],
                                 int(hash % 9) - 4);
        v.face(p, q, r, r, solid(ink));
        v.face(p, r, s, s, solid(astra::light(ink, 4)));
        x = next;
        y0 = h0;
        y1 = h1;
      }
      if (i % 4 == 0) {
        box(marker(a.x, z, side).x, a.y + .43f, z, .085f, .45f, .09f, 0xe9dfc8);
        solidBox(marker(a.x, z, side), a.y + .72f, .10f, 0xbd481e);
      }
      if (i % 2 == 0 && !(side == 1 && std::abs(i) < 4)) {
        auto n = noise(road.seed, i, side + 35);
        if (n % 5)
          pine(a.x + side * 13, a.terrain[offset] - .23f, z,
               .7f + (n % 87) * .01f, n);
        pine(a.x + side * 32, a.terrain[offset + 1] - .3f, z,
             1.1f + (n % 71) * .01f, n / 7);
      }
      if (i > 0 && i <= Road::steps * road.total && i % Road::steps == 0) {
        solidBox(gantry(a.x, z, side), a.y + 2.9f, 2.9f, 0x453e35);
        if (side == 1) {
          box(a.x, a.y + 5.35f, z, 7.2f, .71f, .23f, 0x174343);
          int marks = 1 + (i / Road::steps - 1) % 3;
          for (int j = 0; j < marks; j++)
            box(a.x + (j - (marks - 1) * .5f) * 1.52f, a.y + 5.35f, z - .25f,
                .45f, .36f, .04f, 0xffcf63);
        }
      }
    }
  }
  // Fade the distant cut-off into the horizon.
  for (int i = 0; i < v.w * v.h; i++)
    if (v.depth[i] > 36 && v.depth[i] < 9999) {
      auto c = v.pixels[i];
      unsigned t = std::min(256.f, (v.depth[i] - 36) * 2.3f);
      auto ch = [&](int shift) {
        return ((((c >> shift) & 255) * (256 - t) +
                 ((0xc5c9bcu >> shift) & 255) * t) >>
                8)
               << shift;
      };
      v.pixels[i] = 0xff000000u | ch(16) | ch(8) | ch(0);
    }
  if (shade)
    contact(v, car, cx, cz, eye, here.y, here.dy);
}
} // namespace wheel
