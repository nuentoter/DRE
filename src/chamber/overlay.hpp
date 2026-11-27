#pragma once

#include <SDL.h>
#include <string_view>

namespace dre::chamber {
void label(SDL_Surface& dst, int x, int y, std::string_view text, Uint32 color, int scale = 1);
}
