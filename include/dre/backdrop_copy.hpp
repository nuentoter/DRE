#pragma once

#include <cstddef>
#include <cstdint>

namespace dre {

struct BackdropSource {
    const std::uint32_t* color;
    const float* depth;
    const std::uint32_t* order;
};
struct BackdropDestination {
    std::uint32_t* color;
    float* depth;
    std::uint32_t* order;
};

// Disjoint tightly packed planes. The supplied rectangle must fit each plane.
void restore_rows(BackdropSource source, BackdropDestination destination, std::size_t stride,
                  unsigned left, unsigned top, unsigned width, unsigned height);
void restore_fused(BackdropSource source, BackdropDestination destination, std::size_t stride,
                   unsigned left, unsigned top, unsigned width, unsigned height);

} // namespace dre
