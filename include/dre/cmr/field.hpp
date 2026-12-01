#pragma once

#include "dre/chamber/scene.hpp"

#include <array>
#include <optional>


namespace dre::cmr {

using chamber::Vec3;
using chamber::Color;

enum class Shape { sphere, box };
enum class ContactMode { residual, slope, refine };
enum class Reduction { fixed, spatial, time, average, truncated, coupled };

struct Primitive {
    Vec3 center{}, half{1,1,1};
    Vec3 direction{1,.25,.5};
    Color color{115,196,214};
    Shape shape = Shape::sphere;
    double harmonics = 1;
    double yaw = 0;
    bool spins = false;
    bool operator==(const Primitive&) const = default;
};

struct FieldSettings {
    Reduction reduction = Reduction::coupled;
    unsigned count = 4, frequency = 1;
    double amplitude = .16, spatial = 3, coupling = .65, radius = 1, deformation = 0;
    Vec3 axis{.25,-.4,1};
    bool harmonics = true, metric = true;
    bool operator==(const FieldSettings&) const = default;
};

struct Harmonic { double cosine{}, sine{}; };
struct Field {
    Primitive primitive;
    Vec3 inverse_scale, wave;
    Vec3 lower, upper;
    double lipschitz, harmonic_derivative, yaw_sine, yaw_cosine;
    double amplitude;
    double folded_contribution = 0;
    bool phase_folded = false;
    unsigned count, frequency;
};

// Shared normalized Fourier series on the compact phase circle.
class PhaseTable {
    static constexpr unsigned cells=1024;
    std::array<double,cells+1> values_{};
    unsigned harmonics_;
public:
    explicit PhaseTable(unsigned harmonics);
    unsigned harmonics() const { return harmonics_; }
    double error_bound() const;
    std::optional<double> lookup(double phase) const;
};

struct Sample {
    double value{}, contribution{}, phase{};
    Vec3 gradient{};
};

struct Ray { Vec3 origin, direction; }; // Direction has unit length.
struct Trace {
    double distance{}, residual{};
    unsigned evaluations{}, phase_steps{};
    bool hit{}, exhausted{}, retried{}, contact_fallback{};
};

// Prepare against the same field used by intersect. The renderer reuses this
// value for all rays in a frame, including fractional harmonic LOD.
struct TraceDetail {
    double count, harmonic_derivative;
};
TraceDetail trace_detail(const Field& field, double count, bool active_bound);
double wrap_phase(double angle);
double metric_length_squared(const FieldSettings& settings, Vec3 displacement, double phase_step);
void validate(const FieldSettings& settings);
Field compile(const Primitive& primitive, const FieldSettings& settings);
Sample evaluate(const Field& field, Vec3 point, double phase, double count,
                bool gradient = false, bool compiled = true);
bool interval(const Ray& ray, Vec3 lower, Vec3 upper, double& first, double& last);
Trace intersect(const Field& field, const Ray& ray, double first, double last,
                double phase, double count, unsigned iterations, double epsilon, bool compiled = true,
                bool local_trace = false);
Trace intersect(const Field& field, const Ray& ray, double first, double last,
                double phase, TraceDetail detail, unsigned iterations, double epsilon,
                bool compiled, bool local_trace, bool retry = false, ContactMode contact = ContactMode::residual,
                const PhaseTable* phase_table = nullptr);

} // namespace dre::cmr
