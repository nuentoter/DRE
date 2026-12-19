#pragma once
#include "../../src/chamber/bitmap_font.hpp"
#include "garage.hpp"
#include "view.hpp"
#include <chrono>
#include <string_view>

namespace wheel {
struct FrameRate {
  using Clock = std::chrono::steady_clock;
  Clock::time_point start;
  int frames = 0, fps = 0;
  void presented(Clock::time_point now) {
    ++frames;
    double seconds = std::chrono::duration<double>(now - start).count();
    if (seconds >= .5) {
      fps = int(std::round(frames / seconds));
      frames = 0;
      start = now;
    }
  }
};

// Uppercase marks keys in the layout. All labels use Chamber's 5x7 face.
inline void hud(Frame &frame, const Car &car, bool parked, bool demo,
                bool hints, int fps) {
  auto text = [&](int x, int y, std::string_view line, Pixel color = 0) {
    for (char c : line) {
      if (x + 5 > Frame::w)
        break;
      bool label = c >= 'a' && c <= 'z';
      if (label)
        c -= 'a' - 'A';
      if (c != ' ')
        for (auto &g : dre::chamber::font) {
          if (g.letter != c)
            continue;
          for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
              if (g.rows[row] & (16 >> col))
                frame.rgb[(y + row) * Frame::w + x + col] = color ? color
                                                            : label
                                                                ? 0xffe2ebef
                                                                : 0xffffc563;
          break;
        }
      x += 6;
    }
  };
  bool county = car.mode == Mode::county;
  bool stopped = county && !demo && car.speed == 0;
  bool bay = Garage::inBay(car);
  bool drive = stopped && car.handling.build.model;
  int rows = !hints ? 1 : parked ? 2 : (bay || drive) ? 4 : 3;
  int left = hints ? 138 : 414;
  for (int y = 8; y < 8 + rows * 10 + 4; y++)
    std::fill_n(frame.rgb.begin() + Frame::w * y + left, 472 - left,
                0xff172530);
  auto counter = fps ? std::to_string(fps) : "--";
  text(467 - 6 * (int(counter.size()) + 4), 11, counter + " FPS", 0xff66e7af);
  if (!hints)
    return;
  text(144, 11, "C view  TAB mouse  WHEEL zoom  MMB center");
  if (parked) {
    text(144, 21, "E retrieve  F1 hints  ESC quit");
    return;
  }
  text(144, 21,
       county ? "R reset  T tour  U turn  N road  L cones  G surface"
              : "R reset  T demo  L county  N road  G surface");
  text(144, 31,
       bay && stopped
           ? "1 paint  2 panels  3 rims  0 stock look  F1 hide"
           : "SPACE brake DOWN rev  B test P tape  F1 hide ESC quit");
  if (bay)
    text(144, 41, stopped ? "V car  J gears  E park" : "E park");
  if (drive)
    text(288, 41, "H range  F drive  X lock");
}
} // namespace wheel
