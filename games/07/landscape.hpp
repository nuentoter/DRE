#pragma once
#include "contact.hpp"
#include "mail.hpp"
#include "solids.hpp"
namespace wheel {
template <class Box, class Solid>
inline void workshopScene(const Car &car, const Road &road, Box box,
                          Solid solidBox) {
  // Birch Falls workshop and its striped starting apron.
  if (std::abs(car.z) < 160 && std::abs(car.x) < 160) {
    for (auto wall : workshopWalls)
      solidBox(wall, 2, 2, 0x754030);
    box(11, 4.1f, 1, 4.35f, .17f, 4.9f, 0x343c42);
    box(7.08f, 3.56f, 1, .14f, .46f, 2.86f, 0x754030);
    box(10.8f, -.08f, 1, 4.3f, .1f, 4.4f, 0x787976);
    for (int side : {-1, 1}) {
      box(10.6f, .035f, 1 + side * 1.65f, 3.8f, .012f, .055f, 0xffca54);
      box(11, 3.85f, 1 + side * 2, 2.5f, .035f, .1f, 0xffedc4);
      box(13.8f, .57f, 1 + side * 2.4f, .58f, .57f, .84f, 0x9a382c);
      for (int j = 1; j < 5; j++)
        box(13.2f, .21f * j, 1 + side * 2.4f, .035f, .025f, .69f, 0x343c42);
    }
    box(14.68f, 2, 1, .04f, .6f, 2.1f, 0x354654);
    for (int i = -4; i <= 4; i++)
      box(14.6f, 2, 1 + i * .4f, .04f, .34f, .06f, 0xc7c4ab);
    float lift = 3.1f * road.shutter;
    if (lift < 3.1f) {
      box(7.06f, (3.1f + lift) / 2, 1, .07f, (3.1f - lift) / 2, 2.85f,
          0x596972);
      for (float y = lift + .1f; y < 3.08f; y += .34f)
        solidBox(door, y, .025f, 0x343c42);
    }
    box(6.92f, 3.46f, 1, .12f, .085f, 2.45f, 0xffdf8b);
    for (int side : {-1, 1})
      solidBox(bollard(side), .52f, .52f, 0xffad27);
  }
}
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
  workshopScene(car, road, box, solidBox);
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
    // Modify both owners of each shared cross section to avoid opening
    // cracks where the approach roads meet the sloped terrain.
    auto level = [](Row &row, int index) {
      if (std::abs(index - 48) <= 2)
        for (int k : {0, 1, 3, 4})
          row.terrain[k] = row.y;
      if (index >= -2 && index <= 3)
        row.terrain[3] = row.terrain[4] = 0;
    };
    // A level verge for the delivery buildings and their foundations.
    for (auto stop : addresses) {
      if (std::abs(z - stop.metre) <= 8)
        a.terrain[3] = a.y;
      if (std::abs(z + Road::spacing - stop.metre) <= 8)
        b.terrain[3] = b.y;
    }
    level(a, i);
    level(b, i + 1);
    bool crossing = i >= 46 && i < 50;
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
    for (auto stop : addresses) {
      if (z >= stop.metre - 6 && z < stop.metre + 6) {
        strip(4.31f, 4.58f, .024f, 0xffbd46);
        if (z == stop.metre - 6 || z == stop.metre + 4)
          strip(-4.58f, 4.58f, .025f, 0x8c7446);
      }
      if (z != stop.metre)
        continue;
      // Street-facing porch, parcel locker and projecting envelope sign.
      float x = a.x + 10.8f, y = a.y;
      box(x, y + 1.52f, z, 2.65f, 1.82f, 3.75f, stop.paint);
      box(x, y + 3.48f, z, 2.96f, .19f, 4.08f, 0x28353b);
      box(x - 2.68f, y + 1.12f, z, .06f, 1.12f, .62f, 0x263942);
      for (int side : {-1, 1}) {
        box(x - 2.7f, y + 1.65f, z + side * 2.2f, .065f, .64f, 1, 0xffdc8a);
        box(x - 2.8f, y + 1.65f, z + side * 2.2f, .075f, .65f, .04f, 0x394850);
        box(x - 3.47f, y + 1.22f, z + side * 3.26f, .075f, 1.22f, .075f,
            0x353938);
      }
      box(x - 3.15f, y + 2.55f, z, .69f, .13f, 3.48f, 0xe3be78);
      box(x - 3.25f, y + .78f, z - 1.47f, .34f, .78f, .46f, 0xffae38);
      box(x - 3.61f, y + 1.15f, z - 1.47f, .04f, .07f, .37f, 0x272c33);
      box(x - 2.2f, y + 2.13f, z - 3.81f, 1.12f, .82f, .1f, 0x263f4d);
      box(x - 2.2f, y + 2.13f, z - 3.93f, .91f, .60f, .035f, 0xffebbd);
      for (int side : {-1, 1})
        for (int j = 0; j < 10; j++)
          box(x - 2.2f + side * j * .09f, y + 2.04f + j * .061f, z - 3.98f,
              .055f, .063f, .02f, 0x24434a);
    }
    if (i == 3 || i == road.total * Road::steps)
      for (int k = 0; k < 20; k++)
        strip(-5 + k * .5f, -4.5f + k * .5f, .025f,
              k % 2 ? 0xeee8cf : 0x212322);
    for (int side : {-1, 1}) {
      strip(side * 5, side * shoulder, 0, crossing ? 0x494d50 : 0xa58b68);
      if (!crossing)
        strip(side * 4.72f, side * 4.84f, .014f, 0xffe8b9);
      else
        strip(side * 7.6f, side * 7.9f, .02f, 0xffe8b9);
      int offset = side < 0 ? 0 : 3;
      float x = shoulder, y0 = a.y, y1 = b.y;
      for (int k = 0; k < 3; k++) {
        float next = std::array{13.f, 32.f, 86.f}[k];
        float h0 = a.terrain[offset + k], h1 = b.terrain[offset + k];
        if (crossing && k < 2) {
          strip(side * x, side * next, 0, 0x494d50);
          if (i == 46 || i == 49)
            strip(side * x, side * next, .008f, 0x636768);
          x = next;
          y0 = a.y;
          y1 = b.y;
          continue;
        }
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
      if (i % 4 == 0 && hasMarker(i, side)) {
        box(marker(a.x, z, side).x, a.y + .43f, z, .085f, .45f, .09f, 0xe9dfc8);
        solidBox(marker(a.x, z, side), a.y + .72f, .10f, 0xbd481e);
      }
      bool porch = false;
      if (side > 0)
        for (auto stop : addresses)
          porch |= std::abs(z - stop.metre) <= 8;
      if (!porch && i % 2 == 0 && std::abs(i - 48) > 3 &&
          !(side == 1 && std::abs(i) < 5)) {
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
  if (road.traffic.active) {
    auto centre = road.at(Junction::z);
    auto truck = road.traffic.van(centre.x);
    float x = truck.x, y = centre.y, z = truck.z;
    solidBox(truck, y + .68f, .32f, 0xc78538);
    box(x + .64f, y + 1.45f, z, 1.58f, .53f, .95f, 0xe1d4af);
    box(x - 1.51f, y + 1.3f, z, .55f, .34f, .86f, 0x243a45);
    box(x - 1.51f, y + 1.69f, z, .61f, .06f, .92f, 0xd48a2b);
    for (int side : {-1, 1}) {
      box(x - 1.53f, y + 1.3f, z + side * .87f, .035f, .33f, .02f, 0xb67233);
      box(x + .64f, y + 1.36f, z + side * .955f, 1.53f, .105f, .02f, 0x227575);
      for (int end : {-1, 1})
        box(x + end * 1.54f, y + .34f, z + side * .86f, .34f, .34f, .14f,
            0x1b2020);
      for (int end : {-1, 1})
        box(x + end * 1.54f, y + .34f, z + side * 1.01f, .18f, .18f, .018f,
            0x85877e);
      box(x - 2.26f, y + .75f, z + side * .67f, .04f, .1f, .16f, 0xfff1b4);
    }
    if (road.traffic.wait && road.traffic.occupiesRoad())
      box(x, y + 2.08f, z, .13f, .1f, .14f,
          road.traffic.wait % 60 < 30 ? 0xffbd29 : 0xa65519);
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
