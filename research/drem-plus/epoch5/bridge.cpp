#include "dre/core.hpp"
#include <algorithm>
void bridge(std::vector<uint32_t> &out) {
  dre::Framebuffer fb(256, (out.size() + 255) / 256);
  auto pixels = fb.pixels();
  std::copy(out.begin(), out.end(), pixels.begin());
  std::fill(out.begin(), out.end(), 0);
  std::copy_n(pixels.begin(), out.size(), out.begin());
}
