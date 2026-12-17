#include "engine.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#ifdef ASTRA_DISPLAY
#include <SDL.h>
#endif
using namespace astra;
using Clock = std::chrono::steady_clock;
Camera tour(float t) {
  return {.55f * sinf(t), 1 + fmodf(t * 2, 94), .3f * sinf(.6f * t),
          .11f + .08f * sinf(.7f * t)};
}
void snapshot(const Engine &e) {
  std::ofstream out("astra.ppm", std::ios::binary);
  out << "P6\n" << e.w << " " << e.h << "\n255\n";
  for (auto c : e.frame)
    for (int s : {16, 8, 0})
      out.put(char(c >> s));
  out.close();
  if (!out)
    throw std::runtime_error("snapshot write failed");
}
void check() {
  Engine a(320), b(320, false);
  Camera c;
  for (int i = 0; i < 144; i++) {
    if (i % 6 == 0)
      c = {1.82f * sinf(i), .55f + float(i * 7 % 95), i * .317f,
           .35f * cosf(i)};
    a.render(c, i * .15f);
    b.render(c, i * .15f, true);
    if (a.frame != b.frame || a.depth != b.depth)
      throw std::runtime_error("cache mismatch at " + std::to_string(i));
  }
  if (a.rebuilds != 24)
    throw std::runtime_error("invalid reuse count");
  c = {};
  c.move(100, 100);
  if (c.x != 1.82f || c.z != 95.45f)
    throw std::runtime_error("bounds");
  a.render({}, 0);
  auto first = a.frame;
  a.render({}, 1);
  if (first == a.frame)
    throw std::runtime_error("frozen crowd");
  std::cout << "144 frames matched full redraw\n";
}
void bench(Engine &e, bool walk, bool force) {
  std::vector<double> ms;
  uint64_t hash = 0;
  for (int i = -30; i < 301; i++) {
    float t = (i + 30) / 30.f;
    auto c = walk ? tour(t) : Camera{};
    auto start = Clock::now();
    e.render(c, t, force);
    auto stop = Clock::now();
    if (i < 0)
      continue;
    ms.push_back(
        std::chrono::duration<double, std::milli>(stop - start).count());
    for (auto v : e.frame)
      hash = hash * 31 + v;
  }
  std::sort(ms.begin(), ms.end());
  std::cout << (walk ? "tour" : "fixed") << "," << (force ? "full" : "reuse")
            << "," << e.w << "," << e.h << "," << ms[150] << "," << ms[285]
            << "," << ms[297] << "," << e.bytes() << "," << hash << "\n";
}
#ifdef ASTRA_DISPLAY
void play(Engine &e, bool smoke, bool fullscreen) {
  SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
  if (SDL_Init(SDL_INIT_VIDEO))
    throw std::runtime_error(SDL_GetError());
  auto win =
      SDL_CreateWindow("DRE Astra | Lantern Lane", SDL_WINDOWPOS_CENTERED,
                       SDL_WINDOWPOS_CENTERED, 960, 540,
                       fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
  if (!win)
    throw std::runtime_error(SDL_GetError());
  auto src = SDL_CreateRGBSurfaceWithFormatFrom(
      e.frame.data(), e.w, e.h, 32, e.w * 4, SDL_PIXELFORMAT_ARGB8888);
  if (!src)
    throw std::runtime_error(SDL_GetError());
  SDL_SetRelativeMouseMode(SDL_TRUE);
  Camera c;
  bool running = true, autoWalk = false, force = false, paused = false;
  auto last = Clock::now(), report = last;
  float time = 0, travel = 0;
  int frames = 0;
  while (running) {
    auto start = Clock::now();
    float dt =
        std::min(.08f, std::chrono::duration<float>(start - last).count());
    last = start;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_QUIT)
        running = false;
      if (ev.type == SDL_KEYDOWN && !ev.key.repeat)
        switch (ev.key.keysym.sym) {
        case SDLK_ESCAPE:
          running = false;
          break;
        case SDLK_TAB:
          autoWalk = !autoWalk;
          break;
        case SDLK_SPACE:
          paused = !paused;
          break;
        case SDLK_f:
          force = !force;
          break;
        case SDLK_r:
          c = {};
          autoWalk = false;
          break;
        case SDLK_F12:
          snapshot(e);
          break;
        }
      if (ev.type == SDL_MOUSEMOTION && !autoWalk) {
        c.yaw += ev.motion.xrel * .0025f;
        c.lift = std::clamp(c.lift - ev.motion.yrel * .002f, -.4f, .8f);
      }
    }
    if (!paused)
      time += dt;
    auto key = SDL_GetKeyboardState(nullptr);
    if (autoWalk) {
      travel += dt;
      c = tour(travel);
    } else {
      c.yaw += dt * 1.8f * (key[SDL_SCANCODE_RIGHT] - key[SDL_SCANCODE_LEFT]);
      float speed = dt * (key[SDL_SCANCODE_LSHIFT] ? 4 : 2);
      c.move(speed * (key[SDL_SCANCODE_W] - key[SDL_SCANCODE_S]),
             speed * (key[SDL_SCANCODE_D] - key[SDL_SCANCODE_A]));
    }
    e.render(c, time, force);
    auto dst = SDL_GetWindowSurface(win);
    if (!dst || SDL_BlitScaled(src, nullptr, dst, nullptr) ||
        SDL_UpdateWindowSurface(win))
      throw std::runtime_error(SDL_GetError());
    if (smoke)
      break;
    frames++;
    float elapsed = std::chrono::duration<float>(Clock::now() - report).count();
    if (elapsed >= 1) {
      std::string title = "DRE Astra | Lantern Lane | " +
                          std::to_string(int(frames / elapsed + .5f)) +
                          " fps | " + (force ? "full" : "reuse");
      SDL_SetWindowTitle(win, title.c_str());
      report = Clock::now();
      frames = 0;
    }
    int wait = int(1000. / 60 - std::chrono::duration<double, std::milli>(
                                    Clock::now() - start)
                                    .count());
    if (wait > 0)
      SDL_Delay(wait);
  }
  SDL_FreeSurface(src);
  SDL_DestroyWindow(win);
  SDL_Quit();
}
#endif
int main(int argc, char **argv) try {
  int width = 480;
  std::string mode;
  bool fullscreen = false, columns = true;
  for (int i = 1; i < argc; i++) {
    std::string s = argv[i];
    if (s == "--low")
      width = 320;
    else if (s == "--high")
      width = 640;
    else if (s == "--rows")
      columns = false;
    else if (s == "--native")
      width = 1366;
    else if (s == "--fullscreen")
      fullscreen = true;
    else if (s == "--test" || s == "--bench" || s == "--snapshot" ||
             s == "--smoke")
      mode = s;
    else
      throw std::runtime_error("unknown option " + s);
  }
  if (mode == "--test") {
    check();
    return 0;
  }
  Engine e(width, columns);
  if (mode == "--bench") {
    std::cout << "camera,path,width,height,median_ms,p95_ms,p99_ms,heap_bytes,"
                 "checksum\n";
    for (bool walk : {false, true})
      for (bool force : {true, false})
        bench(e, walk, force);
  } else if (mode == "--snapshot") {
    e.render({}, 0);
    snapshot(e);
  } else {
#ifdef ASTRA_DISPLAY
    play(e, mode == "--smoke", fullscreen);
#else
    (void)fullscreen;
    throw std::runtime_error(
        "Headless build. Use --bench, --snapshot or --test");
#endif
  }
  return 0;
} catch (const std::exception &ex) {
  std::cerr << ex.what() << "\n";
  return 1;
}
