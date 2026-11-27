#include "microscope.hpp"
#include "dre/backdrop_copy.hpp"

#include <algorithm>
#include <bit>

namespace dre::research {
namespace {

struct Planes {
    std::vector<std::uint32_t> color, order;
    std::vector<float> depth;
    explicit Planes(std::size_t pixels) : color(pixels), order(pixels), depth(pixels) {}
    BackdropSource source() const { return {color.data(),depth.data(),order.data()}; }
    BackdropDestination destination() { return {color.data(),depth.data(),order.data()}; }
    bool operator==(const Planes&) const = default;
    std::size_t bytes() const {
        return (color.capacity()+order.capacity())*sizeof(color[0])+depth.capacity()*sizeof(depth[0]);
    }
};

void one_case(Microscope& microscope, unsigned stride, unsigned height, unsigned width, unsigned rows) {
    const auto start = Clock::now();
    const auto count = std::size_t(stride)*height;
    Planes src(count), a(count), b(count);
    Random random(microscope.options.seed);
    for (std::size_t i = 0; i < count; ++i) {
        src.color[i] = random.next();
        src.order[i] = random.next();
        src.depth[i] = float(random.next() & 0xffffu)/65536;
    }
    const unsigned left = (stride-width)/2, top = (height-rows)/2;
    const auto scenario = std::to_string(width)+"x"+std::to_string(rows)+"_stride_"+std::to_string(stride);
    microscope.pair({"MEM-001",scenario,"three_row_copies","fused_loop",std::size_t(width)*rows,
                     src.bytes()+a.bytes(),src.bytes()+b.bytes(),start},
        [&](unsigned) { restore_rows(src.source(),a.destination(),stride,left,top,width,rows); },
        [&](unsigned) { restore_fused(src.source(),b.destination(),stride,left,top,width,rows); },
        [&] {
            if (a != b) throw std::runtime_error("plane restore candidates differ");
            std::uint64_t digest = 14695981039346656037ull;
            for (unsigned y = top; y < top+rows; ++y) {
                for (unsigned x = left; x < left+width; ++x) {
                    const auto i = std::size_t(y)*stride+x;
                    if (src.color[i] != a.color[i] || src.order[i] != a.order[i] ||
                        std::bit_cast<std::uint32_t>(src.depth[i]) != std::bit_cast<std::uint32_t>(a.depth[i]))
                        throw std::runtime_error("plane restore corrupted source values");
                    digest = hash_word(digest,a.color[i]);
                    digest = hash_word(digest,a.order[i]);
                    digest = hash_word(digest,std::bit_cast<std::uint32_t>(a.depth[i]));
                }
            }
            return Validation{digest,digest};
        });
}
}

void run_backdrop_copy(Microscope& microscope) {
    constexpr unsigned stride = 1366, height = 768;
    if (microscope.options.size) {
        const auto size = static_cast<unsigned>(microscope.options.size);
        one_case(microscope,stride,height,size,std::min(size,height));
    } else {
        one_case(microscope,stride,height,16,16);
        one_case(microscope,stride,height,128,96);
        one_case(microscope,stride,height,512,384);
        one_case(microscope,stride,height,stride,height);
    }
}
} // namespace dre::research
