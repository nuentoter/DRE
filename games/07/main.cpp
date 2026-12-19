#include "view.hpp"
#include <chrono>
#include <iostream>
#include <string>
#ifdef WHEEL_DISPLAY
#include <SDL.h>
#endif
using namespace wheel;
using Timer = std::chrono::steady_clock;
void require(bool condition, const char *message) {
  if (!condition)
    throw std::runtime_error(message);
}
void verify() {
  std::array<Car, 1200> reference{};
  Car c;
  for (int t = 0; t < 1200; t++) {
    c.step(tape(t));
    reference[t] = c;
  }
  for (int rate : {30, 60, 144}) {
    Clock clock;
    Car replay;
    int tick = 0;
    for (int frame = 0; frame < 10 * rate; frame++) {
      clock.advance(
          (frame + 1) * 1000000000LL / rate - frame * 1000000000LL / rate, [&] {
            require(tick < 1200, "extra tick");
            replay.step(tape(tick));
            require(replay == reference[tick], "display pacing changed state");
            tick++;
          });
    }
    require(tick == 1200 && replay == Car{}, "tick count or reset");
  }
  for (int i : {360, 440, 520, 600, 680, 1000, 1081}) {
    auto a = reference[i - 1];
    std::cout << i << " " << a.x << " " << a.z << " " << a.speed << " " << a.yaw
              << " " << a.passed << "\n";
  }
  auto stop = reference[999];
  require(stop.result == Result::finished && stop.speed == 0 &&
              stop.passed == 4 && std::abs(stop.z - 65.58589) < .001 &&
              std::abs(stop.x - .16735) < .001 && std::abs(stop.yaw) < 1e-8,
          "cone run");
  for (int i = 0; i < 600; i++)
    c.step({0, true});
  require(c.result == Result::missed, "straight line bypass");
  c.step({0, false, false, true});
  require(c == Car{}, "reset after failure");
  Frame f;
  f.draw(stop);
  auto image = f.rgb;
  f.draw(reference[410]);
  require(image != f.rgb, "frozen frame");
  f.draw(stop);
  require(image == f.rgb, "unstable redraw");
}
void measure() {
  Frame f;
  Car c;
  std::vector<double> times;
  times.reserve(500);
  unsigned digest = 0;
  for (int i = 0; i < 550; i++) {
    for (int j = 0; j < 2; j++)
      c.step(tape(i * 2 + j));
    auto start = Timer::now();
    f.draw(c);
    auto end = Timer::now();
    if (i >= 50)
      times.push_back(
          std::chrono::duration<double, std::milli>(end - start).count());
    for (auto p : f.rgb)
      digest = digest * 31u + p;
  }
  std::sort(times.begin(), times.end());
  std::cout << "render ms median " << (times[249] + times[250]) / 2 << " p95 "
            << times[474] << " p99 " << times[494] << " checksum " << digest
            << "\n";
}
#ifdef WHEEL_DISPLAY
void play(bool smoke) {
  SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
  if (SDL_Init(SDL_INIT_VIDEO))
    throw std::runtime_error(SDL_GetError());
  auto win =
      SDL_CreateWindow("For the Love of the Wheel", SDL_WINDOWPOS_CENTERED,
                       SDL_WINDOWPOS_CENTERED, 960, 540, 0);
  if (!win)
    throw std::runtime_error(SDL_GetError());
  Frame f;
  auto src = SDL_CreateRGBSurfaceWithFormatFrom(
      f.rgb.data(), 480, 270, 32, 480 * 4, SDL_PIXELFORMAT_ARGB8888);
  if (!src)
    throw std::runtime_error(SDL_GetError());
  Clock clock;
  Car c;
  int replay = -1;
  auto then = Timer::now();
  bool run = true;
  do {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT)
        run = false;
      if (event.type == SDL_KEYDOWN && !event.key.repeat) {
        auto k = event.key.keysym.sym;
        if (k == SDLK_ESCAPE)
          run = false;
        if (k == SDLK_r || k == SDLK_p) {
          c = {};
          replay = k == SDLK_p ? 0 : -1;
          clock = {};
        }
      }
    }
    auto keys = SDL_GetKeyboardState(nullptr);
    auto now = Timer::now();
    clock.advance(
        std::min<std::int64_t>(
            100000000,
            std::chrono::duration_cast<std::chrono::nanoseconds>(now - then)
                .count()),
        [&] {
          if (replay >= 0) {
            c.step(tape(replay));
            if (++replay > 1080)
              replay = -1;
          } else
            c.step({keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A],
                    bool(keys[SDL_SCANCODE_W]), bool(keys[SDL_SCANCODE_S])});
        });
    then = now;
    std::string title = "07   For the Love of the Wheel    ";
    title += c.result == Result::missed     ? "Missed   R retry"
             : c.result == Result::finished ? "Clean run!   R reset"
             : replay >= 0                  ? "Replay"
                                            : "WASD drive   P replay   R reset";
    title += "    " + std::to_string(int(c.speed * 3.6)) + " km/h   " +
             std::to_string(c.passed) + "/4";
    SDL_SetWindowTitle(win, title.c_str());
    f.draw(c);
    auto dst = SDL_GetWindowSurface(win);
    if (!dst || SDL_BlitScaled(src, nullptr, dst, nullptr) ||
        SDL_UpdateWindowSurface(win))
      throw std::runtime_error(SDL_GetError());
    SDL_Delay(1);
  } while (run && !smoke);
  SDL_FreeSurface(src);
  SDL_DestroyWindow(win);
  SDL_Quit();
}
#endif
int main(int argc, char **argv) try {
  std::string option = argc == 2 ? argv[1] : "";
  if (option == "--test")
    verify();
  else if (option == "--frames")
    measure();
  else if (option == "--snapshot") {
    Car c;
    for (int i = 0; i < 360; i++)
      c.step(tape(i));
    Frame f;
    f.draw(c);
    f.save();
  }
#ifdef WHEEL_DISPLAY
  else if (option.empty() || option == "--smoke")
    play(option == "--smoke");
#endif
  else
    throw std::runtime_error("Use --test, --snapshot or --frames");
  return 0;
} catch (const std::exception &e) {
  std::cerr << e.what() << "\n";
  return 1;
}
