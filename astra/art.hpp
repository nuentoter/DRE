#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace astra {
using Pixel = uint32_t;
Pixel light(Pixel c, int n) {
  auto channel = [&](int s) {
    return std::clamp(int((c >> s) & 255) + n, 0, 255);
  };
  return 0xff000000u | (channel(16) << 16) | (channel(8) << 8) | channel(0);
}
struct Ink {
  int w, h;
  std::vector<Pixel> data;
  Ink(int w, int h) : w(w), h(h), data(w * h) {}
  void box(int x, int y, int a, int b, Pixel c) {
    for (int j = std::max(0, y); j < std::min(h, y + b); j++)
      for (int i = std::max(0, x); i < std::min(w, x + a); i++)
        data[j * w + i] = 0xff000000u | c;
  }
  void oval(int x, int y, int a, int b, Pixel c) {
    for (int j = -b; j <= b; j++) {
      int r = int(a * sqrt(1. - double(j * j) / (b * b)));
      box(x - r, y + j, 2 * r + 1, 1, c);
    }
  }
  // Hand-set seven-dot shop lettering: tea, mountain, moon, middle, king, gate.
  void glyph(int x, int y, int k, int s, Pixel c) {
    constexpr int rows[][7] = {
        {36, 127, 36, 8, 54, 93, 42}, {8, 8, 73, 73, 73, 73, 127},
        {62, 34, 62, 34, 62, 34, 70}, {8, 127, 73, 73, 127, 8, 8},
        {127, 8, 8, 62, 8, 8, 127},   {119, 85, 119, 65, 65, 65, 67}};
    for (int j = 0; j < 7; j++)
      for (int i = 0; i < 7; i++)
        if (rows[k % 6][j] & (64 >> i))
          box(x + i * s, y + j * s, s, s, c);
  }
};
constexpr Pixel neon[] = {0xff5032, 0x1affea, 0xffc329,
                          0xff367d, 0x85ff76, 0xff8427};
constexpr Pixel shopLight(unsigned index) {
  constexpr Pixel lamp[] = {0xff9834, 0x21ffda, 0xff4427, 0x43dfff};
  return lamp[index % 4];
}
constexpr Pixel earth[] = {0x906046, 0x666449, 0xb08c60, 0x77443a,
                           0x455558, 0x625044, 0x867862, 0x514945};
constexpr Pixel produce[] = {0xac5333, 0x697048, 0xc59044,
                             0x85402d, 0x919052, 0xa16a3c};
struct Dice {
  uint32_t seed;
  int operator()(int n) {
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) % n;
  }
};
Ink facade(int k) {
  Dice r{unsigned(k + 21)};
  Ink a(128, 768);
  Pixel wall = light(0x514b42, r(20) - 10);
  for (int y = 0; y < a.h; y++)
    for (int x = 0; x < a.w; x++)
      a.box(x, y, 1, 1,
            light(wall,
                  r(12) - 6 - (y % 96 < 10 ? 16 : 0) - (x % 16 == 0 ? 5 : 0)));
  for (int y = 0; y < 672; y += 96) {
    a.box(0, y, 128, 4, 0x201e1e);
    a.box(0, y + 4, 128, 1, 0x847866);
    for (int x : {9, 66}) {
      Pixel glass = r(3) ? 0x20252a : (r(2) ? 0xf5b66b : 0x79babe);
      a.box(x, y + 13, 45, 60, 0x1c1918);
      a.box(x + 3, y + 16, 39, 48, glass);
      for (int i = 0; i < 39; i += 4)
        a.box(x + 3 + i, y + 16, 2, 48, light(glass, -19));
      a.box(x + 21, y + 15, 3, 50, 0x302c27);
      a.box(x, y + 29, 45, 3, 0x302c27);
      a.box(x - 2, y + 65, 49, 3, 0x697172);
      if (r(2)) {
        a.box(x + 10, y + 55, 28, 19, 0x8e9084);
        a.oval(x + 19, y + 64, 7, 7, 0x24313b);
        for (int j = 0; j < 6; j++)
          a.box(x + 28, y + 58 + j * 2, 8, 1, 0x383f46);
      }
    }
    for (int i = 0; i < 128; i += 6)
      a.box(i, y + 50, 2, 29, 0x312c24);
    a.box(0, y + 49, 128, 3, 0x272321);
    a.box(0, y + 78, 128, 5, 0x1f1a18);
    for (int i = 0; i < 4; i++)
      if (r(3) == 1)
        a.box(14 + i * 26, y + 50, 19, 12 + r(17), earth[r(8)]);
  }
  Pixel accent = neon[k % 6];
  a.box(0, 672, 128, 96, 0x201d1b);
  a.box(5, 675, 117, 23, light(accent, -84));
  for (int i = 0; i < 4; i++)
    a.glyph(15 + i * 26, 679, k + i, 2, 0xffefbf);
  a.box(6, 701, 114, 2, accent);
  for (int x = 8; x < 120; x += 28) {
    a.box(x, 706, 24, 57, k % 3 ? 0x794438 : 0x464638);
    for (int y = 710; y < 754; y += 13) {
      for (int i = 0; i < 5; i++) {
        int h = r(8) + 3;
        a.box(x + i * 5, y + 11 - h, 4, h, light(produce[r(6)], r(45) - 25));
      }
      a.box(x, y + 11, 24, 2, 0x201b28);
    }
    a.box(x, 706, 24, 3, 0xffe398);
  }
  a.box(0, 751, 128, 17, 0x262338);
  for (int x : {1, 119}) {
    a.box(x, 0, 6, 768, 0x332923);
    a.box(x, 0, 2, 768, 0x737572);
    for (int y = 29; y < 768; y += 53)
      a.box(x - 1, y, 8, 4, 0x101928);
  }
  // Irregular runoff below sills and rusty pipe joints, baked once.
  for (int floor = 0; floor < 7; floor++) {
    int base = floor * 96;
    for (int j = 0; j < 17; j++) {
      int x = r(126), len = 5 + r(30);
      for (int y = 0; y < len; y++)
        for (int dx = 0; dx < 2; dx++) {
          auto &pixel = a.data[(base + 82 + y) * a.w + x + dx];
          pixel = light(pixel, -22 * (len - y) / len);
        }
    }
    for (int x : {1, 119}) {
      int y = base + 18 + r(48);
      a.box(x, y, 6, 4, 0x75432b);
      a.box(x + 1, y, 2, 13, 0x553628);
    }
  }
  return a;
}
Ink serviceWall(int k) {
  Ink a = facade(k);
  Dice r{unsigned(k + 83)};
  a.box(0, 672, 128, 96, 0x403832);
  for (int y = 672; y < 768; y += 7) {
    for (int x = (y / 7) % 2 ? -8 : 0; x < 128; x += 16) {
      Pixel base = k % 2 ? 0x714939 : 0x63594b;
      a.box(x, y, 15, 6, light(base, r(24) - 12 - (y - 672) / 4));
    }
  }
  for (int j = 0; j < 30; j++) {
    int x = r(123), length = 6 + r(65);
    for (int i = 0; i < length; i++) {
      auto &p = a.data[(672 + i) * 128 + x];
      p = light(p, -26 * (length - i) / length);
    }
  }
  return a;
}
Ink sign(int k) {
  Ink a(36, 128);
  Pixel c = neon[k % 6];
  a.box(0, 0, 36, 128, 0x0d1725);
  a.box(2, 2, 32, 124, c);
  bool enamel = k == 1 || k == 2 || k == 5;
  a.box(4, 4, 28, 120, enamel ? light(c, -16) : 0x211c20);
  for (int i = 0; i < 3; i++) {
    a.glyph(7, 11 + i * 36, k + i, 3, c);
    a.glyph(8, 12 + i * 36, k + i, 3, enamel ? 0x58201b : light(c, 88));
  }
  a.box(7, 115, 22, 3, c);
  return a;
}
Ink marquee(int k) {
  Ink a(108, 40);
  Pixel c = neon[k];
  a.box(0, 0, 108, 40, 0x30212a);
  a.box(2, 2, 104, 36, c);
  a.box(4, 4, 100, 32, k % 2 ? 0x1d1b21 : light(c, 27));
  for (int i = 0; i < 4; i++) {
    a.glyph(7 + 24 * i, 10, i + k, 3, k % 2 ? c : 0x77271d);
    a.box(8 + 24 * i, 33, 19, 1, k % 2 ? light(c, -38) : 0x773822);
  }
  return a;
}
} // namespace astra
