#pragma once
#include "lane.hpp"
#include "solids.hpp"

namespace wheel {
enum class Camera { chase, cockpit };
inline void toggle(Camera &camera) {
  camera = camera == Camera::chase ? Camera::cockpit : Camera::chase;
}

// Driver-relative geometry in metres. The same depth buffer and near plane
// as the outside world keep the bonnet and dashboard in front of the road.
inline void cabin(astra::View v, const Car &car) {
  using astra::Pixel;
  using V = astra::View::Vertex;
  v.sn = 0;
  v.cs = 1;
  auto p = [&](float x, float y, float z) { return v.camera(x, y, z); };
  auto panel = [&](V a, V b, V c, V d, Pixel color) {
    v.face(a, b, c, d, [=](int, int, float) { return color | 0xff000000u; });
  };
  auto rect = [&](float x, float y, float z, float w, float h, Pixel color) {
    panel(p(x - w, y - h, z), p(x + w, y - h, z), p(x + w, y + h, z),
          p(x - w, y + h, z), color);
  };
  // Painted bonnet, pressed metal ridges and the rubber window seal.
  auto bonnet = [&](float x, float w, float rise, Pixel color) {
    panel(p(x - w, -.325f + rise, .84f), p(x + w, -.325f + rise, .84f),
          p(x + w, -.39f + rise, 1.96f), p(x - w, -.39f + rise, 1.96f), color);
  };
  bonnet(.29f, .84f, 0, 0xc05430);
  for (float x : {-.34f, .92f})
    bonnet(x, .022f, .008f, 0xed8651);
  for (int s : {-1, 1}) {
    auto post = [&](float x, float width, Pixel ink) {
      panel(p(s * x, -.32f, .67f), p(s * (x + width), -.32f, .67f),
            p(s * (.51f * x + width), .17f, .45f), p(s * .51f * x, .17f, .45f),
            ink);
    };
    post(.607f, .072f, 0x282730);
    post(.59f, .017f, 0x785544);
  }
  rect(0, .175f, .41f, .5f, .028f, 0x23212a);
  panel(p(-.79f, -.215f, .91f), p(.93f, -.215f, .91f), p(.93f, -.211f, .65f),
        p(-.79f, -.211f, .65f), 0x44434a);
  rect(0, -.43f, .65f, .9f, .22f, 0x282832);
  rect(0, -.24f, .647f, .85f, .004f, 0xc17d4a);
  for (int s : {-1, 1}) {
    rect(.416f * s, -.30f, .64f, .096f, .048f, 0x111721);
    for (int i = -2; i <= 2; i++)
      rect(.416f * s, -.30f + i * .016f, .637f, .086f, .0034f, 0x545760);
  }
  // Recessed instrument binnacle and passenger-side trim.
  rect(0, -.26f, .625f, .211f, .088f, 0x191920);
  rect(0, -.175f, .62f, .211f, .005f, 0x514e50);
  rect(.392f, -.21f, .64f, .082f, .015f, 0x171a22);
  for (int i = 0; i < 4; i++)
    rect(.34f + i * .026f, -.21f, .638f, .009f, .007f,
         i == 0 ? 0xc84927 : 0x464856);
  // Two analogue instruments with raised bezels and illuminated needles.
  auto dial = [&](float x, float fraction) {
    constexpr float y = -.242f;
    auto point = [&](float r, float angle, float z) {
      return p(x + r * sinf(angle), y + r * cosf(angle), z);
    };
    for (int i = 0; i < 32; i++) {
      float a = i * .19634954f, b = (i + 1) * .19634954f;
      panel(point(.078f, a, .602f), point(.078f, b, .602f),
            point(.071f, b, .595f), point(.071f, a, .595f), 0x786b59);
      panel(point(.071f, a, .595f), point(.071f, b, .595f), point(0, 0, .595f),
            point(0, 0, .595f), 0x111a23);
    }
    for (int i = 0; i <= 16; i++) {
      float a = -2.2f + i * .275f, r = i % 2 ? .058f : .051f;
      panel(point(r, a - .035f, .593f), point(.066f, a - .035f, .593f),
            point(.066f, a + .035f, .593f), point(r, a + .035f, .593f),
            i > 13 ? 0xff683f : 0xffdfa4);
    }
    float a = -2.2f + 4.4f * std::clamp(fraction, 0.f, 1.f);
    panel(point(.006f, a - 1.57f, .591f), point(.063f, a, .591f),
          point(.006f, a + 1.57f, .591f), point(.012f, a + 3.14f, .591f),
          0xff683a);
    rect(x, y, .587f, .006f, .006f, 0xffdfa4);
  };
  dial(-.092f, car.speed * 3.6 / 100);
  dial(.092f, car.handling.rpm / 6500);
  // Seven-segment gear indicator.
  int mask = std::array{0, 0x24, 0x5d, 0x6d}[car.handling.gear];
  for (int i = 0; i < 7; i++)
    if (mask & (1 << i)) {
      if (i % 3 == 0)
        rect(0, -.229f - i * .005f, .59f, .009f, .002f, 0x84ffbf);
      else
        rect(i % 3 == 1 ? -.009f : .009f, i < 3 ? -.2365f : -.2515f, .59f,
             .002f, .007f, 0x84ffbf);
    }
  // Progress lights set into the dash keep the windscreen clear.
  for (int i = 0; i < (car.mode == Mode::county ? 3 : 4); i++)
    rect(-.293f + i * .019f, -.215f, .625f, .006f, .005f,
         i < car.passed ? 0x66e7af : 0x656474);
  // Tilt the steering column away from the seat. The leather rim rotates
  // with the steering command, independent of the suspension's roll.
  auto ring = [&](float angle, float radius, float offset) {
    float y = cosf(angle) * radius;
    return p(sinf(angle) * radius, -.276f + y, .465f + y * .32f + offset);
  };
  float turn = car.steering * .93f;
  for (int i = 0; i < 48; i++) {
    float a = turn + (i - .5f) * .1308997f, b = a + .1308997f;
    panel(ring(a, .185f, 0), ring(b, .185f, 0), ring(b, .162f, 0),
          ring(a, .162f, 0), i == 0 ? 0xf29a45 : 0x191921);
    panel(ring(a, .162f, 0), ring(b, .162f, 0), ring(b, .161f, .016f),
          ring(a, .161f, .016f), 0x52453c);
  }
  rect(0, -.278f, .453f, .057f, .038f, 0x282731);
  rect(0, -.257f, .451f, .025f, .004f, 0xcd8652);
  for (float angle : {-1.36f, 1.36f, 3.14159f}) {
    float a = turn + angle;
    panel(ring(a - .35f, .025f, .022f), ring(a - .09f, .17f, .022f),
          ring(a + .09f, .17f, .022f), ring(a + .35f, .025f, .022f), 0x48464a);
  }
}
} // namespace wheel
