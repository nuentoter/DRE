#include "dre/experiment.hpp"
#include <SDL.h>
#include <string_view>
using namespace dre::experiment;
int main(int argc, char **argv) {
    const bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke";
    if (argc != 1 && !smoke)
        return 1;
    SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
    if (SDL_Init(SDL_INIT_VIDEO))
        return 1;
    auto *w = SDL_CreateWindow("DRE Math Lab | P/E select | Space animate | R reuse",
                               SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 480, 0);
    if (!w) {
        SDL_Quit();
        return 1;
    }
    Scene s;
    s.rebuild(0);
    Renderer r(320, 240);
    Engine e = Engine::Pythagorean;
    bool run = true, animate = false, reuse = true;
    unsigned phase = 0;
    while (run) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT)
                run = false;
            if (ev.type == SDL_KEYDOWN)
                switch (ev.key.keysym.sym) {
                case SDLK_ESCAPE:
                    run = false;
                    break;
                case SDLK_p:
                    e = Engine::Pythagorean;
                    break;
                case SDLK_e:
                    e = Engine::Euclidean;
                    break;
                case SDLK_SPACE:
                    animate = !animate;
                    break;
                case SDLK_r:
                    reuse = !reuse;
                    break;
                }
        }
        if (!run)
            break;
        if (animate)
            s.rebuild(++phase);
        auto &f = r.render(s, e, 0, reuse);
        auto *src =
            SDL_CreateRGBSurfaceWithFormatFrom(const_cast<std::uint32_t *>(f.pixels.data()), f.w,
                                               f.h, 32, f.w * 4, SDL_PIXELFORMAT_ARGB8888);
        auto *dst = SDL_GetWindowSurface(w);
        if (!src || !dst || SDL_BlitScaled(src, nullptr, dst, nullptr) ||
            SDL_UpdateWindowSurface(w)) {
            if (src)
                SDL_FreeSurface(src);
            SDL_DestroyWindow(w);
            SDL_Quit();
            return 1;
        }
        SDL_FreeSurface(src);
        if (smoke)
            break;
        SDL_Delay(16);
    }
    SDL_DestroyWindow(w);
    SDL_Quit();
}
