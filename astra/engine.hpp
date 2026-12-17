#pragma once
#include "art.hpp"
#include <array>

namespace astra {
struct Camera {
  float x = .16f, z = 2.5f, yaw = -.04f, lift = .19f;
  bool operator==(const Camera &) const = default;
  void move(float forward, float right) {
    x = std::clamp(x + forward * sinf(yaw) + right * cosf(yaw), -1.82f, 1.82f);
    z = std::clamp(z + forward * cosf(yaw) - right * sinf(yaw), .55f, 95.45f);
  }
};
struct Panel {
  float x, z, dx, dz, bottom, height;
  int id;
};
struct Actor {
  float depth, lateral, h;
  int id;
};
struct Engine {
  int w, h;
  float focal;
  std::vector<Ink> atlas;
  std::vector<Panel> panels;
  std::vector<Pixel> background, frame;
  std::vector<float> depth;
  struct Span {
    int left, right;
  };
  std::vector<Span> damage;
  Camera previous;
  bool valid = false;
  int rebuilds = 0;
  static constexpr int population = 192;
  static constexpr int people = 24;
  const bool columns;
  explicit Engine(int width, bool transpose = true)
      : w(width), h(width * 9 / 16), focal(w * .63f), background(w * h),
        frame(w * h), depth(w * h), damage(h, {w, 0}), columns(transpose) {
    for (int i = 0; i < 6; i++)
      atlas.push_back(facade(i));
    for (int i = 0; i < 6; i++)
      atlas.push_back(sign(i));
    for (int i = 0; i < 6; i++)
      atlas.push_back(cross(i));
    for (int i = 0; i < 6; i++)
      atlas.push_back(market(i));
    // The static sampler advances down columns. Keep walking sprites row-major.
    if (columns)
      for (auto &t : atlas) {
        auto src = t.data;
        for (int x = 0; x < t.w; ++x)
          for (int y = 0; y < t.h; ++y)
            t.data[x * t.h + y] = src[y * t.w + x];
      }
    for (int i = 0; i < 18; i++)
      for (int j = 0; j < 8; j++)
        atlas.push_back(person(i, j % 4, j >= 4));
    for (int i = 0; i < 24; i++) {
      float z = i * 4.f;
      for (int side : {-1, 1}) {
        int k = (i * 5 + (side > 0 ? 3 : 0)) % 6;
        panels.push_back({side * 3.f, z, 0, 4, 0, 24, k});
        panels.push_back({side * 2.98f, z + (side > 0 ? 3 : 1),
                          -side * (.82f + .17f * (i % 3)), 0,
                          2.8f + .55f * (k % 3), 3.9f, 6 + k});
        panels.push_back({side * 2.13f, z, 0, 4, 0, 2.85f, 18 + k});
        if (i % 3 == 1)
          panels.push_back(
              {side * 3.f, z + 2, -side * 1.6f, 0, 8, 6, 6 + (k + 2) % 6});
      }
      panels.push_back({-3, z + 2, 6, 0, 4.2f + (i % 3), 3, 12 + i % 6});
    }
    for (float z : {0.f, 96.f})
      panels.push_back({-3, z, 6, 0, 0, 24, 1});
  }
  size_t bytes() const {
    size_t n =
        (frame.capacity() + background.capacity()) * sizeof(Pixel) +
        depth.capacity() * sizeof(float) + damage.capacity() * sizeof(Span) +
        panels.capacity() * sizeof(Panel) + atlas.capacity() * sizeof(Ink);
    for (auto &a : atlas)
      n += a.data.capacity() * sizeof(Pixel);
    return n;
  }
  // Clip each vertical plane to the horizontal frustum. One intersection per
  // screen column gives constant depth and an affine vertical texture step.
  template <bool Vertical>
  void bake(Camera c, float sn, float cs, float horizon) {
    rebuilds++;
    std::fill(background.begin(), background.end(), 0xff7598a3);
    std::fill(depth.begin(), depth.end(), 1e4f);
    for (auto p : panels) {
      float x = p.x - c.x, z = p.z - c.z;
      float a = x * cs - z * sn, b = x * sn + z * cs,
            da = p.dx * cs - p.dz * sn, db = p.dx * sn + p.dz * cs;
      if (std::max(b, b + db) < .04f)
        continue;
      // Reject whole signs and suspended wires before visiting columns.
      float maxD = std::max(b, b + db);
      if (p.bottom > 1.55f && (p.bottom - 1.55f) * focal >= horizon * maxD)
        continue;
      int lo = 0, hi = w;
      if (std::min(b, b + db) > .04f) {
        float l = focal * a / b + w * .5f,
              r = focal * (a + da) / (b + db) + w * .5f;
        lo = std::max(0, int(std::min(l, r)));
        hi = std::min(w, int(std::max(l, r)) + 1);
      }
      const Ink &t = atlas[p.id];
      for (int i = lo; i < hi; i++) {
        float ray = (i + .5f - w * .5f) / focal, den = da - ray * db;
        if (fabsf(den) < 1e-7f)
          continue;
        float u = (ray * b - a) / den;
        if (u < 0 || u >= 1)
          continue;
        float d = b + db * u;
        if (d < .04f)
          continue;
        float scale = focal / d;
        float bottom = horizon + (1.55f - p.bottom) * scale,
              top = bottom - p.height * scale;
        int start = std::max(0, int(ceilf(top - .5f))),
            end = std::min(h, int(ceilf(bottom - .5f)));
        if (start >= end)
          continue;
        int col = std::min(t.w - 1, int(t.w * u));
        float step = t.h / (p.height * scale);
        int v = int((start + .5f - top) * step * 65536), dv = int(step * 65536);
        const auto column = t.data.data() + col * (Vertical ? t.h : 1);
        int off = start * w + i;
        for (int y = start; y < end; y++, off += w, v += dv) {
          if (depth[off] <= d)
            continue;
          Pixel color =
              column[std::clamp(v >> 16, 0, t.h - 1) * (Vertical ? 1 : t.w)];
          if (color) {
            depth[off] = d;
            background[off] = color;
          }
        }
      }
    }
    // Broken reflections on wet paving. Read only the sky side of the horizon.
    for (int y = std::max(0, int(horizon) + 1); y < h; y++) {
      float d = 1.55f * focal / (y + .5f - horizon);
      int mirror = std::clamp(int(2 * horizon - y), 0, h - 1) * w;
      for (int i = 0; i < w; i++) {
        int off = y * w + i;
        if (depth[off] <= d)
          continue;
        unsigned noise = (unsigned(i / 4) * 1234567u + unsigned(y) * 98765431u);
        noise ^= noise >> 13;
        int shift = int(noise % 11) - 5;
        Pixel reflected = background[mirror + std::clamp(i + shift, 0, w - 1)];
        Pixel tint = (noise & 16) ? 0x101523 : 0x1a2030;
        background[off] = 0xff000000u | (((reflected & 0xfcfcfc) >> 2) + tint);
        depth[off] = d;
      }
    }
  }
  void render(Camera c, float time, bool force = false) {
    float sn = sinf(c.yaw), cs = cosf(c.yaw),
          horizon = h * .5f + c.lift * focal;
    if (force || !valid || !(c == previous)) {
      if (columns)
        bake<true>(c, sn, cs, horizon);
      else
        bake<false>(c, sn, cs, horizon);
      previous = c;
      valid = true;
      std::copy(background.begin(), background.end(), frame.begin());
    } else {
      for (int y = 0; y < h; y++) {
        auto [l, r] = damage[y];
        if (l < r)
          std::copy(background.begin() + y * w + l,
                    background.begin() + y * w + r, frame.begin() + y * w + l);
      }
    }
    std::fill(damage.begin(), damage.end(), Span{w, 0});
    // Cull before animation selection. Sorted cutouts require no dynamic z
    // writes.
    std::array<Actor, population> visible;
    int count = 0;
    for (int n = 0; n < population; n++) {
      int lane = n % 4, dir = lane % 2 ? 1 : -1;
      float phase = n * 1.179f + time * 1.9f;
      float x = (lane - 1.5f) * .88f + .19f * sinf(phase) - c.x;
      float z = fmodf(96 + (n / 4) * 2.f + lane * .47f +
                          dir * time * (.8f + .07f * lane),
                      96.f);
      if (z < 0)
        z += 96;
      z -= c.z;
      // Pedestrians yield sideways in the visitor's immediate path.
      if (fabsf(z) < 1.65f && fabsf(x) < .68f) {
        float side = x >= 0 ? 1.f : -1.f;
        if (c.x > 1.1f)
          side = -1;
        if (c.x < -1.1f)
          side = 1;
        float weight = std::clamp((1.65f - fabsf(z)) * .95f, 0.f, 1.f);
        x += (side * .68f - x) * weight;
        x = std::clamp(x, -1.89f - c.x, 1.89f - c.x);
      }
      float d = x * sn + z * cs, a = x * cs - z * sn;
      if (d < .48f || fabsf(a) > d * w * .5f / focal + .55f)
        continue;
      int step = int(time * 7 + n) % 4;
      visible[count++] = {d, a, 1.57f + .032f * (n % 9) + .02f * (step % 2),
                          people + ((n * 7 + n / 4) % 18) * 8 + step +
                              (dir * cs > 0 ? 4 : 0)};
    }
    std::sort(visible.begin(), visible.begin() + count,
              [](auto a, auto b) { return a.depth > b.depth; });
    for (int n = 0; n < count; n++) {
      auto [d, a, height, id] = visible[n];
      float scale = focal / d;
      int sy = std::max(2, int(height * scale)), sx = sy / 2;
      int left = int(w * .5f + a * scale) - sx / 2,
          top = int(horizon + scale * 1.55f) - sy;
      int l = std::max(0, left), r = std::min(w, left + sx);
      if (l >= r)
        continue;
      int du = (32 << 16) / sx;
      for (int y = std::max(0, top); y < std::min(h, top + sy); y++) {
        auto &s = damage[y];
        s.left = std::min(l, s.left);
        s.right = std::max(r, s.right);
        auto row = atlas[id].data.data() + ((y - top) * 64 / sy) * 32;
        int u = (l - left) * du;
        for (int i = l; i < r; i++, u += du) {
          Pixel pixel = row[u >> 16];
          if (pixel && d <= depth[y * w + i])
            frame[y * w + i] = pixel;
        }
      }
    }
  }
};
} // namespace astra
