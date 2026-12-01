#pragma once

#include "dre/cmr/field.hpp"

#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace dre::cmr {

enum class View { shaded, base, phase, harmonic, normals, materials, metric, coupling,
                  lod, cache, iterations, residual, bounds, count };
struct Settings {
    FieldSettings field;
    double phase = 0, speed = .8, epsilon = .002, geodesic_step = .25, budget_ms = 0;
    unsigned scene = 0, threads = 2, iterations = 64, repetitions = 12, geodesic_steps = 96;
    View view = View::shaded;
    bool shared_sample = true, local_trace = false, fold_phase = true, active_bound = false, finer_lod = false, grazing_retry = false, refine_contacts = false, phase_table = false;
    bool animation = false, compiled = true, cache = true, lod = false,
         analytic = true, material = true, shadows = false, geodesic = false;
    bool operator==(const Settings&) const = default;
};
void validate(const Settings& settings);

struct SceneInfo { std::string_view id, name; };
std::span<const SceneInfo> scenes();
std::vector<Primitive> make_scene(unsigned scene,unsigned repetitions);

struct Stats {
    std::uint64_t rays{}, field_evaluations{}, max_evaluations{}, hits{}, exhausted{}, geodesic_segments{};
    std::uint64_t retries{}, recovered_queries{}, contact_fallbacks{}, phase_steps{};
    unsigned harmonics{}, max_lod{};
    std::size_t scene_bytes{}, cache_bytes{};
    bool cache_hit{};
    double compile_ms{}, render_ms{}, max_residual{}, curve_worker_ms{};
};

class Renderer {
    struct Node { Vec3 lower, upper; std::size_t left, right; };
    struct Key {
        FieldSettings field;
        unsigned scene, repetitions;
        bool operator==(const Key&) const = default;
    };
    std::optional<Key> key_;
    std::vector<Primitive> primitives_;
    std::vector<Field> fields_;
    std::vector<Node> tree_;
    std::vector<TraceDetail> detail_;
    std::unique_ptr<PhaseTable> phase_table_;
    double budget_scale_ = 1, prior_ms_ = 0;
    std::size_t build_node(std::size_t first,std::size_t last);

public:
    Stats render(std::span<std::uint32_t> pixels,unsigned width,unsigned height,
                 const chamber::Camera& camera,const Settings& settings,double seconds,
                 std::span<float> inverse_depth = {});
    void invalidate() { key_.reset(); }
};
chamber::Camera camera(unsigned scene);

} // namespace dre::cmr
