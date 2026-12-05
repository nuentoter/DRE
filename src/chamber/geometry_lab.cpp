#include "geometry_lab.hpp"
#include "view_geometry.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <stdexcept>

namespace dre::chamber {
namespace {
constexpr double near = .04, far = 32;
constexpr unsigned march_limit = 72;
constexpr double hit_tolerance = .0015;
constexpr double grazing_cosine = .20;
constexpr double exit_probe = .012;
constexpr Vec3 reef_center{0,0,8.7};
constexpr double reef_radius = 3.8;

struct Orb { Vec3 center; double radius; Vec3 color; };
constexpr Orb orbs[]{
    {{0,0,8},.88,{.15,.92,.82}}, {{-1.42,.52,7.65},.75,{.95,.28,.59}},
    {{1.44,.46,8.1},.95,{.22,.55,1}}, {{-.72,-1.03,7.35},.51,{.97,.57,.22}},
    {{.76,-.87,7.2},.43,{.58,.32,1}}, {{-.1,1.49,9.0},.59,{.88,.78,.36}},
    {{-2.54,-.66,9.1},.57,{.32,.58,1}}, {{2.51,-.78,10},.72,{.92,.4,.32}},
    {{-.78,-1.76,10.2},.67,{.53,.88,.38}}, {{1.72,1.61,10.5},.51,{.67,.36,.88}},
};

struct Interval {
    double begin{}, end{};
    bool valid() const { return end > begin; }
};

Interval sphere_interval(Vec3 offset, Vec3 direction, double radius) {
    const double along = -dot(offset,direction);
    const double discriminant = along*along-dot(offset,offset)+radius*radius;
    if (discriminant < 0) return {};
    const double chord = std::sqrt(discriminant);
    return {std::max(near,along-chord),std::min(far,along+chord)};
}

Vec3 unit(Vec3 v) {
    const double squared = dot(v,v);
    return squared > 1e-20 ? v*(1/std::sqrt(squared)) : Vec3{0,0,1};
}

std::uint32_t rgb(Vec3 color) {
    const auto channel = [](double value) {
        return static_cast<std::uint32_t>(255*std::clamp(value,0.,1.));
    };
    return 0xff000000u | channel(color.x)<<16 | channel(color.y)<<8 | channel(color.z);
}

struct Sample {
    double t = far;
    Vec3 normal{}, color{};
    unsigned queries{};
    double opacity{};
    unsigned pruned{};
    bool fallback{};
};

constexpr CellSite vault_sites[]{
    {{0,.04,8.1},{.12,.62,.93},.54}, {{-1.92,.65,6.0},{.92,.27,.57},1.37},
    {{1.79,1.10,6.5},{1,.62,.23},1.24}, {{-.89,-1.27,5.9},{.19,.92,.76},1.66},
    {{1.05,-1.4,7.1},{.58,.31,.98},1.12}, {{-.22,1.78,7.32},{.98,.87,.43},1.53},
    {{-2.65,-.42,8.19},{.32,.49,1},1.70}, {{2.49,-.6,8.99},{.96,.31,.19},1.39},
    {{-.83,-2.19,9.02},{.55,.85,.23},1.28}, {{1.41,1.85,10.14},{.75,.36,.96},1.41},
    {{-.24,.23,5.41},{.19,.83,.97},2.10}, {{.36,.2,10.3},{.86,.61,.25},1.07},
};

Sample cell_vault(Vec3 origin, Vec3 ray, CellTraversal traversal) {
    Sample sample;
    const auto bounds = sphere_interval(origin-Vec3{0,0,8.2},ray,4.15);
    if (!bounds.valid()) return sample;
    const auto contact = trace_cells(vault_sites,origin,ray,bounds.begin,bounds.end,traversal);
    sample.queries = contact.queries;
    sample.pruned = contact.rejected;
    if (!contact.hit) return sample;
    const auto point = origin+ray*contact.distance;
    const auto& first = vault_sites[contact.owner];
    const auto& second = vault_sites[contact.neighbor];
    sample.normal = unit((point-second.center)*second.inverse_weight_squared-
                         (point-first.center)*first.inverse_weight_squared);
    if (dot(sample.normal,ray) > 0) sample.normal = sample.normal*(-1);
    const double boundary_score = cell_score(first,point);
    double gap = far;
    for (unsigned i = 0; i < std::size(vault_sites); ++i) {
        if (i == contact.owner || i == contact.neighbor) continue;
        gap = std::min(gap,cell_score(vault_sites[i],point)-boundary_score);
        ++sample.queries;
    }
    const double seam = 1/(1+6*std::max(0.,gap));
    sample.color = first.color*.30+second.color*.70+Vec3{.53,.62,.71}*(seam*seam);
    sample.t = contact.distance;
    sample.opacity = 1;
    return sample;
}

Sample spheres(Vec3 origin, Vec3 ray, bool volume) {
    Sample result;
    Vec3 weighted{};
    double total = 0;
    for (const auto& orb : orbs) {
        const double radius = orb.radius*(volume ? 1.85 : 1);
        const Vec3 offset = origin-orb.center;
        const auto chord = sphere_interval(offset,ray,radius);
        ++result.queries;
        if (!chord.valid()) continue;
        const double middle = -dot(offset,ray);
        if (volume) {
            // Integrate the compact density (1 - |p|²/r²)^2 over the clipped chord.
            const double base = std::max(0.,1-dot(offset+ray*middle,offset+ray*middle)/(radius*radius));
            const auto integral = [base,radius](double t) {
                const double u = t/radius, u2 = u*u;
                return radius*u*(base*base+u2*(-2*base/3+u2/5));
            };
            const double weight = std::max(0.,integral(chord.end-middle)-integral(chord.begin-middle));
            weighted = weighted+orb.color*weight;
            total += weight;
        }
        const auto entry = offset+ray*near;
        const double surface = !volume && dot(entry,entry) < radius*radius ? chord.end : chord.begin;
        if (surface < result.t) {
            result.t = surface;
            result.normal = unit(offset+ray*surface);
            result.color = orb.color;
        }
    }
    if (volume && total > 1e-8) {
        result.opacity = 1-std::exp(-2.2*total);
        result.color = weighted*(1/total);
    } else if (!volume && result.t < far) {
        result.opacity = 1;
    }
    return result;
}

struct Reef { Vec3 center, axis, color; double ring, tube; };
constexpr Reef reefs[]{
    {{-.83,.17,8},{0,0,1},{.86,.30,.76},1.38,.27},
    {{.65,.08,8.45},{.8,0,.6},{.19,.88,.79},1.42,.31},
    {{0,-.45,7.65},{0,.8,.6},{.96,.59,.20},1.46,.19},
    {{0,.12,9.78},{.6,.8,0},{.29,.51,1},2.18,.22},
};

template<bool annular, bool banded>
struct ReefIntervals {
    std::array<Interval,std::size(reefs)*(banded ? 6 : annular ? 2 : 1)> ranges{};
    std::size_t size{};
};

template<bool outer = false>
Interval cylinder_interval(Vec3 offset, Vec3 ray, Vec3 axis, double radius, Interval range) {
    const auto radial_ray = ray-axis*dot(ray,axis);
    const auto start = offset+ray*range.begin;
    const auto radial_start = start-axis*dot(start,axis);
    const double speed2 = dot(radial_ray,radial_ray);
    if (speed2 <= 1e-20) {
        if constexpr (outer) return range;
        const auto finish = radial_start+radial_ray*(range.end-range.begin);
        const double radius2 = radius*radius;
        return dot(radial_start,radial_start) < radius2 && dot(finish,finish) < radius2 ? range : Interval{};
    }
    const double center = -dot(radial_start,radial_ray)/speed2;
    const auto closest = radial_start+radial_ray*center;
    const double chord2 = (radius*radius-dot(closest,closest))/speed2;
    if (chord2 <= 0) {
        if constexpr (outer) {
            if (radius*radius+1e-9 >= dot(closest,closest)) return range;
        }
        return {};
    }
    const double chord = std::sqrt(chord2);
    // Expand outer bounds and shrink holes before clipping.
    constexpr double margin = outer ? -1e-9 : 1e-9;
    return {std::max(range.begin,range.begin+(center-chord)+margin),
            std::min(range.end,range.begin+(center+chord)-margin)};
}

template<bool annular, bool banded>
ReefIntervals<annular,banded> reef_intervals(Vec3 origin, Vec3 ray, Interval scene) {
    ReefIntervals<annular,banded> result;
    const auto insert = [&](Interval range) {
        if (!range.valid()) return;
        std::size_t position = result.size++;
        while (position > 0 && range.begin < result.ranges[position-1].begin) {
            result.ranges[position] = result.ranges[position-1];
            --position;
        }
        result.ranges[position] = range;
    };
    for (const auto& reef : reefs) {
        const auto offset = origin-reef.center;
        const double tube = reef.tube+hit_tolerance+.001;
        auto range = sphere_interval(offset,ray,reef.ring+tube);
        range.begin = std::max(range.begin,scene.begin);
        range.end = std::min(range.end,scene.end);
        if (!range.valid()) continue;
        const double axial = dot(offset,reef.axis);
        const double slope = dot(ray,reef.axis);
        if (std::abs(slope) > 1e-12) {
            const double low = (-tube-axial)/slope;
            const double high = (tube-axial)/slope;
            range.begin = std::max(range.begin,std::min(low,high));
            range.end = std::min(range.end,std::max(low,high));
        } else if (std::abs(axial) > tube+far*1e-12) {
            continue;
        }
        if (!range.valid()) continue;
        const auto insert_annulus = [&](Interval band, double width) {
            const auto hole = cylinder_interval(offset,ray,reef.axis,reef.ring-width,band);
            if (hole.valid()) {
                insert({band.begin,hole.begin});
                insert({hole.end,band.end});
            } else insert(band);
        };
        if constexpr (banded) {
            // The central band uses the full tube radius. The two caps
            // start at half the padded tube radius and have less radial reach.
            const double half = tube*.5;
            const double cap_width = tube*.866025403784439+1e-9;
            for (int band = -1; band <= 1; ++band) {
                const double lower = (band == -1 ? -tube : band == 0 ? -half : half)-1e-9;
                const double upper = (band == -1 ? -half : band == 0 ? half : tube)+1e-9;
                auto clipped = range;
                if (std::abs(slope) > 1e-12) {
                    const double a = (lower-axial)/slope, b = (upper-axial)/slope;
                    clipped.begin = std::max(clipped.begin,std::min(a,b));
                    clipped.end = std::min(clipped.end,std::max(a,b));
                } else if (axial < lower-far*1e-12 || axial > upper+far*1e-12) {
                    continue;
                }
                if (!clipped.valid()) continue;
                const double width = band == 0 ? tube : cap_width;
                if (band != 0)
                    clipped = cylinder_interval<true>(offset,ray,reef.axis,reef.ring+width,clipped);
                if (clipped.valid()) insert_annulus(clipped,width);
            }
        } else if constexpr (annular) {
            insert_annulus(range,tube);
        } else insert(range);
    }
    std::size_t merged = 0;
    for (std::size_t i = 0; i < result.size; ++i) {
        const auto range = result.ranges[i];
        if (merged && range.begin <= result.ranges[merged-1].end) {
            auto& end = result.ranges[merged-1].end;
            end = std::max(end,range.end);
        } else result.ranges[merged++] = range;
    }
    result.size = merged;
    return result;
}

template<bool bounded, bool squared, bool polynomial_test>
double reef_distance(Vec3 point, const Reef*& closest, unsigned& pruned) {
    double distance = far;
    for (const auto& reef : reefs) {
        const auto offset = point-reef.center;
        const double squared_radius = dot(offset,offset);
        if constexpr (bounded) {
            // Distance to the enclosing ball is a lower bound outside it.
            // The outward margin protects ties and rounding at the boundary.
            const double limit = reef.ring+reef.tube+std::max(distance,0.)+1e-9;
            if (squared_radius > limit*limit) {
                ++pruned;
                continue;
            }
        }
        const double axial = dot(offset,reef.axis);
        const double axial2 = axial*axial;
        const double radial2 = std::max(0.,squared_radius-axial2);
        if constexpr (polynomial_test) {
            // Rearrange the squared circle distance, then square only when
            // both sides of the inequality are nonnegative. Keep a margin
            // after squaring as well, where near-equal terms can cancel.
            const double limit = std::max(distance+reef.tube,0.)+1e-9;
            const double ring2 = reef.ring*reef.ring;
            const double side = radial2+axial2+ring2-limit*limit;
            if (side > 0 && side*side > 4*ring2*radial2+1e-10) {
                ++pruned;
                continue;
            }
        }
        const double around = std::sqrt(radial2)-reef.ring;
        const double tube_distance2 = around*around+axial2;
        if constexpr (squared) {
            // Only skip candidates that cannot improve the original signed value.
            const double limit = std::max(distance+reef.tube,0.)+1e-9;
            if (tube_distance2 > limit*limit) {
                ++pruned;
                continue;
            }
        }
        const double candidate = std::sqrt(tube_distance2)-reef.tube;
        if (candidate < distance) { distance = candidate; closest = &reef; }
    }
    return distance;
}

Sample quartic_torus(Vec3 origin, Vec3 ray, ReefProfile* = nullptr);
double torus_implicit(const Reef& reef, Vec3 point);

Sample refine_contact(Vec3 origin, Vec3 ray, const Sample& marched, ReefProfile* profile, ReefFallback reason) {
    using Clock = std::chrono::steady_clock;
    const auto start = profile ? Clock::now() : Clock::time_point{};
    auto refined = quartic_torus(origin,ray);
    if (profile) {
        auto& stage = profile->stages[static_cast<unsigned>(reason)];
        stage.nanoseconds += std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
        ++stage.rays;
        stage.quartics += refined.queries;
    }
    refined.queries = marched.queries-marched.pruned;
    refined.pruned = marched.pruned;
    refined.fallback = true;
    return refined;
}

template<ReefTraversal traversal>
Sample torus(Vec3 origin, Vec3 ray, ReefProfile* profile) {
    constexpr bool bounded = traversal == ReefTraversal::bounded || traversal == ReefTraversal::bounded_guard;
    constexpr bool squared = traversal == ReefTraversal::squared_guard;
    constexpr bool banded = traversal == ReefTraversal::banded_guard;
    constexpr bool annular = traversal == ReefTraversal::annular_guard || banded;
    constexpr bool intervals = traversal == ReefTraversal::interval_guard || annular;
    constexpr bool polynomial_test = traversal == ReefTraversal::polynomial_guard || intervals;
    constexpr bool guarded = traversal == ReefTraversal::guarded || traversal == ReefTraversal::bounded_guard ||
                             squared || polynomial_test;
    constexpr bool hybrid = traversal == ReefTraversal::hybrid || guarded;
    Sample result;
    const auto bounds = sphere_interval(origin-reef_center,ray,reef_radius);
    if (!bounds.valid()) return result;
    double t = bounds.begin;
    ReefIntervals<annular,banded> active;
    std::size_t cursor = 0;
    if constexpr (intervals) active = reef_intervals<annular,banded>(origin,ray,bounds);
    const auto advance = [&] {
        if constexpr (intervals) {
            while (cursor < active.size && t >= active.ranges[cursor].end) ++cursor;
            if (cursor == active.size) return false;
            t = std::max(t,active.ranges[cursor].begin);
            return true;
        }
        return t < bounds.end;
    };
    for (unsigned step = 0; step < march_limit && advance(); ++step) {
        const auto point = origin+ray*t;
        const Reef* closest = nullptr;
        const double distance = reef_distance<bounded,squared,polynomial_test>(point,closest,result.pruned);
        result.queries += std::size(reefs);
        if (std::abs(distance) < hit_tolerance) {
            const auto offset = point-closest->center;
            const auto radial = offset-closest->axis*dot(offset,closest->axis);
            result.normal = unit(offset-unit(radial)*closest->ring);
            if constexpr (hybrid) {
                const double facing = dot(result.normal,ray);
                if (std::abs(facing) < grazing_cosine)
                    return refine_contact(origin,ray,result,profile,ReefFallback::grazing);
                if constexpr (guarded) {
                    if (distance < 0 && (facing <= 0 || std::ranges::any_of(reefs,[&](const Reef& reef) {
                            return torus_implicit(reef,point+ray*exit_probe) < 0;
                        })))
                        return refine_contact(origin,ray,result,profile,ReefFallback::exit);
                }
            }
            result.color = closest->color;
            result.t = t;
            result.opacity = 1;
            break;
        }
        t += std::max(.00075,std::abs(distance)*.9);
    }
    if constexpr (hybrid) {
        if (result.opacity == 0 && advance())
            return refine_contact(origin,ray,result,profile,ReefFallback::exhaustion);
    }
    result.queries -= result.pruned;
    return result;
}

template<std::size_t size>
double polynomial(const std::array<double,size>& coefficients, double x) {
    double value = coefficients.back();
    for (std::size_t i = size-1; i > 0; --i)
        value = value*x+coefficients[i-1];
    return value;
}

template<std::size_t capacity>
struct Roots {
    std::array<double,capacity> values{};
    std::size_t count = 0;

    void append(double value) {
        if (count < capacity && (!count || value-values[count-1] > 1e-11))
            values[count++] = value;
    }
};

template<std::size_t size>
Roots<size-1> isolate_roots(const std::array<double,size>& coefficients, double left, double right) {
    Roots<size-1> result;
    if constexpr (size == 2) {
        const double root = -coefficients[0]/coefficients[1];
        if (root >= left && root <= right) result.append(root);
    } else {
        std::array<double,size-1> derivative{};
        for (std::size_t i = 1; i < size; ++i) derivative[i-1] = i*coefficients[i];
        const auto critical = isolate_roots(derivative,left,right);
        double begin = left, f_begin = polynomial(coefficients,begin);
        if (std::abs(f_begin) <= 1e-11) result.append(begin);
        for (std::size_t i = 0; i <= critical.count; ++i) {
            const double end = i < critical.count ? critical.values[i] : right;
            const double f_end = polynomial(coefficients,end);
            if (std::abs(f_end) <= 1e-11) result.append(end);
            else if (std::abs(f_begin) > 1e-11 && (f_begin < 0) != (f_end < 0)) {
                double lo = begin, hi = end;
                for (unsigned iteration = 0; iteration < 42; ++iteration) {
                    const double middle = (lo+hi)*.5;
                    if ((polynomial(coefficients,middle) < 0) == (f_begin < 0)) lo = middle;
                    else hi = middle;
                }
                result.append((lo+hi)*.5);
            }
            begin = end;
            f_begin = f_end;
        }
    }
    return result;
}

double torus_implicit(const Reef& reef, Vec3 point) {
    const Vec3 offset = point-reef.center;
    const double radius2 = dot(offset,offset), axial = dot(offset,reef.axis);
    const double ring2 = reef.ring*reef.ring;
    const double term = radius2+ring2-reef.tube*reef.tube;
    return term*term-4*ring2*(radius2-axial*axial);
}

Sample quartic_torus(Vec3 origin, Vec3 ray, ReefProfile*) {
    Sample result;
    for (const auto& reef : reefs) {
        const Vec3 offset = origin-reef.center;
        const double radius = reef.ring+reef.tube+1e-9;
        const auto bounds = sphere_interval(offset,ray,radius);
        if (!bounds.valid() || bounds.begin >= result.t) continue;
        ++result.queries;

        // Center the polynomial near the torus to limit cancellation.
        const double anchor = -dot(offset,ray);
        const Vec3 p = offset+ray*anchor;
        const double p2 = dot(p,p), cross = 2*dot(p,ray), ray2 = dot(ray,ray);
        const double axial = dot(p,reef.axis), axial_rate = dot(ray,reef.axis);
        const double ring4 = 4*reef.ring*reef.ring;
        const double term = p2+reef.ring*reef.ring-reef.tube*reef.tube;
        const std::array coefficients{
            term*term-ring4*(p2-axial*axial),
            2*term*cross-ring4*(cross-2*axial*axial_rate),
            cross*cross+2*term*ray2-ring4*(ray2-axial_rate*axial_rate),
            2*cross*ray2,
            ray2*ray2,
        };
        const auto roots = isolate_roots(coefficients,bounds.begin-anchor,std::min(bounds.end,result.t)-anchor);
        for (std::size_t i = 0; i < roots.count; ++i) {
            const double t = roots.values[i]+anchor;
            if (t >= result.t) break;
            const auto point = origin+ray*t;
            const bool buried = std::ranges::any_of(reefs,[&](const Reef& other) {
                return &other != &reef && torus_implicit(other,point) < -1e-10;
            });
            if (buried) continue;
            const auto local = point-reef.center;
            const auto radial = local-reef.axis*dot(local,reef.axis);
            result.normal = unit(local-unit(radial)*reef.ring);
            result.color = reef.color;
            result.t = t;
            result.opacity = 1;
            break;
        }
    }
    return result;
}

Vec3 backdrop(Vec3 ray) {
    const auto x = static_cast<unsigned>((ray.x+1)*137);
    const auto y = static_cast<unsigned>((ray.y+1)*173);
    const auto z = static_cast<unsigned>((ray.z+1)*107);
    const unsigned hash = (x*73856093u) ^ (y*19349663u) ^ (z*83492791u);
    const double star = hash%353 == 0 ? .40 : 0.;
    return {.021+star,.028+star,.066+star};
}

Vec3 pixel_color(Sample s, Vec3 ray, Diagnostic view, bool volume) {
    if (view == Diagnostic::work) {
        const double heat = std::min(1.,s.queries/96.);
        return {heat,.46*heat,.12+.5*heat};
    }
    if (s.opacity == 0) return view == Diagnostic::shaded ? backdrop(ray) : Vec3{.02,.028,.052};
    const double facing = std::abs(dot(s.normal,ray));
    if (view == Diagnostic::depth) {
        const double shade = 1/(1+s.t*.14);
        return {shade,shade,shade};
    }
    if (view == Diagnostic::contours) {
        const double band = std::fmod(s.t*6,1.);
        return s.color*(band < .17 ? 1. : .24);
    }
    if (view == Diagnostic::silhouettes)
        return facing < .25 ? Vec3{.51,.96,.95} : s.color*.16;
    if (view == Diagnostic::wireframe) {
        const double latitude = (s.normal.y+1)*10;
        const double longitude = (std::atan2(s.normal.z,s.normal.x)+3.142)*3;
        const bool grid = latitude-std::floor(latitude) < .12 || longitude-std::floor(longitude) < .12;
        return s.color*(grid ? 1. : .19);
    }
    if (volume) return backdrop(ray)*(1-s.opacity)+s.color*s.opacity;
    constexpr Vec3 light{-.48,.64,-.60};
    const double diffuse = std::max(0.,dot(s.normal,light));
    const double rim = 1-facing;
    return s.color*(.28+.68*diffuse)+Vec3{.14,.23,.37}*(rim*rim);
}
}

GeometryWork render_geometry(GeometryEngine engine, Diagnostic mode, const Camera& camera,
                             unsigned width, unsigned height, std::span<std::uint32_t> pixels,
                             std::span<float> depth, ReefTraversal reef, ReefProfile* profile, CellTraversal cells) {
    const auto count = std::size_t(width)*height;
    if (!width || !height || width > max_dimension || height > max_dimension ||
        pixels.size() != count || (!depth.empty() && depth.size() != count) || engine >= GeometryEngine::count)
        throw std::invalid_argument("invalid geometry frame");
    const ViewGeometry view(camera,width,height);
    if (profile) *profile = {};
    const bool volume = engine == GeometryEngine::nebula;
    if (engine == GeometryEngine::torus_reef && reef == ReefTraversal::adaptive_guard) {
        const auto offset = camera.position-reef_center;
        reef = dot(offset,offset) > reef_radius*reef_radius
            ? ReefTraversal::bounded_guard : ReefTraversal::guarded;
    }
    if (engine == GeometryEngine::torus_reef &&
        (reef == ReefTraversal::adaptive_interval || reef == ReefTraversal::adaptive_annular)) {
        const bool occupied = std::ranges::any_of(reefs,[&](const Reef& primitive) {
            return torus_implicit(primitive,camera.position) <= 0;
        });
        const auto exterior = reef == ReefTraversal::adaptive_annular
            ? ReefTraversal::annular_guard : ReefTraversal::interval_guard;
        reef = occupied ? ReefTraversal::polynomial_guard : exterior;
    }
    auto trace_reef = torus<ReefTraversal::full>;
    if (reef == ReefTraversal::bounded) trace_reef = torus<ReefTraversal::bounded>;
    else if (reef == ReefTraversal::quartic) trace_reef = quartic_torus;
    else if (reef == ReefTraversal::hybrid) trace_reef = torus<ReefTraversal::hybrid>;
    else if (reef == ReefTraversal::guarded) trace_reef = torus<ReefTraversal::guarded>;
    else if (reef == ReefTraversal::bounded_guard) trace_reef = torus<ReefTraversal::bounded_guard>;
    else if (reef == ReefTraversal::squared_guard) trace_reef = torus<ReefTraversal::squared_guard>;
    else if (reef == ReefTraversal::polynomial_guard) trace_reef = torus<ReefTraversal::polynomial_guard>;
    else if (reef == ReefTraversal::interval_guard) trace_reef = torus<ReefTraversal::interval_guard>;
    else if (reef == ReefTraversal::annular_guard) trace_reef = torus<ReefTraversal::annular_guard>;
    else if (reef == ReefTraversal::banded_guard) trace_reef = torus<ReefTraversal::banded_guard>;
    GeometryWork work;
    work.bounded = engine == GeometryEngine::torus_reef &&
                   (reef == ReefTraversal::bounded || reef == ReefTraversal::bounded_guard);
    work.intervals = engine == GeometryEngine::torus_reef &&
                     (reef == ReefTraversal::interval_guard || reef == ReefTraversal::annular_guard ||
                      reef == ReefTraversal::banded_guard);
    for (unsigned y = 0; y < height; ++y) {
        const auto row = view.forward+view.up*((1-2*(y+.5)/height)*view.ty);
        for (unsigned x = 0; x < width; ++x) {
            const auto ray = unit(row+view.right*((2*(x+.5)/width-1)*view.tx));
            Sample hit;
            if (engine == GeometryEngine::torus_reef) hit = trace_reef(camera.position,ray,profile);
            else if (engine == GeometryEngine::cell_vault) hit = cell_vault(camera.position,ray,cells);
            else hit = spheres(camera.position,ray,volume);
            const auto index = std::size_t(y)*width+x;
            pixels[index] = rgb(pixel_color(hit,ray,mode,volume));
            if (!depth.empty()) depth[index] = hit.opacity > 0 ? float(1/(hit.t*dot(ray,view.forward))) : 0;
            work.queries += hit.queries;
            work.pruned += hit.pruned;
            work.fallbacks += hit.fallback;
            work.covered += hit.opacity > 0;
        }
    }
    return work;
}

void render_depth_diagnostic(Diagnostic view, unsigned width, unsigned height,
                             std::span<const float> depth, std::span<std::uint32_t> pixels) {
    const auto count = std::size_t(width)*height;
    if (depth.size() != count || pixels.size() != count)
        throw std::invalid_argument("invalid diagnostic frame");
    const auto range = [&](unsigned x, unsigned y) { return depth[std::size_t(y)*width+x]; };
    for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x) {
        const auto d = range(x,y);
        auto& pixel = pixels[std::size_t(y)*width+x];
        if (d <= 0) { pixel = 0xff0c1825; continue; }
        if (view == Diagnostic::contours) {
            const double z = 1./d;
            const double band = z-std::floor(z);
            pixel = band < .12 ? 0xfff6c465 : rgb({.11,.39/(1+z*.05),.52/(1+z*.04)});
        } else {
            const auto edge = [d](float neighbor) { return std::abs(d-neighbor) > .035f*d; };
            const bool border = (x && edge(range(x-1,y))) || (x+1 < width && edge(range(x+1,y))) ||
                                (y && edge(range(x,y-1))) || (y+1 < height && edge(range(x,y+1)));
            pixel = border ? 0xff8dfae3 : 0xff192e41;
        }
    }
}
}
