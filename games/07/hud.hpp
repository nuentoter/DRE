#pragma once
#include "../../src/chamber/bitmap_font.hpp"
#include "mail.hpp"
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
inline void printText(Frame &frame, int x, int y, std::string_view line,
                      Pixel color = 0) {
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
              frame.rgb[(y + row) * Frame::w + x + col] = color   ? color
                                                          : label ? 0xffe2ebef
                                                                  : 0xffffc563;
        break;
      }
    x += 6;
  }
}
inline void hud(Frame &frame, const Car &car, bool parked, bool demo,
                bool hints, int fps, bool workshop = false,
                const Mail &mail = {}, bool countyMap = false) {
  auto text = [&](int x, int y, std::string_view line, Pixel color = 0) {
    printText(frame, x, y, line, color);
  };
  if (workshop) {
    auto band = [&](int top, int bottom, Pixel color) {
      std::fill(frame.rgb.begin() + top * Frame::w,
                frame.rgb.begin() + bottom * Frame::w, color);
    };
    band(0, 36, 0xff12212b);
    band(35, 36, 0xffecad4b);
    band(208, 270, 0xff12212b);
    band(208, 209, 0xff5edbb4);
    auto &b = car.handling.build;
    text(12, 7, "BIRCH FALLS   /   GARAGE");
    text(12, 21, car.handling.spec().name, 0xfff1f5f8);
    text(192, 21, b.shortGears ? "SHORT GEARS" : "STANDARD GEARS", 0xffa4bccb);
    if (!parked)
      text(176, 7, countyMap ? "01B POST OFFICE / MAIL" : mail.status(car));
    text(358, 7, parked ? "PARKED" : "IN SERVICE", 0xff64dfb7);
    text(358, 21, std::to_string(int(car.handling.spec().mass)) + " kg",
         0xfff1f5f8);
    if (parked) {
      text(12, 222, "E retrieve vehicle     ESC quit and keep parked");
      text(12, 244, "your current build is saved at birch falls");
    } else {
      text(
          12, 216,
          "V vehicle   1 paint   2 panels   3 rims   0 factory look   J gears");
      if (b.model) {
        text(12, 231, b.low ? "H low range" : "H high range");
        text(122, 231, b.rearOnly ? "F rear drive" : "F four wheel drive");
        text(262, 231, b.locked ? "X locked" : "X open diff");
      } else
        text(12, 231, "mouse orbit    wheel zoom    MMB reset view");
      band(245, 270, 0xff203742);
      text(12, 253,
           "E park and save        ENTER back to road        mouse orbit");
    }
    return;
  }
  bool county = car.mode == Mode::county;
  if (county && !countyMap && mail.delivered >= 0) {
    for (int y = 246; y < 262; y++)
      std::fill_n(frame.rgb.begin() + y * Frame::w + 12, 286, 0xff12212b);
    text(19, 251, "MAIL  " + mail.status(car));
  }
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
  if (countyMap) {
    text(144, 21, "F2 map  T tour  R garage  U turn  K test road");
    text(144, 31, "SPACE brake  DOWN rev  F1 hints  ESC quit");
    if (bay)
      text(144, 41, "UP drive into garage");
    if (drive)
      text(288, 41, "H range  F drive  X lock");
    return;
  }
  text(144, 21,
       county ? "R reset  T tour  U turn  N road  L cones  G surface"
              : "R reset  T demo  L county  N road  G surface");
  text(144, 31, "SPACE brake DOWN rev  B test P tape  F1 hide ESC quit");
  if (bay)
    text(144, 41,
         std::sin(car.yaw) > .9 ? "UP drive into garage" : "garage on right");
  if (drive)
    text(288, 41, "H range  F drive  X lock");
}
} // namespace wheel
