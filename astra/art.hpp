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
constexpr Pixel neon[] = {0xff5341, 0x46e2d1, 0xffae43,
                          0xfc577b, 0x9aea99, 0xff7540};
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
  Pixel wall = light(0x344657, r(20) - 10);
  for (int y = 0; y < a.h; y++)
    for (int x = 0; x < a.w; x++)
      a.box(x, y, 1, 1,
            light(wall,
                  r(12) - 6 - (y % 96 < 10 ? 16 : 0) - (x % 16 == 0 ? 5 : 0)));
  for (int y = 0; y < 672; y += 96) {
    a.box(0, y, 128, 4, 0x101727);
    a.box(0, y + 4, 128, 1, 0x697473);
    for (int x : {9, 66}) {
      Pixel glass = r(3) ? 0x182639 : (r(2) ? 0xf5b66b : 0x79babe);
      a.box(x, y + 13, 45, 60, 0x121b2b);
      a.box(x + 3, y + 16, 39, 48, glass);
      for (int i = 0; i < 39; i += 4)
        a.box(x + 3 + i, y + 16, 2, 48, light(glass, -19));
      a.box(x + 21, y + 15, 3, 50, 0x182439);
      a.box(x, y + 29, 45, 3, 0x182439);
      a.box(x - 2, y + 65, 49, 3, 0x697172);
      if (r(2)) {
        a.box(x + 10, y + 55, 28, 19, 0x8e9084);
        a.oval(x + 19, y + 64, 7, 7, 0x24313b);
        for (int j = 0; j < 6; j++)
          a.box(x + 28, y + 58 + j * 2, 8, 1, 0x383f46);
      }
    }
    for (int i = 0; i < 128; i += 6)
      a.box(i, y + 50, 2, 29, 0x16222e);
    a.box(0, y + 49, 128, 3, 0x14202b);
    a.box(0, y + 78, 128, 5, 0x101927);
    for (int i = 0; i < 4; i++)
      if (r(3) == 1)
        a.box(14 + i * 26, y + 50, 19, 12 + r(17), light(neon[r(6)], -75));
  }
  Pixel accent = neon[k % 6];
  a.box(0, 672, 128, 96, 0x111626);
  a.box(5, 675, 117, 23, light(accent, -84));
  for (int i = 0; i < 4; i++)
    a.glyph(15 + i * 26, 679, k + i, 2, 0xffefbf);
  a.box(6, 701, 114, 2, accent);
  for (int x = 8; x < 120; x += 28) {
    a.box(x, 706, 24, 57, k % 3 ? 0x794438 : 0x26505b);
    for (int y = 710; y < 754; y += 13) {
      for (int i = 0; i < 5; i++) {
        int h = r(8) + 3;
        a.box(x + i * 5, y + 11 - h, 4, h, light(accent, r(130) - 85));
      }
      a.box(x, y + 11, 24, 2, 0x201b28);
    }
    a.box(x, 706, 24, 3, 0xffe398);
  }
  a.box(0, 751, 128, 17, 0x262338);
  for (int x : {1, 119}) {
    a.box(x, 0, 6, 768, 0x162332);
    a.box(x, 0, 2, 768, 0x737572);
    for (int y = 29; y < 768; y += 53)
      a.box(x - 1, y, 8, 4, 0x101928);
  }
  return a;
}
Ink sign(int k) {
  Ink a(36, 128);
  Pixel c = neon[k % 6];
  a.box(0, 0, 36, 128, 0x0d1725);
  a.box(2, 2, 32, 124, c);
  a.box(4, 4, 28, 120, light(c, -125));
  for (int i = 0; i < 3; i++) {
    a.glyph(7, 11 + i * 36, k + i, 3, c);
    a.glyph(8, 12 + i * 36, k + i, 3, 0xfff1ca);
  }
  a.box(7, 115, 22, 3, c);
  return a;
}
Ink cross(int k) {
  Ink a(192, 96);
  for (int x = 0; x < 192; x++) {
    double t = x / 96. - 1;
    for (int j = 0; j < 5; j++)
      a.box(x, int(j * 5 + (1 - t * t) * (12 + (j * 17 + k * 5) % 41)), 1,
            1 + j % 2, 0x0c1421);
  }
  for (int x = 19 + k % 4 * 10; x < 190; x += 49) {
    int y = int(12 * (1 - std::pow(x / 96. - 1, 2))) + 19;
    a.box(x, 0, 1, y, 0x191829);
    a.box(x - 1, y, 2, 23, 0xfc972e);
    a.oval(x, y, 7, 10, 0xaf2531);
    a.oval(x, y, 5, 9, 0xff5330);
    a.oval(x, y, 2, 7, 0xffc34a);
    for (int j : {-8, 8})
      a.box(x - 5, y + j, 11, 2, 0x461e2b);
  }
  if (k % 4 == 2) {
    a.box(0, 0, 192, 37, 0x162031);
    for (int i = 0; i < 192; i += 16)
      a.box(i + 2, 4, 13, 20, i % 48 ? 0x345466 : 0xea9859);
    a.box(0, 34, 192, 2, 0x6b6961);
  }
  return a;
}
Ink market(int k) {
  Ink a(128, 96);
  Dice r{unsigned(k + 73)};
  Pixel c = neon[k % 6];
  for (int x = 0; x < 128; x += 8) {
    Pixel p = x % 16 ? light(c, -55) : 0xd4b989;
    a.box(x, 0, 8, 10, p);
    a.oval(x + 4, 10, 4, 4, p);
  }
  for (int x : {2, 122})
    a.box(x, 8, 3, 88, 0x211f2a);
  a.box(0, 17, 128, 2, 0xffdda5);
  if (k % 2) {
    for (int x = 11; x < 126; x += 29) {
      int y = 24 + r(10);
      a.box(x, 19, 1, y - 19, 0x130f18);
      a.oval(x, y, 6, 8, 0xac2536);
      a.oval(x, y, 3, 7, 0xff7135);
      a.box(x - 5, y - 6, 11, 1, 0x491c2a);
    }
  }
  for (int i = 0; i < 4; i++) {
    int x = 32 * i;
    a.box(x, 61, 31, 35, 0x5f3632);
    for (int j = 0; j < 3; j++)
      a.box(x + 1, 66 + j * 10, 28, 6, 0x35222b);
    for (int j = 0; j < 22; j++)
      a.oval(x + r(28), 56 + r(9), 3, 3, light(neon[(i + k) % 6], r(70) - 68));
  }
  return a;
}
Ink person(int k, int step, bool back) {
  Ink a(32, 64);
  Pixel coat = light(neon[k % 6], -45 - (k / 6) * 34), dark = 0x101522;
  int s[] = {0, 3, 0, -3};
  int d = s[step];
  a.oval(16, 61, 15, 2, 0x151722);
  for (int side : {-1, 1}) {
    int x = 16 + side * 4;
    a.box(x - 3, 36, 6, 19 + side * d, 0x202439);
    a.box(x - 3, 52 + side * d, 6, 6, 0x303546);
    a.box(x - 3, 56 + side * d, 7, 3, dark);
    a.box(x + side * 5 - 2, 21, 5, 16 - side * d, light(coat, -24));
    a.box(x + side * 5 - 2, 36 - side * d, 4, 5, 0xb16d4a);
  }
  a.box(9, 18, 15, 24, coat);
  a.oval(16, 20, 8, 4, coat);
  a.box(9, 23, 2, 17, light(coat, 47));
  a.box(21, 19, 3, 23, light(coat, -34));
  a.box(13, 12, 6, 6, 0x9c5941);
  a.oval(16, 10, 6, 7, back ? dark : 0xce875b);
  a.oval(16, 7, 6, 5, dark);
  if (!back) {
    a.box(13, 11, 2, 1, dark);
    a.box(18, 11, 2, 1, dark);
    a.box(15, 15, 3, 1, 0x773932);
  }
  if (k % 3 == 1) {
    a.box(11, 21, 2, 20, light(coat, 25));
    a.box(19, 21, 2, 20, light(coat, 25));
    a.box(9, 33, 14, 2, light(coat, 45));
  }
  if (k % 4 == 2) {
    a.oval(16, 3, 4, 3, 0x312133);
    a.box(10, 8, 2, 12, 0x312133);
    a.box(20, 8, 2, 12, 0x312133);
  }
  if (k % 4 == 3) {
    a.box(10, 7, 12, 2, 0xede3c1);
    a.box(12, 17, 9, 3, 0x8e302a);
  }
  if (k % 4 == 0) {
    a.oval(16, 7, 10, 2, 0xe5a04e);
    a.oval(16, 5, 6, 3, 0xffbf64);
  }
  if (back && k % 2) {
    a.box(10, 22, 13, 16, 0x262232);
    a.box(11, 23, 11, 9, 0x514053);
    a.box(11, 32, 11, 1, 0xc88956);
  }
  if (k % 3 == 0) {
    a.box(4, 39, 2, 5, 0xefe6b2);
    a.box(1, 43, 9, 11, 0xdca970);
  }
  return a;
}
} // namespace astra
