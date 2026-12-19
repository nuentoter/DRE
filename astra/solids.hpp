#pragma once
#include "art.hpp"

namespace astra {
struct Box {
  float x, y, z, rx, ry, rz;
  Pixel color;
};

// Intersect the horizontal footprint once per column. The entry/exit
// interval projects to a vertical span including the top or bottom cap.
struct View {
  int w, h;
  float focal, horizon, sn, cs;
  std::vector<Pixel> &pixels;
  std::vector<float> &depth;
  struct Span {
    int left, right;
  };
  std::vector<Span> *damage;
  float elevation = 0;
  float sp = 0, cp = 1;
  // Half-open ownership of rows for the parallel pitched pass.
  int firstRow = 0, lastRow = h;
  // Projected scene coordinates fit signed ints. Truncation plus a
  // positive fractional correction implements ceil without libm.
  static int edge(float v) {
    int i = int(v);
    return i + (v > float(i));
  }
  struct Vertex {
    float x, y, d;
  };
  Vertex camera(float x, float y, float z) const {
    float forward = x * sn + z * cs;
    return {x * cs - z * sn, y * cp - forward * sp, forward * cp + y * sp};
  }
  // Pitch turns vertical edges into sloping lines. Clip the face against
  // the eye plane before dividing, then sample its horizontal spans.
  template <class Paint>
  void face(Vertex a, Vertex b, Vertex c, Vertex d, Paint paint) {
    constexpr float near = .04f;
    Vertex corners[] = {a, b, c, d}, poly[6];
    int count = 0;
    Vertex prev = d;
    for (auto v : corners) {
      if ((v.d >= near) != (prev.d >= near)) {
        float t = (near - prev.d) / (v.d - prev.d);
        poly[count++] = {prev.x + t * (v.x - prev.x),
                         prev.y + t * (v.y - prev.y), near};
      }
      if (v.d >= near)
        poly[count++] = v;
      prev = v;
    }
    if (count < 3)
      return;
    float top = h, bottom = 0, left = w, right = 0;
    for (int k = 0; k < count; k++) {
      auto &p = poly[k];
      p.d = 1.f / p.d;
      p.x = w * .5f + focal * p.x * p.d;
      p.y = horizon - focal * p.y * p.d;
      top = std::min(top, p.y);
      bottom = std::max(bottom, p.y);
      left = std::min(left, p.x);
      right = std::max(right, p.x);
    }
    top = std::max(float(firstRow), top);
    bottom = std::min(float(lastRow), bottom);
    if (left >= w || right <= 0 || top >= bottom)
      return;
    int end = edge(bottom - .5f);
    for (int j = edge(top - .5f); j < end; j++) {
      float y = j + .5f;
      Vertex ends[2];
      int hits = 0;
      prev = poly[count - 1];
      for (int k = 0; k < count && hits < 2; k++) {
        auto v = poly[k];
        if ((v.y > y) != (prev.y > y)) {
          float t = (y - prev.y) / (v.y - prev.y);
          ends[hits++] = {prev.x + t * (v.x - prev.x), y,
                          prev.d + t * (v.d - prev.d)};
        }
        prev = v;
      }
      if (hits != 2)
        continue;
      auto l = ends[0], r = ends[1];
      if (l.x > r.x)
        std::swap(l, r);
      int lo = std::max(0, edge(l.x - .5f)), hi = std::min(w, edge(r.x - .5f));
      if (lo >= hi)
        continue;
      float step = (r.d - l.d) / (r.x - l.x);
      for (int i = lo; i < hi; i++) {
        int off = j * w + i;
        float inv = l.d + step * (i + .5f - l.x);
        if (inv <= 0 || inv * depth[off] <= 1)
          continue;
        float t = 1 / inv;
        Pixel color = paint(i, j, t);
        if (!color)
          continue;
        pixels[off] = color;
        depth[off] = t;
        if (damage) {
          auto &span = (*damage)[j];
          span.left = std::min(span.left, i);
          span.right = std::max(span.right, i + 1);
        }
      }
    }
  }
  void tilted(Box b) {
    b.y -= 1.55f;
    auto center = camera(b.x, b.y, b.z);
    float along = b.rx * fabsf(sn) + b.rz * fabsf(cs);
    float far = center.d + along * cp + b.ry * fabsf(sp);
    // Project the enclosing interval against this worker's band. Both
    // band boundaries lie on or outside the central horizontal ray.
    float vertical = along * fabsf(sp) + b.ry * cp;
    if (far < .04f ||
        fabsf(center.x) >
            far * w * .5f / focal + b.rx * fabsf(cs) + b.rz * fabsf(sn) ||
        center.y > far * (horizon - firstRow) / focal + vertical + .0001f ||
        -center.y >
            far * std::max(0.f, lastRow - horizon) / focal + vertical + .0001f)
      return;
    float x = b.x - copysignf(b.rx, b.x), y = b.y - copysignf(b.ry, b.y),
          z = b.z - copysignf(b.rz, b.z);
    auto origin = camera(x, y, z);
    auto dx = camera(2 * (b.x - x), 0, 0), dy = camera(0, 2 * (b.y - y), 0),
         dz = camera(0, 0, 2 * (b.z - z));
    auto plane = [&](Vertex u, Vertex v, int shade) {
      auto add = [](Vertex a, Vertex b) {
        return Vertex{a.x + b.x, a.y + b.y, a.d + b.d};
      };
      Pixel ink = light(b.color, shade);
      face(origin, add(origin, u), add(add(origin, u), v), add(origin, v),
           [ink](int, int, float) { return ink; });
    };
    if (fabsf(b.x) > b.rx)
      plane(dy, dz, -24);
    if (fabsf(b.z) > b.rz)
      plane(dx, dy, 0);
    if (fabsf(b.y) > b.ry)
      plane(dx, dz, b.y > 0 ? -38 : 24);
  }
  void draw(Box b) {
    b.y -= elevation;
    if (sp != 0)
      return tilted(b);
    float a = b.x * cs - b.z * sn, d = b.x * sn + b.z * cs;
    float r = b.rx * fabsf(sn) + b.rz * fabsf(cs),
          s = b.rx * fabsf(cs) + b.rz * fabsf(sn);
    constexpr float near = .04f;
    float far = d + r, close = std::max(near, d - r);
    if (far < near)
      return;
    float low = b.y - b.ry - 1.55f, high = b.y + b.ry - 1.55f;
    if (high < 0 && horizon - high * focal / far >= h)
      return;
    if (low > 0 && horizon - low * focal / far <= 0)
      return;
    int l = std::max(0, int(w * .5f + focal * (a - s) / (a < s ? close : far)));
    int u = std::min(
        w, int(w * .5f + focal * (a + s) / (a + s > 0 ? close : far)) + 1);
    if (l >= u)
      return;
    Pixel side = light(b.color, -24), front = light(b.color, 0),
          cap = light(b.color, low > 0 ? -38 : 24);
    for (int i = l; i < u; i++) {
      float ray = (i + .5f - w * .5f) / focal;
      float enter = near, exit = 1e4f;
      Pixel face = front;
      auto slab = [&](float v, float center, float radius, Pixel shade) {
        if (fabsf(v) < 1e-8f)
          return fabsf(center) <= radius;
        float extent = copysignf(radius, v);
        float t = (center - extent) / v;
        if (t > enter) {
          enter = t;
          face = shade;
        }
        exit = std::min(exit, (center + extent) / v);
        return enter <= exit;
      };
      if (!slab(sn + ray * cs, b.x, b.rx, side) ||
          !slab(cs - ray * sn, b.z, b.rz, front))
        continue;
      float top = horizon - high * focal / (high > 0 ? enter : exit);
      float bottom = horizon - low * focal / (low < 0 ? enter : exit);
      int end = std::min(h, int(ceilf(bottom - .5f)));
      for (int j = std::max(0, int(ceilf(top - .5f))); j < end; j++) {
        float y = horizon - j - .5f, t = enter;
        Pixel color = face;
        if (y * enter < low * focal || y * enter > high * focal) {
          if (y == 0)
            continue;
          t = (low > 0 ? low : high) * focal / y;
          if (t < enter || t > exit)
            continue;
          color = cap;
        }
        int off = j * w + i;
        if (t >= depth[off])
          continue;
        pixels[off] = color;
        depth[off] = t;
        if (damage) {
          auto &span = (*damage)[j];
          span.left = std::min(span.left, i);
          span.right = std::max(span.right, i + 1);
        }
      }
    }
  }
  enum class Activity { chat, seat, ground, sleep, party };
  void rest(float x, float z, int dir, bool across, int n, float time,
            Activity action, float base = 0) {
    bool chair = action == Activity::seat, floor = action == Activity::ground;
    bool seated = chair || floor, party = action == Activity::party;
    float phase = time * (party ? 2.25f + .54f * (n % 4) : 1.25f) + n * 1.71f;
    Pixel shirt = earth[(n * 5 + n / 4) % 8],
          skin = n % 3 ? 0xc58e68 : 0x996042,
          hair = n % 4 ? 0x211c19 : 0x5d4736;
    auto part = [&](float u, float y, float v, float w, float h, float d,
                    Pixel color) {
      v *= dir;
      if (across) {
        std::swap(u, v);
        std::swap(w, d);
      }
      draw({x + u, base + y, z + v, w * .5f, h * .5f, d * .5f, color});
    };
    if (action == Activity::sleep) {
      float breath = .009f * sinf(phase);
      part(-.65f, .17f, 0, .3f, .25f, .28f, skin);
      part(-.78f, .19f, 0, .16f, .28f, .31f, hair);
      for (int e : {-1, 1})
        part(-.646f, .3f, .053f * e, .017f, .013f, .048f, hair);
      part(-.59f, .306f, 0, .05f, .031f, .044f, skin);
      part(-.25f, .19f + breath, 0, .63f, .31f, .4f, shirt);
      part(-.18f, .33f, .11f, .42f, .12f, .14f, light(shirt, -16));
      part(.07f, .33f, .11f, .13f, .11f, .11f, skin);
      for (int e : {-1, 1}) {
        part(.43f, .14f, e * .105f, .77f, .21f, .18f, 0x353737);
        part(.82f, .17f, e * .105f, .14f, .27f, .18f, 0x201c1a);
      }
      return;
    }
    float hip = chair ? .52f : floor ? .14f : .84f;
    float sway = (party ? .059f : .011f) * sinf(phase);
    float y = hip + (party ? .064f : .009f) * fabsf(cosf(phase));
    part(sway, y + .29f, 0, .4f, .62f, .29f, shirt);
    part(sway, y + .57f, 0, .32f, .09f, .31f, light(shirt, 22));
    part(sway, y + .74f, .025f, .26f, .28f, .25f, skin);
    part(sway, y + .87f, 0, .28f, .11f, .3f, hair);
    part(sway, y + .75f, -.1f, .27f, .21f, .08f, hair);
    for (int e : {-1, 1}) {
      part(sway + e * .059f, y + .75f, .155f, .036f, .028f, .015f, hair);
      float knee = seated ? .32f : 0;
      part(e * .105f, seated ? hip : hip - .18f, knee * .5f, .18f,
           seated ? .18f : .43f, seated ? .45f : .21f, 0x393837);
      part(e * .105f,
           floor   ? .12f
           : chair ? .28f
                   : .26f,
           floor ? .48f : knee, .15f, floor ? .17f : .42f, floor ? .32f : .19f,
           0x302e2d);
      part(e * .105f, .063f, floor ? .66f : knee + .047f, .17f, .126f, .25f,
           0x211e1a);
      float arm = e * .251f + sway, lift = e > 0 ? .08f * sinf(phase) : 0;
      if (party && e > 0)
        lift = .14f + .15f * sinf(phase * .61f);
      part(arm, y + .34f, 0, .13f, .36f, .18f, light(shirt, -10));
      part(arm, y + .2f + lift, .13f, .117f, .14f, .33f, shirt);
      part(arm, y + .2f + lift, .325f, .11f, .12f, .11f, skin);
      if (e > 0 && (party || chair))
        part(arm, y + .26f + lift, .395f, .09f, .17f, .09f, 0xd4b589);
    }
  }
  void walker(float x, float z, int dir, int n, float phase, float base = 0,
              bool resident = false) {
    float scale = (1.57f + .032f * (n % 9)) / 1.75f;
    float stride = sinf(phase), bob = .035f * fabsf(stride);
    Pixel coat = light(earth[(n * 5 + n / 4) % 8], -(n % 3) * 9);
    Pixel skin = n % 3 ? 0xcf946f : 0xa26147,
          hair = n % 4 ? 0x241f1c : 0x573c2b;
    auto part = [&](float dx, float y, float dz, float w, float h, float d,
                    Pixel p) {
      if (resident) {
        // Residents pace along the counter, perpendicular to the street.
        std::swap(w, d);
        std::swap(dx, dz);
        dx *= dir;
        dz *= -dir;
      } else
        dz *= dir;
      draw({x + dx * scale, base + y * scale, z + dz * scale, w * scale * .5f,
            h * scale * .5f, d * scale * .5f, p});
    };
    part(0, 1.1f + bob, 0, .39f, .62f, .27f, coat);
    part(0, 1.42f + bob, 0, .34f, .1f, .31f, light(coat, 30));
    part(0, 1.58f + bob, 0, .245f, .27f, .235f, skin);
    part(0, 1.71f + bob, -.02f, .28f, .12f, .28f, hair);
    part(0, 1.56f + bob, -.1f, .26f, n % 3 ? .22f : .42f, .09f, hair);
    bool close = x * x + z * z < 144;
    if (n % 2 && !resident) {
      Pixel bag = earth[(n / 2 + 4) % 8];
      part(0, 1.12f + bob, -.18f, .31f, .39f, .16f, light(bag, -23));
      if (close) {
        part(0, 1.04f + bob, -.27f, .25f, .15f, .055f, bag);
        part(0, 1.24f + bob, -.26f, .3f, .075f, .035f, bag);
        part(0, 1.18f + bob, -.28f, .045f, .08f, .03f, 0xb49967);
      }
    }
    if (close) {
      part(0, 1.1f + bob, .136f, .018f, .55f, .012f, light(coat, -36));
      part(0, .84f + bob, 0, .4f, .055f, .28f, light(coat, -23));
      part(.093f, 1.245f + bob, .14f, .108f, .085f, .015f, light(coat, -14));
      part(.093f, 1.282f + bob, .15f, .12f, .027f, .014f, light(coat, 12));
    }
    if (n % 5 == 0)
      part(0, 1.69f + bob, .12f, .32f, .04f, .18f, coat);
    for (int side : {-1, 1}) {
      float step = side * stride,
            lift = .115f * std::max(0.f, side * cosf(phase));
      if (close && n % 2 && !resident)
        part(side * .136f, 1.21f + bob, .14f, .043f, .41f, .026f, 0x3a3027);
      float leg = side * .105f, arm = side * .25f;
      part(leg, .63f + bob, .055f * step, .17f, .43f, .2f, 0x383634);
      part(leg, .28f + lift, .15f * step, .145f, .44f, .16f, 0x302e2d);
      part(leg, .055f + lift, .15f * step + .04f, .16f, .11f, .255f, 0x231e19);
      part(arm, 1.23f + bob, -.045f * step, .13f, .34f, .18f, light(coat, -12));
      part(arm, .97f + bob, -.13f * step, .12f, .26f, .15f, coat);
      part(arm, .81f + bob, -.13f * step, .105f, .13f, .13f, skin);
      part(side * .057f, 1.59f + bob, .119f, .035f, .032f, .016f, hair);
    }
  }
};
} // namespace astra
