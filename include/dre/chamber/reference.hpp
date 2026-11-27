#pragma once

#include "dre/chamber/scene.hpp"

#include <span>
#include <string_view>

namespace dre::chamber {

enum class Diagnostic {
    shaded, depth, wireframe,
    computational_activity, persistent_reuse, invalidated_regions, visual_error
};
inline constexpr std::string_view reference_name = "CPU Reference";
inline constexpr unsigned max_dimension = 4096;

struct Work {
    std::uint64_t faces_submitted{}, faces_culled{}, triangles_rasterized{};
    std::uint64_t samples_tested{}, samples_covered{}, depth_writes{};
};

struct PixelRegion {
    unsigned left = 0, top = 0, right = 0, bottom = 0;
    std::size_t pixels() const { return std::size_t(right-left)*(bottom-top); }
};

struct RasterProfile {
    std::uint64_t clear_ns{}, geometry_ns{}, raster_ns{}, diagnostic_ns{};
};

class Reference {
    unsigned width_, height_;
    std::vector<std::uint32_t> pixels_;
    std::vector<float> depth_;
    Diagnostic last_view_ = Diagnostic::visual_error;

public:
    Reference(unsigned width, unsigned height);
    Work render(const Scene& scene, const State& state, Diagnostic mode = Diagnostic::shaded,
                RasterProfile* profile = nullptr);
    // The caller must include every changed color or depth sample in the region.
    Work render_region(const Scene& scene, const State& state, PixelRegion region,
                       Diagnostic mode = Diagnostic::shaded, RasterProfile* profile = nullptr);
    std::span<const std::uint32_t> pixels() const { return pixels_; }
    std::span<const float> inverse_depth() const { return depth_; }
    unsigned width() const { return width_; }
    unsigned height() const { return height_; }
    std::size_t payload_bytes() const;
};

std::uint64_t image_checksum(std::span<const std::uint32_t> pixels);

} // namespace dre::chamber
