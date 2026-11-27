#pragma once

#include "dre/chamber/scene.hpp"

#include <span>
#include <memory>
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

enum class ProjectionUse { skipped, built, reused, bypassed, deferred };

enum class ProjectionPolicy { linear, indexed, adaptive };
struct ProjectionMetrics {
    std::uint64_t index_build_ns{}, lookup_ns{};
    std::size_t submitted_static{};
};

class ProjectionCache {
    struct Storage;
    std::unique_ptr<Storage> storage;
    ProjectionMetrics metrics_{};
    ProjectionUse last_use_ = ProjectionUse::skipped;
    friend class Reference;
public:
    explicit ProjectionCache(std::size_t max_triangles = 32768,
                             ProjectionPolicy policy = ProjectionPolicy::linear);
    ~ProjectionCache();
    void invalidate();
    ProjectionUse last_use() const { return last_use_; }
    ProjectionMetrics metrics() const { return metrics_; }
    std::size_t index_bytes() const;
    std::size_t payload_bytes() const;
    std::size_t triangles() const;
};

struct BackdropMetrics {
    std::uint64_t build_ns{}, restore_ns{}, animated_ns{};
    std::size_t restored_pixels{}, tile_hits{}, tile_misses{}, evictions{};
};

class StaticBackdrop {
    struct Storage;
    std::unique_ptr<Storage> storage;
    ProjectionUse last_use_ = ProjectionUse::skipped;
    BackdropMetrics metrics_{};
    friend class Reference;
public:
    explicit StaticBackdrop(unsigned tile_capacity = 0);
    ~StaticBackdrop();
    void invalidate();
    ProjectionUse last_use() const { return last_use_; }
    BackdropMetrics metrics() const { return metrics_; }
    std::size_t payload_bytes() const;
};

class Reference {
    unsigned width_, height_;
    std::vector<std::uint32_t> pixels_;
    std::vector<float> depth_;
    Diagnostic last_view_ = Diagnostic::visual_error;
    Work draw_region(const Scene& scene, const State& state, PixelRegion region, Diagnostic mode,
                     RasterProfile* profile, ProjectionCache* cache, std::uint64_t revision);

public:
    Reference(unsigned width, unsigned height);
    Work render(const Scene& scene, const State& state, Diagnostic mode = Diagnostic::shaded,
                RasterProfile* profile = nullptr);
    // The caller must include every changed color or depth sample in the region.
    Work render_region(const Scene& scene, const State& state, PixelRegion region,
                       Diagnostic mode = Diagnostic::shaded, RasterProfile* profile = nullptr);
    // Change scene_revision when projection or lighting inputs in the existing scene are edited.
    Work render_cached_region(const Scene& scene, const State& state, PixelRegion region,
                              Diagnostic mode, ProjectionCache& cache, std::uint64_t scene_revision = 0);
    Work render_backdrop_region(const Scene& scene, const State& state, PixelRegion region,
                                Diagnostic mode, StaticBackdrop& backdrop, std::uint64_t scene_revision = 0);
    std::span<const std::uint32_t> pixels() const { return pixels_; }
    std::span<const float> inverse_depth() const { return depth_; }
    unsigned width() const { return width_; }
    unsigned height() const { return height_; }
    std::size_t payload_bytes() const;
};

std::uint64_t image_checksum(std::span<const std::uint32_t> pixels);

} // namespace dre::chamber
