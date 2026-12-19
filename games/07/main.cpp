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
void verifyHandling() {
  double pavement = 0;
  for (auto surface : {Surface::pavement, Surface::gravel}) {
    Car base = Car::start(Mode::braking, surface);
    auto c = base;
    int ticks = 0;
    double low = 0;
    while (c.speed > 0 && ticks < 600) {
      c.step({0, false, true});
      low = std::min(low, c.handling.pitch.angle);
      ++ticks;
    }
    require(c.speed == 0 && c.handling.gear == 1 && low < -.03,
            "braking response");
    double decel = std::min(7.5, Handling::grip(surface));
    // Sum the positive post-step speeds independently.
    int n = int(std::ceil(12 * hz / decel)) - 1;
    double expected = (12. * n - decel * n * (n + 1) / (2 * hz)) / hz;
    require(std::abs(c.z - expected) < 1e-8, "stopping distance");
    if (surface == Surface::pavement)
      pavement = c.z;
    else
      require(c.z > pavement, "surface ordering");
    std::cout << (surface == Surface::pavement ? "pavement" : "gravel") << " "
              << c.z << " m, " << ticks << " ticks, pitch " << low << " rad\n";
    for (int rate : {30, 60, 144}) {
      Clock clock;
      Car r = base;
      int tick = 0;
      for (int i = 0; i < rate * 3; i++)
        clock.advance((i + 1) * 1000000000LL / rate - i * 1000000000LL / rate,
                      [&] {
                        r.step({0, false, true});
                        if (++tick == ticks)
                          require(r == c, "braking cadence");
                      });
      require(tick == 360 && r.z == c.z, "brake hold");
    }
    for (int i = 0; i < hz * 2; i++)
      c.step({});
    require(std::abs(c.handling.pitch.angle) < 1e-6, "suspension settling");
    auto demo = Car::start(Mode::slalom, surface);
    for (int i = 0; i < 1800; i++)
      demo.step(demonstration(demo));
    require(demo.result == Result::finished && demo.passed == 4 &&
                demo.speed == 0,
            "handling slalom");
    auto corner = base;
    for (int i = 0; i < 30; i++)
      corner.step({1});
    require(corner.handling.roll.angle < -.01 && corner.yaw > 0,
            "cornering roll");
    auto combined = base;
    combined.step({1, false, true});
    require(combined.yaw < corner.yaw / 30, "shared grip budget");
    Handling engine;
    double speed = 0;
    for (int i = 0; i < hz * 8; i++)
      engine.update(speed, {0, true}, surface);
    require(engine.gear == 3 && speed > 20 && engine.rpm > 2200, "upshifts");
    for (int i = 0; i < hz * 7; i++)
      engine.update(speed, {0, false, true}, surface);
    require(engine.gear == 1 && speed == 0 && engine.rpm == 850, "downshifts");
  }
}
void verify() {
  verifyHandling();
  std::array<Car, 1200> reference{};
  Car c = Car::start(Mode::control);
  for (int t = 0; t < 1200; t++) {
    c.step(tape(t));
    reference[t] = c;
  }
  for (int rate : {30, 60, 144}) {
    Clock clock;
    Car replay = Car::start(Mode::control);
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
    require(tick == 1200 && replay == Car::start(Mode::control),
            "tick count or reset");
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
  require(c == Car::start(Mode::control), "reset after failure");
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
  Car c = Car::start(Mode::control);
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
  Surface selected = Surface::pavement;
  int replay = -1;
  bool demo = false;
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
        if (k == SDLK_r || k == SDLK_p || k == SDLK_g || k == SDLK_b ||
            k == SDLK_t) {
          demo = k == SDLK_t;
          if (k == SDLK_g)
            selected = selected == Surface::gravel ? Surface::pavement
                                                   : Surface::gravel;
          c = k == SDLK_p
                  ? Car::start(Mode::control)
                  : Car::start(k == SDLK_b ? Mode::braking : Mode::slalom,
                               selected);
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
            if (++replay > 1080) {
              c = Car::start(Mode::slalom, selected);
              replay = -1;
            }
          } else if (demo)
            c.step(demonstration(c));
          else if (c.mode == Mode::braking)
            c.step({0, false, true});
          else
            c.step({keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A],
                    bool(keys[SDL_SCANCODE_W]), bool(keys[SDL_SCANCODE_S])});
        });
    then = now;
    std::string title = "07   For the Love of the Wheel    ";
    title += c.surface == Surface::gravel ? "Gravel   " : "Pavement   ";
    if (c.mode == Mode::braking)
      title += "Braking " + std::to_string(int(std::round(c.z * 100))) +
               " cm   G surface   B repeat   R drive";
    else
      title +=
          c.result == Result::missed     ? "Missed   R retry"
          : c.result == Result::finished ? "Clean run!   R reset"
          : replay >= 0 || demo
              ? "Replay"
              : "WASD   G surface   B brakes   T demo   P classic   R reset";
    title += "    " + std::to_string(int(c.speed * 3.6)) + " km/h   " +
             std::to_string(c.passed) + "/4";
    if (c.mode != Mode::control)
      title += "   Gear " + std::to_string(c.handling.gear) + "   " +
               std::to_string(int(c.handling.rpm)) + " rpm";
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
  else if (option == "--gravel") {
    Car c = Car::start(Mode::slalom, Surface::gravel);
    for (int i = 0; i < 490; i++)
      c.step(demonstration(c));
    Frame f;
    f.draw(c);
    f.save();
  } else if (option == "--snapshot") {
    Car c = Car::start(Mode::control);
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
    throw std::runtime_error("Use --test, --snapshot, --gravel or --frames");
  return 0;
} catch (const std::exception &e) {
  std::cerr << e.what() << "\n";
  return 1;
}
