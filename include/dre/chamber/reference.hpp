#pragma once

#include "dre/chamber/scene.hpp"

#include <span>
#include <memory>
#include <string_view>

namespace dre::chamber {

enum class Diagnostic {
    shaded, depth, wireframe, contours, silhouettes, work,
    computational_activity, persistent_reuse, invalidated_regions, visual_error
};
inline constexpr std::string_view reference_name = "CPU Reference";
inline constexpr unsigned max_dimension = 4096;

struct Work {
    std::uint64_t faces_submitted{}, faces_culled{}, triangles_rasterized{};
    std::uint64_t samples_tested{}, samples_covered{}, depth_writes{};
    std::uint64_t samples_occluded{};
    std::uint64_t shared_material_blocks{};
    std::uint64_t box_depth_queries{}, box_depth_samples{}, boxes_occluded{};
    std::uint64_t surface_depth_queries{}, surface_depth_samples{}, surfaces_occluded{};
};

struct PixelRegion {
    unsigned left = 0, top = 0, right = 0, bottom = 0;
    std::size_t pixels() const { return std::size_t(right-left)*(bottom-top); }
};

struct RasterProfile {
    std::uint64_t clear_ns{}, geometry_ns{}, raster_ns{}, diagnostic_ns{};
    std::uint64_t material_ns{}; // Deferred material resolve, included in raster_ns.
    std::uint64_t row_setup_ns{}, row_draw_ns{}; // Included in raster_ns when row profiling is built.
    std::uint64_t raster_rows{}; // Includes rows with empty spans.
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

enum class BackdropPolicy { per_tile, shared, shared_bypass, full_frame };

struct BackdropMetrics {
    std::uint64_t build_ns{}, restore_ns{}, animated_ns{};
    std::size_t restored_pixels{}, tile_hits{}, tile_misses{}, evictions{};
    std::size_t requested_tiles{}, capacity_bypasses{}, static_passes{}, static_faces{};
    std::size_t scratch_bytes{};
};

class StaticBackdrop {
    struct Storage;
    std::unique_ptr<Storage> storage;
    ProjectionUse last_use_ = ProjectionUse::skipped;
    BackdropMetrics metrics_{};
    friend class Reference;
public:
    explicit StaticBackdrop(unsigned tile_capacity = 0, BackdropPolicy policy = BackdropPolicy::per_tile);
    ~StaticBackdrop();
    void invalidate();
    ProjectionUse last_use() const { return last_use_; }
    BackdropMetrics metrics() const { return metrics_; }
    std::size_t payload_bytes() const;
};

enum class OcclusionPolicy { none, row_blocks, box_depth, cell_depth };

enum class ShadingRate { full, adaptive, coarse };
enum class TextureMode { authored, stone, flat };
enum class ShineMode { off, scalar, lookup, ggx_mul, reflection, satin, banded, count };

struct ShadingOptions {
    ShadingRate rate = ShadingRate::full;
    TextureMode texture = TextureMode::authored;
    ShineMode shine = ShineMode::off;
    bool operator==(const ShadingOptions&) const = default;
};

// Block rates only alter textured fragments. Preserve the requested UI
// preference while dispatching flat materials through the full-rate pipeline.
constexpr ShadingOptions effective_shading(ShadingOptions shading) {
    if (shading.texture==TextureMode::flat) shading.rate=ShadingRate::full;
    return shading;
}

struct BackdropSuffix {
    std::size_t first = SIZE_MAX;
    std::uint64_t full_revision = 0;
};

class Reference {
    unsigned width_, height_;
    std::vector<std::uint32_t> pixels_;
    std::vector<float> depth_;
    std::vector<float> occlusion_;
    std::vector<std::uint32_t> shading_owners_;
    struct Layer {
        std::vector<std::uint32_t> pixels;
        std::vector<float> depth;
    };
    std::array<Layer,2> layers_;
    struct LayerWorker;
    std::array<std::unique_ptr<LayerWorker>,2> layer_workers_;
    struct SurfaceLighting {
        const Scene* scene = nullptr;
        const Surface* source = nullptr;
        std::uint64_t revision = 0;
        Light moving;
        std::vector<std::uint32_t> colors;
    } layer_lighting_;
    OcclusionPolicy occlusion_policy_;
    bool start_layer_workers();
    std::span<const std::uint32_t> prepare_surface_lighting(const Scene&, const State&, std::uint64_t);
    Diagnostic last_view_ = Diagnostic::visual_error;
    Work draw_region(const Scene& scene, const State& state, PixelRegion region, Diagnostic mode,
                     RasterProfile* profile, ProjectionCache* cache, std::uint64_t revision,
                     ShadingOptions shading = {});

public:
    Reference(unsigned width, unsigned height, OcclusionPolicy occlusion = OcclusionPolicy::none);
    ~Reference();
    Reference(unsigned width, unsigned height, bool row_occlusion)
        : Reference(width,height,row_occlusion ? OcclusionPolicy::row_blocks : OcclusionPolicy::none) {}
    Work render(const Scene& scene, const State& state, Diagnostic mode = Diagnostic::shaded,
                RasterProfile* profile = nullptr);
    // Advance revision when editing geometry or lighting in the same scene.
    Work render_layered(const Scene& scene, const State& state, Diagnostic mode,
                        ShadingOptions shading = {}, std::uint64_t revision = 0);
    // Full-rate rendering in disjoint row bands, preserving per-pixel submission order.
    Work render_banded(const Scene& scene, const State& state, Diagnostic mode,
                        ShadingOptions shading = {}, std::uint64_t revision = 0);
    Work render_experimental(const Scene& scene, const State& state, Diagnostic mode, ShadingOptions shading);
    // The caller must include every changed color or depth sample in the region.
    Work render_region(const Scene& scene, const State& state, PixelRegion region,
                       Diagnostic mode = Diagnostic::shaded, RasterProfile* profile = nullptr);
    // Change scene_revision when projection or lighting inputs in the existing scene are edited.
    Work render_cached_region(const Scene& scene, const State& state, PixelRegion region,
                              Diagnostic mode, ProjectionCache& cache, std::uint64_t scene_revision = 0);
    // A surface suffix is replayed after restoring the static prefix.
    // Advance suffix.full_revision on any scene edit, and scene_revision on prefix edits.
    Work render_backdrop_region(const Scene& scene, const State& state, PixelRegion region,
                                Diagnostic mode, StaticBackdrop& backdrop, std::uint64_t scene_revision = 0,
                                ShadingOptions shading = {}, std::size_t transient_boxes_begin = SIZE_MAX,
                                bool layered_fallback = false, BackdropSuffix suffix = {});
    std::span<const std::uint32_t> pixels() const { return pixels_; }
    std::span<const float> inverse_depth() const { return depth_; }
    unsigned width() const { return width_; }
    unsigned height() const { return height_; }
    std::size_t payload_bytes() const;
};

std::uint64_t image_checksum(std::span<const std::uint32_t> pixels);

} // namespace dre::chamber
