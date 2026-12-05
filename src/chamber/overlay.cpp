#include "overlay.hpp"

#include "bitmap_font.hpp"
#include <stdexcept>

namespace dre::chamber {

void label(SDL_Surface& dst, int x, int y, std::string_view text, Uint32 color, int scale) {
    for (const char c : text) {
        if (x >= dst.w) break;
        for (const auto& glyph : font) {
            if (glyph.letter != c) continue;
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (!(glyph.rows[row] & (16 >> col))) continue;
                    SDL_Rect point{x+col*scale,y+row*scale,scale,scale};
                    if (SDL_FillRect(&dst,&point,color) != 0) throw std::runtime_error(SDL_GetError());
                }
            }
            break;
        }
        x += 6*scale;
    }
}
} // namespace dre::chamber
