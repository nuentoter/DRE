#include "dre/backdrop_copy.hpp"

#include <algorithm>

namespace dre {

void restore_rows(BackdropSource src, BackdropDestination dst, std::size_t stride,
                  unsigned left, unsigned top, unsigned width, unsigned height) {
    auto offset = std::size_t(top)*stride+left;
    for (unsigned row = 0; row < height; ++row, offset += stride) {
        std::copy_n(src.color+offset,width,dst.color+offset);
        std::copy_n(src.depth+offset,width,dst.depth+offset);
        std::copy_n(src.order+offset,width,dst.order+offset);
    }
}

void restore_fused(BackdropSource src, BackdropDestination dst, std::size_t stride,
                   unsigned left, unsigned top, unsigned width, unsigned height) {
    auto offset = std::size_t(top)*stride+left;
    for (unsigned row = 0; row < height; ++row, offset += stride) {
        for (auto i = offset; i < offset+width; ++i) {
            dst.color[i] = src.color[i];
            dst.depth[i] = src.depth[i];
            dst.order[i] = src.order[i];
        }
    }
}

} // namespace dre
