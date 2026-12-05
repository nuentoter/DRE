#include "dre/specular.hpp"
#include "dre/chamber/reference.hpp"
#include "view_geometry.hpp"
#include "projection_index.hpp"
#include "dre/backdrop_copy.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <optional>
#include <new>
#include <future>
#include <semaphore>
#include <thread>

#if defined(DRE_CHAMBER_PACKED_DEPTH) && defined(__x86_64__) && defined(__SSE2__)
#include <emmintrin.h>
#define DRE_CHAMBER_SSE2_DEPTH
#endif

namespace dre::chamber {
namespace {

struct Screen { std::int64_t x, y; double inv_z; };
enum class TextureAxis : std::uint8_t { flat, x, y, z };
struct ProjectedTriangle { Screen a,b,c; std::uint32_t color, submission; TextureAxis texture; };
struct AnimatedSlot { std::size_t box, before; };
struct ProjectionKey {
    const Scene* scene;
    std::uint64_t revision;
    Camera camera;
    Light moving;
    unsigned width,height;
    Diagnostic mode;
    ShadingOptions shading{};
    std::size_t transient_boxes_begin = SIZE_MAX, transient_surfaces_begin = SIZE_MAX;
    bool operator==(const ProjectionKey&) const = default;
};
using Quad = std::array<Vec3, 4>;
constexpr auto subpixel = 256;
constexpr unsigned occlusion_width = 16;
constexpr unsigned occlusion_stride(unsigned width) {
    return (width+occlusion_width-1)/occlusion_width;
}
constexpr std::uint32_t background = 0xff10141cu;
#ifdef DRE_CHAMBER_RASTER_CONTROL
constexpr bool optimized_raster = false;
#else
constexpr bool optimized_raster = true;
#endif
#ifdef DRE_CHAMBER_INCREMENTAL_SPANS
constexpr bool incremental_spans = optimized_raster;
constexpr auto incremental_min_rows = DRE_CHAMBER_INCREMENTAL_MIN_ROWS;
#else
constexpr bool incremental_spans = false;
constexpr auto incremental_min_rows = 1;
#endif

struct SpanBound {
    std::int64_t divisor = 1;
    std::int64_t bound = 0, remainder = 0;
    std::int64_t step = 0, step_remainder = 0;

    void initialize(std::int64_t value, std::int64_t dx, std::int64_t dy) {
        divisor = dx > 0 ? dx : -dx;
        // A lower bound is ceil(-value/dx). An upper bound is floor(value/-dx).
        const auto numerator = dx > 0 ? -value+divisor-1 : value;
        const auto increment = dx > 0 ? -dy : dy;
        const auto floor_divide = [this](std::int64_t n, std::int64_t& q, std::int64_t& r) {
            q = n/divisor;
            r = n%divisor;
            if (r < 0) {
                --q;
                r += divisor;
            }
        };
        floor_divide(numerator,bound,remainder);
        floor_divide(increment,step,step_remainder);
    }

    void advance() {
        remainder += step_remainder;
        const bool carry = remainder >= divisor;
        bound += step+carry;
        remainder -= carry*divisor;
    }
};
using Clock = std::chrono::steady_clock;

std::uint64_t elapsed_ns(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(end-start).count();
}

std::size_t pixel_count(unsigned w, unsigned h) {
    if (!w || !h || w > max_dimension || h > max_dimension)
        throw std::invalid_argument("resolution must be 1..4096 per axis");
    return std::size_t(w)*h;
}

std::int64_t edge(Screen a, Screen b, std::int64_t x, std::int64_t y) {
    return (b.x-a.x)*(y-a.y) - (b.y-a.y)*(x-a.x);
}

PixelRegion triangle_bounds(Screen a, Screen b, Screen c, unsigned width, unsigned height) {
    const auto bound = [](std::int64_t v, unsigned size) {
        return static_cast<unsigned>(std::clamp(v/subpixel,std::int64_t{0},std::int64_t{size-1}));
    };
    return {bound(std::min({a.x,b.x,c.x}),width),bound(std::min({a.y,b.y,c.y}),height),
            bound(std::max({a.x,b.x,c.x}),width)+1,bound(std::max({a.y,b.y,c.y}),height)+1};
}

PixelRegion sample_bounds(Screen a, Screen b, Screen c, unsigned width, unsigned height) {
    const auto first = [](std::int64_t v) { return (v+subpixel/2-1)/subpixel; };
    const auto past = [](std::int64_t v) { return (v+subpixel/2)/subpixel; };
    return {unsigned(first(std::min({a.x,b.x,c.x}))),unsigned(first(std::min({a.y,b.y,c.y}))),
            std::min(width,unsigned(past(std::max({a.x,b.x,c.x})))),
            std::min(height,unsigned(past(std::max({a.y,b.y,c.y}))))};
}

bool top_left(Screen a, Screen b) {
    return b.y < a.y || (b.y == a.y && b.x > a.x);
}

std::uint32_t shade(Color color, Vec3 at, Vec3 normal, const Light& stationary, const Light& moving,
                    std::span<const LocalLight> locals) {
    double channels[3]{.29,.30,.34};
    const auto illuminate = [&](const Light& light, double radius_squared) {
        if (light.power == 0) return;
        const auto offset = light.position-at;
        const double distance_squared = dot(offset, offset);
        if (distance_squared >= radius_squared) return;
        const double diffuse = light.power * std::max(0.0, dot(offset,normal)) /
            (std::sqrt(std::max(distance_squared, 1e-9))*(1+.038*distance_squared));
        channels[0] += light.color.r*diffuse/255;
        channels[1] += light.color.g*diffuse/255;
        channels[2] += light.color.b*diffuse/255;
    };
    illuminate(stationary,INFINITY);
    illuminate(moving,INFINITY);
    for (const auto& local : locals) illuminate(local.light,local.radius*local.radius);
    const auto channel = [](int value, double intensity) {
        return static_cast<std::uint32_t>(std::clamp(value*intensity+.5,0.0,255.0));
    };
    return 0xff000000u | (channel(color.r,channels[0])<<16) |
        (channel(color.g,channels[1])<<8) | channel(color.b,channels[2]);
}

std::uint32_t add_shine(std::uint32_t base, Vec3 at, Vec3 normal, Vec3 eye, const Light& light,
                          ShineMode mode, unsigned roughness_index) {
    if (light.power <= 0) return base;
    const Vec3 to_light = light.position-at;
    const double light_distance = dot(to_light,to_light);
    if (light_distance < 1e-9) return base;
    const Vec3 l = to_light*(1/std::sqrt(light_distance));
    const float nl = static_cast<float>(std::clamp(dot(normal,l),0.,1.));
    if (nl <= 0) return base;
    const auto rough = specular::roughness[roughness_index];
    const auto square = [](float value) { return value*value; };

    const double attenuation = 1+.038*light_distance;
    double gain;
    if (mode == ShineMode::satin) {
        // Broad, view-independent accent from the incident angle alone.
        gain = (.10f-.10f*rough)*square(nl)*light.power/attenuation;
    } else {
        const Vec3 to_eye = eye-at;
        const double eye_distance = dot(to_eye,to_eye);
        if (eye_distance < 1e-9) return base;
        const Vec3 v = to_eye*(1/std::sqrt(eye_distance));
        const float nv = static_cast<float>(std::clamp(dot(normal,v),0.,1.));
        if (nv <= 0) return base;

        if (mode == ShineMode::reflection || mode == ShineMode::banded) {
            const auto reflected = normal*(2*nl)-l;
            const auto alignment = static_cast<float>(std::clamp(dot(v,reflected),0.,1.));
            if (mode == ShineMode::reflection) {
                const float lobe = square(square(alignment));
                const auto response = nl*(roughness_index == 2 ? .45f*square(lobe) : 1.1f*square(square(lobe)));
                gain = response*light.power/attenuation;
            } else {
                // Smooth the edges of the band so motion does not switch a face abruptly.
                const float start = roughness_index == 2 ? .62f : .80f;
                const float edge = std::clamp((alignment-start)/.12f,0.f,1.f);
                gain = nl*.32f*edge*edge*(3-2*edge)*light.power/attenuation;
            }
        } else {
            const Vec3 half = l+v;
            const double length = dot(half,half);
            if (length < 1e-9) return base;
            const Vec3 h = half*(1/std::sqrt(length));
            const float nh = static_cast<float>(std::clamp(dot(normal,h),0.,1.));
            const float vh = static_cast<float>(std::clamp(dot(v,h),0.,1.));
            const float alpha = rough*rough;
            const float g = specular::geometry(nl,alpha*alpha)*specular::geometry(nv,alpha*alpha);
            const float grazing = 1-vh;
            const float fresnel = mode == ShineMode::ggx_mul ? square(square(grazing))*grazing :
                std::pow(grazing,5.f);
            const float f = .04f+.96f*fresnel;
            float d;
            if (mode == ShineMode::lookup) {
                static const auto table = specular::make_table();
                d = specular::lookup(table,roughness_index,nh);
            } else {
                d = specular::distribution(nh,rough);
            }
            // Keep the control's evaluation order through quantization.
            gain = d*g*f*light.power/(4*nv*attenuation);
        }
    }
    const auto channel = [&](unsigned shift, unsigned light_channel) {
        const double diffuse = (base>>shift)&255u;
        return std::uint32_t(std::clamp(diffuse+gain*light_channel+.5,0.,255.))<<shift;
    };
    return 0xff000000u | channel(16,light.color.r) | channel(8,light.color.g) | channel(0,light.color.b);
}

constexpr auto stone_texture = [] {
    std::array<unsigned,32*32> texels{};
    const auto noise = [](unsigned x, unsigned y) {
        std::uint32_t value = x*0x9e3779b9u ^ y*0x85ebca6bu ^ 0xa3c59ac3u;
        value = (value^(value>>16))*0x7feb352du;
        return value^(value>>15);
    };
    for (unsigned y = 0; y < 32; ++y)
        for (unsigned x = 0; x < 32; ++x)
            texels[y*32+x] = 218+noise(x/4,y/4)%25+noise(x,y)%14;
    return texels;
}();

unsigned stone_coordinate(double world) {
    const auto scaled = std::clamp(world*16,-1e8,1e8);
    const auto truncated = static_cast<int>(scaled);
    return static_cast<unsigned>(truncated-(scaled < truncated)) & 31u;
}

std::uint32_t shade_stone(std::uint32_t color, unsigned u, unsigned v) {
    const auto gain = stone_texture[v*32+u];
    return 0xff000000u | (((color&0x00ff00ffu)*gain>>8)&0x00ff00ffu) |
                         (((color&0x0000ff00u)*gain>>8)&0x0000ff00u);
}

template<bool track_owner = false>
class Frame {
    unsigned width, height;
    std::span<std::uint32_t> pixels;
    std::span<float> depth;
    const Camera& camera;
    const Light& stationary;
    const Light& moving;
    std::span<const LocalLight> locals;
    Diagnostic mode;
    ViewGeometry view;
    PixelRegion region;
    RasterProfile* profile;
    bool resolve_stone = false;
    bool reuse_rays;
    ShadingOptions shading;
    std::span<std::uint32_t> shading_owners;
    bool deferred_materials() const { return optimized_raster || shading.rate != ShadingRate::full; }

    struct DepthBounds {
        PixelRegion pixels;
        double nearest;
    };

    bool extend_depth_bounds(DepthBounds& bounds, Vec3 point) const {
        const auto p = view.to_view(point-camera.position);
        // Use the same rounded vertices as rasterization. A vertex outside
        // the frustum would require accounting for clip-generated vertices.
        if (!(p.z >= camera.near_z && p.z <= camera.far_z &&
              std::abs(p.x) <= p.z*view.tx && std::abs(p.y) <= p.z*view.ty)) return false;
        const auto screen = project(p);
        const auto x = std::min(unsigned(screen.x/subpixel),width-1);
        const auto y = std::min(unsigned(screen.y/subpixel),height-1);
        bounds.pixels.left = std::min(bounds.pixels.left,x);
        bounds.pixels.top = std::min(bounds.pixels.top,y);
        bounds.pixels.right = std::max(bounds.pixels.right,x+1);
        bounds.pixels.bottom = std::max(bounds.pixels.bottom,y+1);
        bounds.nearest = std::min(bounds.nearest,p.z);
        return true;
    }

    bool depth_occluded(DepthBounds bounds, std::uint64_t& queries, std::uint64_t& samples) const {
        const auto& rect = bounds.pixels;
        constexpr std::size_t max_depth_samples = 4096;
        if (rect.pixels() > max_depth_samples) return false;
        // Covered samples are convex combinations of vertex depths.
        // Pad for double evaluation before rounding to float.
        const auto ceiling = float((1/bounds.nearest)*(1+1e-12));
        ++queries;
        const auto row_width = rect.right-rect.left;
        for (auto y = rect.top; y < rect.bottom; ++y) {
            const auto* begin = depth.data()+std::size_t(y)*width+rect.left;
            const auto* end = begin+row_width;
            const auto* visible = std::find_if(begin,end,[ceiling](float sample) { return !(sample >= ceiling); });
            samples += visible-begin+(visible != end);
            if (visible != end) return false;
        }
        return true;
    }

    bool box_occluded(const std::array<Vec3,8>& corners) {
        DepthBounds bounds{{width,height,0,0},camera.far_z};
        for (const auto point : corners)
            if (!extend_depth_bounds(bounds,point)) return false;
        if (!depth_occluded(bounds,work.box_depth_queries,work.box_depth_samples)) return false;
        ++work.boxes_occluded;
        return true;
    }

    Screen project(Vec3 p) const {
        const double nx = std::clamp(p.x/(p.z*view.tx),-1.0,1.0);
        const double ny = std::clamp(p.y/(p.z*view.ty),-1.0,1.0);
        return {std::llround((nx+1)*.5*width*subpixel),
                std::llround((1-ny)*.5*height*subpixel),1/p.z};
    }

    std::uint32_t textured(std::uint32_t color, TextureAxis axis, std::int64_t x, std::int64_t y,
                           float reciprocal) const {
        const double nx = (2*(x+.5)/width-1)*view.tx, ny = (1-2*(y+.5)/height)*view.ty;
        const double z = 1.0/reciprocal;
        const auto coordinate = [&](double origin, double forward, double right, double up) {
            return stone_coordinate(origin+(forward+right*nx+up*ny)*z);
        };
        const auto world_z = [&] { return coordinate(camera.position.z,view.forward.z,view.right.z,view.up.z); };
        const auto u = axis == TextureAxis::x ? world_z() :
            coordinate(camera.position.x,view.forward.x,view.right.x,view.up.x);
        const auto v = axis == TextureAxis::y ? world_z() :
            coordinate(camera.position.y,view.forward.y,view.right.y,view.up.y);
        return shade_stone(color,u,v);
    }

public:
    std::span<float> occlusion;

    void triangle(Screen a, Screen b, Screen c, std::uint32_t color, TextureAxis texture) {
        if (!shading_owners.empty()) {
            if (!occlusion.empty()) draw_triangle<true,true>(a,b,c,color,texture);
            else draw_triangle<false,true>(a,b,c,color,texture);
            return;
        }
        if constexpr (optimized_raster && !track_owner) {
            if (!occlusion.empty()) {
                draw_triangle<true>(a,b,c,color,texture);
                return;
            }
        }
        draw_triangle<false>(a,b,c,color,texture);
    }

private:
    template<bool row_occlusion, bool record_material_owner = false>
    void draw_triangle(Screen a, Screen b, Screen c, std::uint32_t color, TextureAxis texture) {
        auto area = edge(a,b,c.x,c.y);
        if (!area) return;
        if (area < 0) { std::swap(b,c); area = -area; }
        const auto bounds = optimized_raster ? sample_bounds(a,b,c,width,height) : triangle_bounds(a,b,c,width,height);
        const auto x0 = std::int64_t(std::max(bounds.left,region.left));
        const auto y0 = std::int64_t(std::max(bounds.top,region.top));
        const auto x1 = std::int64_t(std::min(bounds.right,region.right))-1;
        const auto y1 = std::int64_t(std::min(bounds.bottom,region.bottom))-1;
        if (x0 > x1 || y0 > y1) return;
        const bool step_spans = incremental_spans &&
            (incremental_min_rows == 1 || y1-y0+1 >= incremental_min_rows);
        const auto raster_start = profile ? Clock::now() : Clock::time_point{};
        if constexpr (!track_owner) {
            if (deferred_materials() && texture != TextureAxis::flat) {
                // The high byte is free until presentation. Keep the winning material
                // beside its depth so an overwritten sample never needs texturing.
                color = (color & 0x00ffffffu) | (std::uint32_t(texture)<<24);
                resolve_stone = true;
            }
        }
        const auto shade_owner = static_cast<std::uint32_t>(work.faces_submitted);
        const auto record_owner = [&](std::size_t index) {
            if constexpr (record_material_owner)
                if (texture != TextureAxis::flat) shading_owners[index] = shade_owner;
        };
        const auto px = x0*subpixel+subpixel/2, py = y0*subpixel+subpixel/2;
        const Screen from[]{b,c,a}, to[]{c,a,b};
        std::int64_t row[3], dx[3], dy[3], bias[3];
        SpanBound span_bounds[3];
        double wire_limit[3]{};
        for (unsigned i = 0; i < 3; ++i) {
            row[i] = edge(from[i],to[i],px,py);
            dx[i] = (from[i].y-to[i].y)*subpixel;
            dy[i] = (to[i].x-from[i].x)*subpixel;
            bias[i] = top_left(from[i],to[i]) ? 0 : -1;
            if (step_spans) {
                if (dx[i] != 0) span_bounds[i].initialize(row[i]+bias[i],dx[i],dy[i]);
            }
            if (mode == Diagnostic::wireframe)
                wire_limit[i] = subpixel*std::hypot(double(to[i].x-from[i].x),double(to[i].y-from[i].y));
        }
        const double inv_area = 1.0/double(area);
        const double z0 = a.inv_z*inv_area, z1 = b.inv_z*inv_area, z2 = c.inv_z*inv_area;
#ifdef DRE_CHAMBER_SSE2_DEPTH
        const auto step0 = _mm_set1_pd(double(2*dx[0]));
        const auto step1 = _mm_set1_pd(double(2*dx[1]));
        const auto step2 = _mm_set1_pd(double(2*dx[2]));
        const auto weight0 = _mm_set1_pd(z0);
        const auto weight1 = _mm_set1_pd(z1);
        const auto weight2 = _mm_set1_pd(z2);
#endif
        // Covered samples have nonnegative integer weights with exact sum area.
        // Allow for roundoff in the double products and additions before rounding to float.
        const auto depth_ceiling = !row_occlusion ? 0.f :
            float(std::max({a.inv_z,b.inv_z,c.inv_z})*(1+1e-12));
        ++work.triangles_rasterized;
        work.samples_tested += (x1-x0+1)*(y1-y0+1);
#ifdef DRE_CHAMBER_PROFILE_ROWS
        if (profile) profile->raster_rows += y1-y0+1;
#endif
        for (auto y = y0; y <= y1; ++y) {
#ifdef DRE_CHAMBER_PROFILE_ROWS
            const auto row_start = profile ? Clock::now() : Clock::time_point{};
#endif
            // Intersect the three biased integer edge inequalities on this row.
            // Use the unbiased edge values below for the original depth calculation.
            std::int64_t first = 0, last = x1-x0;
            if (step_spans) {
                for (unsigned i = 0; i < 3; ++i) {
                    if (dx[i] > 0) first = std::max(first,span_bounds[i].bound);
                    else if (dx[i] < 0) last = std::min(last,span_bounds[i].bound);
                    else if (row[i]+bias[i] < 0) last = -1;
                    span_bounds[i].advance();
                }
            } else if constexpr (optimized_raster) {
                for (unsigned i = 0; i < 3 && first <= last; ++i) {
                    const auto value = row[i]+bias[i];
                    if (dx[i] > 0) {
                        if (value+first*dx[i] < 0)
                            first = (-value+dx[i]-1)/dx[i];
                    } else if (value+last*dx[i] < 0) {
                        // A horizontal edge can reach here only with value < 0.
                        last = value < 0 ? -1 : value/(-dx[i]);
                    }
                }
            }
            auto e0 = row[0]+first*dx[0], e1 = row[1]+first*dx[1], e2 = row[2]+first*dx[2];
            const auto start = x0+first;
            auto index = std::size_t(y)*width+start;
            std::size_t owner_index = 0;
            if constexpr (track_owner) {
                if (output_stride)
                    index = std::size_t(y-output_top)*output_stride+start-output_left;
                owner_index = owner_stride ? std::size_t(y-region.top)*owner_stride+start-region.left : index;
            }
            const auto draw = [&](std::int64_t begin, std::int64_t end) {
                for (auto x = begin; x < end; ++x, ++index, e0+=dx[0], e1+=dx[1], e2+=dx[2], ++owner_index) {
                    if constexpr (!optimized_raster) {
                        if (e0+bias[0] < 0 || e1+bias[1] < 0 || e2+bias[2] < 0) continue;
                        ++work.samples_covered;
                    }
                    const auto reciprocal = float(e0*z0 + e1*z1 + e2*z2);
                    if constexpr (track_owner) {
                        if (reciprocal < depth[index] ||
                            (reciprocal == depth[index] && (reciprocal == 0 || submission >= owners[owner_index]))) continue;
                        owners[owner_index] = submission;
                    } else if (reciprocal <= depth[index]) continue;
                    ++work.depth_writes;
                    depth[index] = reciprocal;
                    record_owner(index);
                    if (mode == Diagnostic::wireframe)
                        pixels[index] = e0 < wire_limit[0] || e1 < wire_limit[1] || e2 < wire_limit[2]
                            ? 0xffc1e8eau : 0xff182129u;
                    else if (texture == TextureAxis::flat || (!track_owner && deferred_materials())) pixels[index] = color;
                    else pixels[index] = textured(color,texture,x,y,reciprocal);
                }
            };
            const auto end = x0+last+1;
#ifdef DRE_CHAMBER_PROFILE_ROWS
            const auto draw_start = profile ? Clock::now() : Clock::time_point{};
#endif
            if constexpr (row_occlusion) {
                if (end-start >= occlusion_width) {
                    // Only covered spans can certify that every depth in a block has a floor.
                    for (auto x = start; x < end;) {
                        const auto block = x/occlusion_width;
                        const auto stop = std::min(end,(block+1)*occlusion_width);
                        const auto count = stop-x;
                        auto& floor = occlusion[std::size_t(y)*occlusion_stride(width)+block];
                        if (depth_ceiling <= floor) {
                            work.samples_occluded += count;
                            index += count;
                            e0 += count*dx[0];
                            e1 += count*dx[1];
                            e2 += count*dx[2];
                        } else {
                            if (count == occlusion_width) {
                                const auto d0 = e0*z0 + e1*z1 + e2*z2;
                                const auto d1 = (e0+(count-1)*dx[0])*z0 +
                                    (e1+(count-1)*dx[1])*z1 + (e2+(count-1)*dx[2])*z2;
                                floor = std::max(floor,float(std::min(d0,d1)*(1-1e-12)));
                            }
                            draw(x,stop);
                        }
                        x = stop;
                    }
                } else draw(start,end);
            } else {
                auto scalar_start = start;
#ifdef DRE_CHAMBER_SSE2_DEPTH
                if constexpr (optimized_raster && !track_owner) {
                    if (mode != Diagnostic::wireframe && end-start >= 2) {
                        // Clipped fixed-point coordinates are at most 2^20, so edge
                        // values and their two-pixel increments are exact in double.
                        auto edge0 = _mm_setr_pd(double(e0),double(e0+dx[0]));
                        auto edge1 = _mm_setr_pd(double(e1),double(e1+dx[1]));
                        auto edge2 = _mm_setr_pd(double(e2),double(e2+dx[2]));
                        for (; scalar_start+1 < end; scalar_start += 2, index += 2) {
                            const auto first_two = _mm_add_pd(_mm_mul_pd(edge0,weight0),
                                                              _mm_mul_pd(edge1,weight1));
                            const auto reciprocal = _mm_cvtpd_ps(
                                _mm_add_pd(first_two,_mm_mul_pd(edge2,weight2)));
                            const auto previous = _mm_setr_ps(depth[index],depth[index+1],0.f,0.f);
                            const auto mask = _mm_movemask_ps(_mm_cmpnle_ps(reciprocal,previous));
                            if (mask & 1) {
                                depth[index] = _mm_cvtss_f32(reciprocal);
                                pixels[index] = color;
                                record_owner(index);
                                ++work.depth_writes;
                            }
                            if (mask & 2) {
                                depth[index+1] = _mm_cvtss_f32(_mm_shuffle_ps(reciprocal,reciprocal,1));
                                pixels[index+1] = color;
                                record_owner(index+1);
                                ++work.depth_writes;
                            }
                            edge0 = _mm_add_pd(edge0,step0);
                            edge1 = _mm_add_pd(edge1,step1);
                            edge2 = _mm_add_pd(edge2,step2);
                        }
                        const auto consumed = scalar_start-start;
                        e0 += consumed*dx[0];
                        e1 += consumed*dx[1];
                        e2 += consumed*dx[2];
                    }
                }
#endif
                draw(scalar_start,end);
            }
#ifdef DRE_CHAMBER_PROFILE_ROWS
            if (profile) {
                const auto draw_end = Clock::now();
                profile->row_setup_ns += elapsed_ns(row_start,draw_start);
                profile->row_draw_ns += elapsed_ns(draw_start,draw_end);
            }
#endif
            if constexpr (optimized_raster) {
                if (first <= last) work.samples_covered += last-first+1;
            }
            for (unsigned i = 0; i < 3; ++i) row[i] += dy[i];
        }
        if (profile) profile->raster_ns += elapsed_ns(raster_start,Clock::now());
    }

public:
    void share_material_blocks() {
        // A near/far ray bound limits world-space movement over four samples.
        // The exact coverage and depth pass has already determined visibility.
        const double pixel_step = 2*std::hypot(view.tx/width,view.ty/height);
        const double ray_length = std::sqrt(1+view.tx*view.tx+view.ty*view.ty);
        const bool adaptive = shading.rate == ShadingRate::adaptive;
        for (auto y = region.top; y+1 < region.bottom; y += 2) {
            for (auto x = region.left; x+1 < region.right; x += 2) {
                const auto a = std::size_t(y)*width+x, b = a+1, c = a+width, d = c+1;
                const auto color = pixels[a];
                if ((color>>24) == 0xffu || (pixels[b]>>24) == 0xffu ||
                    (pixels[c]>>24) == 0xffu || (pixels[d]>>24) == 0xffu) continue;
                if (adaptive) {
                    const auto owner = shading_owners[a];
                    if (owner != shading_owners[b] || owner != shading_owners[c] || owner != shading_owners[d])
                        continue;
                    const auto depths = {depth[a],depth[b],depth[c],depth[d]};
                    const double near = 1.0/std::max(depths), far = 1.0/std::min(depths);
                    if (far*pixel_step+(far-near)*ray_length > .04) continue;
                }
                pixels[a] = pixels[b] = pixels[c] = pixels[d] =
                    textured(color,static_cast<TextureAxis>(color>>24),x,y,depth[a]);
                ++work.shared_material_blocks;
            }
        }
    }

    void resolve_materials(bool pending = false) {
        if (!resolve_stone && !pending) return;
        const auto start = profile ? Clock::now() : Clock::time_point{};
        if (shading.rate != ShadingRate::full) share_material_blocks();
        const auto resolve = [&](auto cached) {
            for (auto y = region.top; y < region.bottom; ++y) {
                auto index = std::size_t(y)*width+region.left;
                const double ny = (1-2*(y+.5)/height)*view.ty;
                const Vec3 row{view.up.x*ny,view.up.y*ny,view.up.z*ny};
                for (auto x = region.left; x < region.right; ++x, ++index) {
                    const auto color = pixels[index];
                    if (color>>24 == 0xffu) continue;
                    const auto axis = static_cast<TextureAxis>(color>>24);
                    pixels[index] = cached(color,axis,x,y,index,row);
                }
            }
        };
        if (reuse_rays) {
            // Retain the scalar expression's addition order across the split.
            Vec3 columns[max_dimension];
            for (auto x = region.left; x < region.right; ++x) {
                const double nx = (2*(x+.5)/width-1)*view.tx;
                columns[x] = {view.forward.x+view.right.x*nx,
                              view.forward.y+view.right.y*nx,
                              view.forward.z+view.right.z*nx};
            }
            resolve([&](auto color,auto axis,auto x,auto,auto index,Vec3 row) {
                const auto& column = columns[x];
                const double z = 1.0/depth[index];
                const auto world_z = [&] { return stone_coordinate(camera.position.z+(column.z+row.z)*z); };
                const auto u = axis == TextureAxis::x ? world_z() :
                    stone_coordinate(camera.position.x+(column.x+row.x)*z);
                const auto v = axis == TextureAxis::y ? world_z() :
                    stone_coordinate(camera.position.y+(column.y+row.y)*z);
                return shade_stone(color,u,v);
            });
        } else {
            resolve([&](auto color,auto axis,auto x,auto y,auto index,Vec3) {
                return textured(color,axis,x,y,depth[index]);
            });
        }
        if (profile) {
            profile->material_ns = elapsed_ns(start,Clock::now());
            profile->raster_ns += profile->material_ns;
        }
    }

public:
    Work work;
    bool query_box_depth = false;
    bool query_surface_depth = false;

    bool outside_view(const DecorativeSurfaceBatch& batch) const {
        const auto p = view.to_view(batch.center-camera.position);
        const auto h = batch.half_extent;
        const auto radius = [h](Vec3 n) { return std::abs(n.x)*h.x+std::abs(n.y)*h.y+std::abs(n.z)*h.z; };
        const double tolerance = 1e-9*(1+std::abs(p.x)+std::abs(p.y)+std::abs(p.z));
        const auto z_radius = radius(view.forward)+tolerance;
        if (p.z+z_radius < camera.near_z || p.z-z_radius > camera.far_z) return true;
        const auto forward_x = view.forward*view.tx, forward_y = view.forward*view.ty;
        return p.x+p.z*view.tx+radius(forward_x+view.right) < -tolerance ||
               -p.x+p.z*view.tx+radius(forward_x-view.right) < -tolerance ||
               p.y+p.z*view.ty+radius(forward_y+view.up) < -tolerance ||
               -p.y+p.z*view.ty+radius(forward_y-view.up) < -tolerance;
    }

    bool surfaces_occluded(std::span<const Surface> surfaces) {
        DepthBounds bounds{{width,height,0,0},camera.far_z};
        for (const auto& surface : surfaces)
            for (const auto point : surface.vertices)
                if (!extend_depth_bounds(bounds,point)) return false;
        if (!depth_occluded(bounds,work.surface_depth_queries,work.surface_depth_samples)) return false;
        work.surfaces_occluded += surfaces.size();
        return true;
    }
    std::span<std::uint32_t> owners;
    unsigned output_stride = 0, output_left = 0, output_top = 0, owner_stride = 0;
    std::uint32_t submission = 0;
    std::vector<ProjectedTriangle>* capture = nullptr;
    std::size_t capacity_limit = 0;
    bool overflow = false;
    Frame(unsigned w, unsigned h, std::span<std::uint32_t> p, std::span<float> d,
          const Scene& scene, const State& state, Diagnostic diagnostic,
          PixelRegion scissor, RasterProfile* phases, ShadingOptions options = {},
          std::span<std::uint32_t> material_owners = {})
        : width(w), height(h), pixels(p), depth(d), camera(state.camera),
          stationary(scene.stationary), moving(state.moving), locals(scene.lights), mode(diagnostic),
          view(camera,width,height), region(scissor), profile(phases),
#ifdef DRE_CHAMBER_STONE_RAYS
          reuse_rays(true),
#else
          reuse_rays(!scene.decorative_batches.empty()),
#endif
          shading(options),
          shading_owners(material_owners) {}

    void face(std::span<const Vec3> points, Vec3 center, Vec3 normal, Color color, bool emissive = false,
              MaterialPattern pattern = MaterialPattern::flat, std::uint32_t prepared = 0) {
        ++work.faces_submitted;
        if (dot(camera.position-center,normal) <= 0) { ++work.faces_culled; return; }
        std::array<Vec3,12> in, out;
        unsigned count = points.size();
        for (unsigned i = 0; i < count; ++i) {
            const auto p = points[i]-camera.position;
            in[i] = view.to_view(p);
        }

        // Reject faces entirely outside one plane and project contained faces
        // directly. Keep the regular polygon clipper for crossing faces.
        unsigned outside = 0, common = 63;
        for (unsigned i = 0; i < count; ++i) {
            const auto p = in[i];
            const double horizontal = p.z*view.tx, vertical = p.z*view.ty;
            const unsigned code = unsigned(p.z < camera.near_z) |
                (unsigned(p.z > camera.far_z)<<1) | (unsigned(p.x+horizontal < 0)<<2) |
                (unsigned(-p.x+horizontal < 0)<<3) | (unsigned(p.y+vertical < 0)<<4) |
                (unsigned(-p.y+vertical < 0)<<5);
            outside |= code;
            common &= code;
        }
        if (common) { ++work.faces_culled; return; }
        if (outside) {
            // Each convex-plane cut adds at most one vertex.
            const Vec3 normals[]{{0,0,1},{0,0,-1},{1,0,view.tx},{-1,0,view.tx},{0,1,view.ty},{0,-1,view.ty}};
            const double offsets[]{-camera.near_z,camera.far_z,0,0,0,0};
            for (unsigned plane = 0; plane < 6; ++plane) {
                unsigned next = 0;
                auto prev = in[count-1];
                auto dp = dot(prev,normals[plane])+offsets[plane];
                for (unsigned i = 0; i < count; ++i) {
                    const auto cur = in[i];
                    const auto dc = dot(cur,normals[plane])+offsets[plane];
                    if ((dp < 0 && dc > 0) || (dp > 0 && dc < 0))
                        out[next++] = prev + (cur-prev)*(dp/(dp-dc));
                    if (dc >= 0) out[next++] = cur;
                    prev = cur;
                    dp = dc;
                }
                if (next < 3) { ++work.faces_culled; return; }
                std::copy_n(out.begin(),next,in.begin());
                count = next;
            }
        }
        auto rgb = background;
        if (mode == Diagnostic::shaded)
            rgb = prepared ? prepared : emissive ? 0xff000000u | (std::uint32_t(color.r)<<16) | (std::uint32_t(color.g)<<8) | color.b
                           : shade(color,center,normal,stationary,moving,locals);
        const bool stone = shading.texture == TextureMode::stone ||
            (shading.texture == TextureMode::authored && pattern == MaterialPattern::stone);
        if (mode == Diagnostic::shaded && !emissive && shading.shine != ShineMode::off) {
            const unsigned roughness_index = stone ? 2 : 1;
            rgb = add_shine(rgb,center,normal,camera.position,stationary,shading.shine,roughness_index);
            rgb = add_shine(rgb,center,normal,camera.position,moving,shading.shine,roughness_index);
            for (const auto& local : locals) {
                const auto delta = local.light.position-center;
                if (dot(delta,delta) < local.radius*local.radius)
                    rgb = add_shine(rgb,center,normal,camera.position,local.light,shading.shine,roughness_index);
            }
        }
        auto texture = TextureAxis::flat;
        if (mode == Diagnostic::shaded && !emissive && stone) {
            const auto x = std::abs(normal.x), y = std::abs(normal.y), z = std::abs(normal.z);
            texture = x >= y && x >= z ? TextureAxis::x : y >= z ? TextureAxis::y : TextureAxis::z;
        }
        const auto first = project(in[0]);
        auto second = project(in[1]);
        for (unsigned i = 2; i < count; ++i) {
            const auto third = project(in[i]);
            if (!capture) triangle(first,second,third,rgb,texture);
            else if (!overflow) {
                if (capture->size() == capacity_limit) overflow = true;
                else {
                    if (capture->size() == capture->capacity())
                        capture->reserve(std::min(capacity_limit,std::max<std::size_t>(64,capture->size()*2)));
                    capture->push_back({first,second,third,rgb,submission,texture});
                }
            }
            second = third;
        }
    }

    void box(const Box& box, const State& state) {
        if (box.lift == 0) return this->box(box,box_yaw(box,state));
        auto posed = box;
        posed.center = box_center(box,state);
        this->box(posed,0);
    }

    void box(const Box& box, double angle) {
        const YawRotation rotation(angle);
        std::array<Vec3,8> v;
        for (unsigned i = 0; i < 8; ++i) v[i] = box_corner(box,rotation,i);
        if (query_box_depth && box_occluded(v)) return;
        constexpr unsigned indices[6][4]{{0,4,6,2},{1,3,7,5},{0,1,5,4},
                                         {2,6,7,3},{0,2,3,1},{4,5,7,6}};
        constexpr Vec3 normals[]{{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
        for (unsigned f = 0; f < 6; ++f) {
            const auto& i = indices[f];
            face(Quad{v[i[0]],v[i[1]],v[i[2]],v[i[3]]}, (v[i[0]]+v[i[2]])*.5,
                 rotation.apply(normals[f]), box.color, box.emissive, box.pattern);
        }
    }
};

void draw_surface(auto& frame, const Surface& surface, std::uint32_t prepared = 0) {
    const auto& p = surface.vertices;
    frame.face(p,(p[0]+p[1]+p[2])*(1.0/3),surface.normal,surface.color,surface.emissive,surface.pattern,prepared);
}

void draw_surface_range(auto& frame, const Scene& scene, std::size_t first, std::size_t last,
                        std::span<const std::uint32_t> prepared = {}) {
    const auto surfaces = std::span<const Surface>(scene.surfaces);
    const auto draw = [&](std::size_t begin, std::size_t end) {
        if (prepared.empty()) {
            for (const auto& surface : surfaces.subspan(begin,end-begin)) draw_surface(frame,surface);
        } else {
            for (auto i = begin; i < end; ++i) draw_surface(frame,surfaces[i],prepared[i]);
        }
    };
    auto cursor = first;
    for (const auto& batch : scene.decorative_batches) {
        const auto end = batch.first+batch.count;
        if (end <= first) continue;
        if (batch.first >= last) break;
        const auto start = std::max(first,batch.first);
        draw(cursor,start);
        cursor = std::min(end,last);
        if (!frame.outside_view(batch)) {
            draw(start,cursor);
        } else {
            frame.work.faces_submitted += cursor-start;
            frame.work.faces_culled += cursor-start;
        }
    }
    draw(cursor,last);
}

void draw_tiles(auto& frame, const Scene& scene) {
    for (const auto& tile : scene.tiles) {
        const auto p = tile.center;
        frame.face(Quad{p+Vec3{-.5,0,-.5},p+Vec3{-.5,0,.5},p+Vec3{.5,0,.5},p+Vec3{.5,0,-.5}},
                   p,{0,1,0},tile.color,false,tile.pattern);
    }
}

void draw_surfaces(auto& frame, const Scene& scene) {
    draw_tiles(frame,scene);
    if (!frame.query_surface_depth)
        return draw_surface_range(frame,scene,0,scene.surfaces.size());
    // Labyrinth generation emits two triangles for each of four panels per cell.
    // The query uses the actual vertices, so partial or edited groups remain safe.
    constexpr std::size_t cell_faces = 8;
    auto remaining = std::span<const Surface>(scene.surfaces);
    while (!remaining.empty()) {
        const auto group = remaining.first(std::min(cell_faces,remaining.size()));
        if (!frame.surfaces_occluded(group))
            for (const auto& surface : group) draw_surface(frame,surface);
        remaining = remaining.subspan(group.size());
    }
}

bool valid_camera(const Camera& camera) {
    return camera.near_z >= .001 && camera.far_z > camera.near_z && std::isfinite(camera.far_z) &&
           camera.vertical_fov > .01 && camera.vertical_fov < 3.0 &&
           std::isfinite(camera.yaw) && std::isfinite(camera.pitch) &&
           std::isfinite(dot(camera.position,camera.position));
}

void depth_view(unsigned width, PixelRegion region, const Camera& camera,
                std::span<std::uint32_t> pixels, std::span<const float> depth) {
    for (auto y = region.top; y < region.bottom; ++y) {
        const auto row = std::size_t(y)*width;
        for (auto x = region.left; x < region.right; ++x) {
            const auto i = row+x;
            const double z = depth[i] > 0 ? 1.0/depth[i] : camera.far_z;
            const auto gray = static_cast<std::uint32_t>(255*std::clamp(1-z/camera.far_z,0.0,1.0)+.5);
            pixels[i] = 0xff000000u | gray*0x010101u;
        }
    }
}

} // namespace

struct ProjectionCache::Storage {
    std::vector<ProjectedTriangle> triangles;
    std::vector<AnimatedSlot> animated;
    std::optional<ProjectionKey> key, observed;
    ProjectionIndex index;
    ProjectionPolicy policy;
    unsigned sparse_streak = 0;
    Work static_work{};
    std::size_t limit;
    bool available = false;
    bool force_full = false;
    Storage(std::size_t limit, ProjectionPolicy policy) : policy(policy), limit(limit) {}
};

ProjectionCache::ProjectionCache(std::size_t max_triangles, ProjectionPolicy policy)
    : storage(std::make_unique<Storage>(std::min<std::size_t>(max_triangles,32768),policy)) {}
ProjectionCache::~ProjectionCache() = default;
void ProjectionCache::invalidate() {
    storage->key.reset();
    storage->observed.reset();
    storage->sparse_streak = 0;
    metrics_ = {};
    storage->available = false;
    storage->force_full = true;
    last_use_ = ProjectionUse::skipped;
}
std::size_t ProjectionCache::index_bytes() const { return storage->index.payload_bytes(); }
std::size_t ProjectionCache::payload_bytes() const {
    return sizeof(Storage) + storage->triangles.capacity()*sizeof(ProjectedTriangle)
                           + storage->animated.capacity()*sizeof(AnimatedSlot) + index_bytes();
}
std::size_t ProjectionCache::triangles() const {
    return storage->available ? storage->triangles.size() : 0;
}

struct Reference::LayerWorker {
    std::binary_semaphore start{0};
    std::packaged_task<Work()> next;
    std::jthread thread{[this](std::stop_token stop) {
        for (;;) {
            start.acquire();
            if (stop.stop_requested()) return;
            auto task = std::move(next);
            task();
        }
    }};

    ~LayerWorker() {
        thread.request_stop();
        start.release();
    }

    void submit(std::packaged_task<Work()> task) {
        next = std::move(task);
        start.release();
    }
};

Reference::~Reference() = default;

Reference::Reference(unsigned w, unsigned h, OcclusionPolicy occlusion)
    : width_(w), height_(h), pixels_(pixel_count(w,h)), depth_(pixels_.size()),
      occlusion_(optimized_raster && occlusion == OcclusionPolicy::row_blocks ?
                 std::size_t(occlusion_stride(w))*h : 0),
      occlusion_policy_(occlusion) {
    if (occlusion != OcclusionPolicy::none && !optimized_raster)
        throw std::invalid_argument("occlusion experiments require the covered-span raster kernel");
}

Work Reference::render(const Scene& scene, const State& state, Diagnostic mode, RasterProfile* profile) {
    return render_region(scene,state,{0,0,width_,height_},mode,profile);
}

bool Reference::start_layer_workers() {
    try {
        for (auto& worker : layer_workers_)
            if (!worker) worker = std::make_unique<LayerWorker>();
    } catch (const std::system_error&) {
        return false;
    }
    return true;
}

std::span<const std::uint32_t> Reference::prepare_surface_lighting(const Scene& scene, const State& state,
                                                                   std::uint64_t revision) {
    auto& lighting = layer_lighting_;
    if (lighting.scene != &scene || lighting.source != scene.surfaces.data() ||
        lighting.revision != revision || lighting.moving != state.moving ||
        lighting.colors.size() != scene.surfaces.size()) {
        lighting.colors.resize(scene.surfaces.size());
        for (std::size_t i = 0; i < scene.surfaces.size(); ++i) {
            const auto& face = scene.surfaces[i];
            const auto& p = face.vertices;
            lighting.colors[i] = face.emissive ? 0 :
                shade(face.color,(p[0]+p[1]+p[2])*(1.0/3),face.normal,scene.stationary,state.moving,scene.lights);
        }
        lighting.scene = &scene;
        lighting.source = scene.surfaces.data();
        lighting.revision = revision;
        lighting.moving = state.moving;
    }
    return lighting.colors;

}

Work Reference::render_banded(const Scene& scene, const State& state, Diagnostic mode,
                               ShadingOptions shading, std::uint64_t revision) {
    shading=effective_shading(shading);
    if (mode != Diagnostic::shaded || shading.rate != ShadingRate::full ||
        height_ < 3 || std::thread::hardware_concurrency() < 3 || !start_layer_workers())
        return render_experimental(scene,state,mode,shading);
    if (!valid_camera(state.camera)) throw std::invalid_argument("invalid camera");
    const auto prepared = prepare_surface_lighting(scene,state,revision);
    const auto band = [&](unsigned top, unsigned bottom) {
        const auto begin = std::size_t(top)*width_, end = std::size_t(bottom)*width_;
        std::fill(pixels_.begin()+begin,pixels_.begin()+end,background);
        std::fill(depth_.begin()+begin,depth_.begin()+end,0.f);
        Frame<> frame(width_,height_,pixels_,depth_,scene,state,mode,{0,top,width_,bottom},nullptr,shading);
        for (const auto& box : scene.boxes) frame.box(box,state);
        draw_tiles(frame,scene);
        draw_surface_range(frame,scene,0,scene.surfaces.size(),prepared);
        frame.resolve_materials();
        return frame.work;
    };
    const unsigned split = height_/3, second_split = 2*height_/3;
    std::packaged_task<Work()> top([&] { return band(0,split); });
    std::packaged_task<Work()> middle([&] { return band(split,second_split); });
    std::packaged_task<Work()> bottom([&] { return band(second_split,height_); });
    auto head = top.get_future(), center = middle.get_future(), tail = bottom.get_future();
    layer_workers_[0]->submit(std::move(middle));
    layer_workers_[1]->submit(std::move(bottom));
    top();
    center.wait();
    tail.wait();
    auto result = head.get();
    // Geometry counters include repeated submission and clipping across bands.
    for (const auto& extra : {center.get(),tail.get()}) {
        result.faces_submitted += extra.faces_submitted;
        result.faces_culled += extra.faces_culled;
        result.triangles_rasterized += extra.triangles_rasterized;
        result.samples_tested += extra.samples_tested;
        result.samples_covered += extra.samples_covered;
        result.depth_writes += extra.depth_writes;
    }
    last_view_ = shading == ShadingOptions{} ? mode : Diagnostic::visual_error;
    return result;
}

Work Reference::render_layered(const Scene& scene, const State& state, Diagnostic mode,
                               ShadingOptions shading, std::uint64_t revision) {
    shading=effective_shading(shading);
    constexpr std::size_t max_layer_pixels = 2048*1080;
    if (mode != Diagnostic::shaded || scene.decorative_batches.empty() ||
        pixels_.size() > max_layer_pixels || std::thread::hardware_concurrency() < 3 ||
        shading.rate != ShadingRate::full)
        return render_experimental(scene,state,mode,shading);
    if (!valid_camera(state.camera)) throw std::invalid_argument("invalid camera");
    const PixelRegion whole{0,0,width_,height_};
    Frame<> main(width_,height_,pixels_,depth_,scene,state,mode,whole,nullptr,shading);
    const auto prepared = prepare_surface_lighting(scene,state,revision);

    // Estimate contiguous submission splits from visible surface counts. Include
    // the boxes and large floor backdrop in the first layer's share.
    std::vector<std::size_t> costs;
    costs.reserve(scene.decorative_batches.size()+1);
    const auto box_cost = 12*scene.boxes.size()+scene.tiles.size();
    auto cost = box_cost;
    std::size_t cursor = 0;
    for (const auto& batch : scene.decorative_batches) {
        cost += batch.first-cursor;
        if (!main.outside_view(batch)) cost += batch.count;
        cursor = batch.first+batch.count;
        costs.push_back(cost);
    }
    cost += scene.surfaces.size()-cursor;
    const auto split = [&](std::size_t target) {
        const auto i = std::lower_bound(costs.begin(),costs.end(),target)-costs.begin();
        if (std::size_t(i) == costs.size()) return scene.surfaces.size();
        const auto& batch = scene.decorative_batches[i];
        return batch.first+batch.count;
    };
    const auto first = cost/3 <= box_cost ? 0 : split(cost/3);
    const auto second = split(2*cost/3);

    const auto render_layer = [&](Layer& layer, std::size_t begin, std::size_t end) {
        layer.pixels.assign(pixels_.size(),background);
        layer.depth.assign(depth_.size(),0.f);
        Frame<> frame(width_,height_,layer.pixels,layer.depth,scene,state,mode,whole,nullptr,shading);
        draw_surface_range(frame,scene,begin,end,prepared);
        return frame.work;
    };
    if (!start_layer_workers()) return render_experimental(scene,state,mode,shading);
    const auto parallel = [&](auto left, auto middle, auto right) {
        std::packaged_task<Work()> middle_task(middle);
        std::packaged_task<Work()> tail_task(right);
        auto middle_result = middle_task.get_future(), tail_result = tail_task.get_future();
        layer_workers_[0]->submit(std::move(middle_task));
        layer_workers_[1]->submit(std::move(tail_task));
        const auto head_result = left();
        middle_result.wait();
        tail_result.wait();
        return std::array{head_result,middle_result.get(),tail_result.get()};
    };
    const auto work = parallel([&] {
        std::fill(pixels_.begin(),pixels_.end(),background);
        std::fill(depth_.begin(),depth_.end(),0.f);
        for (const auto& box : scene.boxes) main.box(box,state);
        draw_tiles(main,scene);
        draw_surface_range(main,scene,0,first,prepared);
        return main.work;
    },[&] { return render_layer(layers_[0],first,second); },
      [&] { return render_layer(layers_[1],second,scene.surfaces.size()); });
    for (const auto& extra : std::span<const Work>(work).subspan(1)) {
        main.work.faces_submitted += extra.faces_submitted;
        main.work.faces_culled += extra.faces_culled;
        main.work.triangles_rasterized += extra.triangles_rasterized;
        main.work.samples_tested += extra.samples_tested;
        main.work.samples_covered += extra.samples_covered;
        main.work.depth_writes += extra.depth_writes;
    }
    const auto merge = [&](unsigned top, unsigned bottom) {
        const std::size_t first_pixel = std::size_t(top)*width_, end_pixel = std::size_t(bottom)*width_;
        for (const auto& layer : layers_) {
            for (auto i = first_pixel; i < end_pixel; ++i) {
                // A depth tie keeps the earlier submitted face.
                if (layer.depth[i] > depth_[i]) {
                    depth_[i] = layer.depth[i];
                    pixels_[i] = layer.pixels[i];
                }
            }
        }
        if constexpr (optimized_raster) {
            if (shading.texture != TextureMode::flat) {
                const PixelRegion band{0,top,width_,bottom};
                Frame<> frame(width_,height_,pixels_,depth_,scene,state,mode,band,nullptr,shading);
                frame.resolve_materials(true);
            }
        }
        return Work{};
    };
    parallel([&] { return merge(0,height_/3); },
             [&] { return merge(height_/3,2*height_/3); },
             [&] { return merge(2*height_/3,height_); });
    last_view_ = shading == ShadingOptions{} ? mode : Diagnostic::visual_error;
    return main.work;
}

Work Reference::render_experimental(const Scene& scene, const State& state, Diagnostic mode,
                                    ShadingOptions shading) {
    shading=effective_shading(shading);
    if (mode != Diagnostic::shaded || shading == ShadingOptions{}) return render(scene,state,mode);
    const auto work = draw_region(scene,state,{0,0,width_,height_},mode,nullptr,nullptr,0,shading);
    // A later regional render must restore the normal shading across the image.
    last_view_ = Diagnostic::visual_error;
    return work;
}

Work Reference::render_region(const Scene& scene, const State& state, PixelRegion region,
                              Diagnostic mode, RasterProfile* profile) {
    return draw_region(scene,state,region,mode,profile,nullptr,0);
}

Work Reference::render_cached_region(const Scene& scene, const State& state, PixelRegion region,
                                     Diagnostic mode, ProjectionCache& cache, std::uint64_t revision) {
    return draw_region(scene,state,region,mode,nullptr,&cache,revision);
}

Work Reference::draw_region(const Scene& scene, const State& state, PixelRegion region,
                            Diagnostic mode, RasterProfile* profile, ProjectionCache* cache,
                            std::uint64_t revision, ShadingOptions shading) {
    if (mode != Diagnostic::shaded && mode != Diagnostic::depth && mode != Diagnostic::wireframe)
        throw std::invalid_argument("diagnostic reserved for a future renderer");
    const auto& camera = state.camera;
    if (!valid_camera(camera)) throw std::invalid_argument("invalid camera");
    if (region.left > region.right || region.top > region.bottom ||
        region.right > width_ || region.bottom > height_)
        throw std::invalid_argument("render region outside image");
    if (profile) *profile = {};
    if (last_view_ != mode) region = {0,0,width_,height_};
    const ProjectionKey key{&scene,revision,camera,state.moving,width_,height_,mode};
    bool admit = cache != nullptr;
    if (cache) {
        auto& data = *cache->storage;
        cache->last_use_ = ProjectionUse::skipped;
        cache->metrics_ = {};
        if (data.force_full || (data.observed && data.observed != key)) region = {0,0,width_,height_};
        if (data.policy == ProjectionPolicy::adaptive) {
            if (data.observed != key || region.pixels() > pixels_.size()/4) data.sparse_streak = 0;
            if (region.pixels() && region.pixels() <= pixels_.size()/4 && data.sparse_streak < 2)
                ++data.sparse_streak;
            admit = region.pixels() <= pixels_.size()/4 &&
                    (data.key == key || data.sparse_streak >= 2);
            if (!admit && region.pixels()) cache->last_use_ = ProjectionUse::deferred;
        }
        data.observed = key;
        data.force_full = false;
    }
    if (!region.pixels()) return {};
    last_view_ = mode;
    const auto clear_start = profile ? Clock::now() : Clock::time_point{};
    const bool use_occlusion = !occlusion_.empty() && !cache && region.pixels() == pixels_.size();
    if (use_occlusion) std::fill(occlusion_.begin(),occlusion_.end(),0.f);
    if (region.pixels() == pixels_.size()) {
        std::fill(pixels_.begin(),pixels_.end(),background);
        std::fill(depth_.begin(),depth_.end(),0.0f);
    } else {
        for (auto y = region.top; y < region.bottom; ++y) {
            const auto offset = std::size_t(y)*width_+region.left;
            std::fill_n(pixels_.data()+offset,region.right-region.left,background);
            std::fill_n(depth_.data()+offset,region.right-region.left,0.0f);
        }
    }
    std::span<std::uint32_t> material_owners;
    if (shading.rate == ShadingRate::adaptive && shading.texture != TextureMode::flat) {
        shading_owners_.resize(pixels_.size());
        material_owners = shading_owners_;
    }
    const auto geometry_start = profile ? Clock::now() : Clock::time_point{};
    Frame<> frame(width_,height_,pixels_,depth_,scene,state,mode,region,profile,shading,material_owners);
    if (use_occlusion) frame.occlusion = occlusion_;
    const bool full_redraw = !cache && region.pixels() == pixels_.size();
    frame.query_surface_depth = full_redraw && occlusion_policy_ == OcclusionPolicy::cell_depth;
    frame.query_box_depth = frame.query_surface_depth ||
        (full_redraw && occlusion_policy_ == OcclusionPolicy::box_depth);
    if (admit) {
        auto& data = *cache->storage;
        if (data.key != key) {
            data.key.reset();
            data.available = false;
            data.triangles.clear();
            data.animated.clear();
            constexpr std::size_t max_slots = 8192;
            frame.capture = &data.triangles;
            frame.capacity_limit = data.limit;
            try {
                for (std::size_t i = 0; i < scene.boxes.size() && !frame.overflow; ++i) {
                    const auto& box = scene.boxes[i];
                    if (box_dynamic(box)) {
                        if (data.animated.size() == max_slots) { frame.overflow = true; break; }
                        data.animated.push_back({i,data.triangles.size()});
                    } else frame.box(box,0);
                }
                if (!frame.overflow) draw_surfaces(frame,scene);
                if (!frame.overflow && data.policy != ProjectionPolicy::linear) {
                    const auto start = Clock::now();
                    data.index.reset(width_,height_,data.triangles.size());
                    for (std::uint32_t i = 0; i < data.triangles.size(); ++i) {
                        const auto& t = data.triangles[i];
                        data.index.insert(triangle_bounds(t.a,t.b,t.c,width_,height_),i);
                    }
                    cache->metrics_.index_build_ns = elapsed_ns(start,Clock::now());
                }
            } catch (const std::bad_alloc&) {
                // Nothing was rasterized during capture. Ordinary drawing can finish this frame.
                frame.overflow = true;
            }
            data.static_work = frame.work;
            data.available = !frame.overflow;
            data.key = key;
            cache->last_use_ = data.available ? ProjectionUse::built : ProjectionUse::bypassed;
            frame.capture = nullptr;
        } else {
            cache->last_use_ = data.available ? ProjectionUse::reused : ProjectionUse::bypassed;
        }
        if (data.available) {
            frame.work = data.static_work;
            const bool indexed = data.policy != ProjectionPolicy::linear && region.pixels() < pixels_.size();
            std::span<const std::uint32_t> ids;
            if (indexed) {
                const auto start = Clock::now();
                ids = data.index.query(region);
                cache->metrics_.lookup_ns = elapsed_ns(start,Clock::now());
            }
            cache->metrics_.submitted_static = indexed ? ids.size() : data.triangles.size();
            std::size_t cursor = 0;
            const auto replay_until = [&](std::size_t end) {
                while (cursor < cache->metrics_.submitted_static) {
                    const auto id = indexed ? ids[cursor] : cursor;
                    if (id >= end) break;
                    const auto& t = data.triangles[id];
                    frame.triangle(t.a,t.b,t.c,t.color,t.texture);
                    ++cursor;
                }
            };
            for (const auto& slot : data.animated) {
                replay_until(slot.before);
                const auto& box = scene.boxes[slot.box];
                frame.box(box,state);
            }
            replay_until(data.triangles.size());
        } else frame.work = {};
    }
    if (!admit || cache->last_use_ == ProjectionUse::bypassed) {
        for (const auto& box : scene.boxes) frame.box(box,state);
        draw_surfaces(frame,scene);
    }
    frame.resolve_materials();
    const auto diagnostic_start = profile ? Clock::now() : Clock::time_point{};
    if (mode == Diagnostic::depth) depth_view(width_,region,camera,pixels_,depth_);
    if (profile) {
        profile->clear_ns = elapsed_ns(clear_start,geometry_start);
        profile->geometry_ns = elapsed_ns(geometry_start,diagnostic_start)-profile->raster_ns;
        profile->diagnostic_ns = elapsed_ns(diagnostic_start,Clock::now());
    }
    return frame.work;
}

struct StaticBackdrop::Storage {
    static constexpr unsigned edge = 32;
    static constexpr unsigned missing = UINT32_MAX;
    struct Slot { unsigned tile; std::uint64_t last; };
    std::optional<ProjectionKey> observed, saved;
    std::vector<std::uint32_t> color, order, scratch, animated;
    std::vector<float> depth;
    std::vector<unsigned> positions;
    std::vector<Slot> slots;
    const unsigned capacity;
    const BackdropPolicy policy;
    std::uint64_t access = 0;
    bool force_full = false;
    Storage(unsigned capacity, BackdropPolicy policy)
        : capacity(std::min(capacity,512u)), policy(policy) {}
};

StaticBackdrop::StaticBackdrop(unsigned tile_capacity, BackdropPolicy policy)
    : storage(std::make_unique<Storage>(tile_capacity,policy)) {}
StaticBackdrop::~StaticBackdrop() = default;
void StaticBackdrop::invalidate() {
    storage->observed.reset();
    storage->saved.reset();
    storage->force_full = true;
    last_use_ = ProjectionUse::skipped;
    metrics_ = {};
}
std::size_t StaticBackdrop::payload_bytes() const {
    return sizeof(Storage) + sizeof(std::uint32_t)*(storage->color.capacity()+storage->order.capacity()+
           storage->scratch.capacity()+storage->animated.capacity()) + sizeof(float)*storage->depth.capacity()
           + sizeof(unsigned)*storage->positions.capacity()+sizeof(Storage::Slot)*storage->slots.capacity();
}

Work Reference::render_backdrop_region(const Scene& scene, const State& state, PixelRegion region,
                                       Diagnostic mode, StaticBackdrop& backdrop, std::uint64_t revision,
                                       ShadingOptions shading, std::size_t transient_boxes_begin,
                                       bool layered_fallback, BackdropSuffix suffix) {
    shading=effective_shading(shading);
    if (region.left > region.right || region.top > region.bottom ||
        region.right > width_ || region.bottom > height_)
        throw std::invalid_argument("render region outside image");
    if (!valid_camera(state.camera)) throw std::invalid_argument("invalid camera");
    auto& data = *backdrop.storage;
    backdrop.metrics_ = {};
    backdrop.last_use_ = ProjectionUse::skipped;
    const auto static_boxes = std::min(transient_boxes_begin,scene.boxes.size());
    const auto static_surfaces = std::min(suffix.first,scene.surfaces.size());
    const ProjectionKey key{&scene,revision,state.camera,state.moving,width_,height_,mode,shading,
                            transient_boxes_begin,suffix.first};
    const PixelRegion whole{0,0,width_,height_};
    const bool observed_same_view = data.observed == key;
    if (last_view_ != mode || data.force_full || (data.observed && !observed_same_view)) region = whole;
    data.observed = key;
    data.force_full = false;
    if (!region.pixels()) return {};
    constexpr unsigned max_backdrop_pixels = 4096*2160;
    constexpr unsigned max_boxes = 8192;
    const bool full_frame = data.policy == BackdropPolicy::full_frame && data.capacity == 0;
    if (shading != ShadingOptions{} && (!full_frame || shading.rate != ShadingRate::full)) {
        data.force_full = true;
        backdrop.last_use_ = ProjectionUse::deferred;
        return render_experimental(scene,state,mode,shading);
    }
    const auto redraw = [&] {
        // Layer lighting keys on the full scene. An independently edited suffix
        // can keep the backdrop revision unchanged while changing face lighting.
        if (layered_fallback) return render_layered(scene,state,mode,shading,
                                                   suffix.first == SIZE_MAX ? revision : suffix.full_revision);
        if (shading != ShadingOptions{}) return render_experimental(scene,state,mode,shading);
        return render_region(scene,state,region,mode);
    };
    // Build after a repeated view. A moving camera draws one frame instead of
    // building and immediately discarding a backdrop.
    if ((full_frame ? !observed_same_view && data.saved != key : region.pixels() > pixels_.size()/4) ||
        pixels_.size() > max_backdrop_pixels || scene.boxes.size() > max_boxes) {
        backdrop.last_use_ = ProjectionUse::deferred;
        return redraw();
    }

    const auto static_geometry = [&](auto& frame) {
        for (std::uint32_t i = 0; i < static_boxes; ++i) {
            if (box_dynamic(scene.boxes[i])) continue;
            frame.submission = i;
            frame.box(scene.boxes[i],0);
        }
        frame.submission = UINT32_MAX-1;
        draw_tiles(frame,scene);
        draw_surface_range(frame,scene,0,static_surfaces);
    };
    using Store = StaticBackdrop::Storage;
    constexpr auto edge = Store::edge;
    constexpr auto tile_pixels = edge*edge;
    const auto columns = (width_+edge-1)/edge;
    auto& metrics = backdrop.metrics_;
    if (data.capacity) {
        metrics.requested_tiles = ((region.right-1)/edge-region.left/edge+1) *
                                  ((region.bottom-1)/edge-region.top/edge+1);
        if (data.policy == BackdropPolicy::shared_bypass && metrics.requested_tiles > data.capacity) {
            ++metrics.capacity_bypasses;
            backdrop.last_use_ = ProjectionUse::bypassed;
            return redraw();
        }
    }
    backdrop.last_use_ = ProjectionUse::reused;
    try {
        if (data.saved != key) {
            const auto start = Clock::now();
            data.saved.reset();
            data.animated.clear();
            for (std::uint32_t i = 0; i < static_boxes; ++i)
                if (box_dynamic(scene.boxes[i])) data.animated.push_back(i);
            if (data.capacity) {
                const auto count = columns*((height_+edge-1)/edge);
                const auto slots = std::min(data.capacity,count);
                data.positions.assign(count,Store::missing);
                data.slots.clear();
                data.slots.reserve(slots);
                data.access = 0;
                data.color.resize(slots*tile_pixels);
                data.depth.resize(slots*tile_pixels);
                data.order.resize(slots*tile_pixels);
            } else {
                data.color.assign(pixels_.size(),background);
                data.depth.assign(pixels_.size(),0.f);
                data.order.assign(pixels_.size(),UINT32_MAX);
                Frame<true> static_frame(width_,height_,data.color,data.depth,scene,state,mode,whole,nullptr,shading);
                static_frame.owners = data.order;
                static_geometry(static_frame);
            }
            data.saved = key;
            metrics.build_ns = elapsed_ns(start,Clock::now());
            backdrop.last_use_ = ProjectionUse::built;
        }
        data.scratch.resize(data.capacity ? region.pixels() : pixels_.size());
    } catch (const std::bad_alloc&) {
        backdrop.last_use_ = ProjectionUse::bypassed;
        return redraw();
    }

    if (data.capacity) {
        std::vector<ProjectedTriangle> commands;
        ProjectionIndex index;
        bool attempted = false, captured = false;
        for (auto ty = region.top/edge; ty <= (region.bottom-1)/edge; ++ty) {
            for (auto tx = region.left/edge; tx <= (region.right-1)/edge; ++tx) {
                const auto tile = ty*columns+tx;
                const PixelRegion area{tx*edge,ty*edge,std::min(width_,(tx+1)*edge),
                                                               std::min(height_,(ty+1)*edge)};
                auto slot = data.positions[tile];
                if (slot == Store::missing) {
                    const auto start = Clock::now();
                    ++metrics.tile_misses;
                    if (!attempted && data.policy != BackdropPolicy::per_tile &&
                        metrics.requested_tiles > 1) {
                        attempted = true;
                        Frame<true> projection(width_,height_,{},{},scene,state,mode,whole,nullptr);
                        projection.capture = &commands;
                        projection.capacity_limit = 32768;
                        ++metrics.static_passes;
                        try {
                            static_geometry(projection);
                            if (!projection.overflow) {
                                index.reset(width_,height_,commands.size());
                                for (std::uint32_t i = 0; i < commands.size(); ++i) {
                                    const auto& t = commands[i];
                                    index.insert(triangle_bounds(t.a,t.b,t.c,width_,height_),i);
                                }
                                captured = true;
                            }
                        } catch (const std::bad_alloc&) {
                            // Per-tile projection can still fill this batch.
                        }
                        metrics.static_faces += projection.work.faces_submitted;
                        metrics.scratch_bytes = commands.capacity()*sizeof(ProjectedTriangle) + index.payload_bytes();
                    }
                    if (data.slots.size() == std::min<std::size_t>(data.capacity,data.positions.size())) {
                        const auto oldest = std::ranges::min_element(data.slots,{},&Store::Slot::last);
                        slot = static_cast<unsigned>(oldest-data.slots.begin());
                        data.positions[oldest->tile] = Store::missing;
                        *oldest = {tile,0};
                        ++metrics.evictions;
                    } else {
                        slot = static_cast<unsigned>(data.slots.size());
                        data.slots.push_back({tile,0});
                    }
                    const auto offset = slot*tile_pixels;
                    auto color = std::span(data.color).subspan(offset,tile_pixels);
                    auto depth = std::span(data.depth).subspan(offset,tile_pixels);
                    auto order = std::span(data.order).subspan(offset,tile_pixels);
                    std::ranges::fill(color,background);
                    std::ranges::fill(depth,0.f);
                    std::ranges::fill(order,UINT32_MAX);
                    Frame<true> frame(width_,height_,color,depth,scene,state,mode,area,nullptr);
                    frame.owners = order;
                    frame.output_stride = edge;
                    frame.output_left = area.left;
                    frame.output_top = area.top;
                    if (captured) {
                        for (const auto id : index.query(area)) {
                            const auto& t = commands[id];
                            frame.submission = t.submission;
                            frame.triangle(t.a,t.b,t.c,t.color,t.texture);
                        }
                    } else {
                        static_geometry(frame);
                        ++metrics.static_passes;
                        metrics.static_faces += frame.work.faces_submitted;
                    }
                    data.positions[tile] = slot;
                    metrics.build_ns += elapsed_ns(start,Clock::now());
                } else ++metrics.tile_hits;
                data.slots[slot].last = ++data.access;
                const auto start = Clock::now();
                const auto left = std::max(area.left,region.left);
                const auto right = std::min(area.right,region.right);
                const auto pitch = region.right-region.left;
                for (auto y = std::max(area.top,region.top); y < std::min(area.bottom,region.bottom); ++y) {
                    const auto src = slot*tile_pixels+(y-area.top)*edge+left-area.left;
                    const auto dst = std::size_t(y)*width_+left;
                    const auto rank = std::size_t(y-region.top)*pitch+left-region.left;
                    std::copy_n(data.color.data()+src,right-left,pixels_.data()+dst);
                    std::copy_n(data.depth.data()+src,right-left,depth_.data()+dst);
                    std::copy_n(data.order.data()+src,right-left,data.scratch.data()+rank);
                }
                metrics.restore_ns += elapsed_ns(start,Clock::now());
            }
        }
        if (metrics.tile_misses) backdrop.last_use_ = ProjectionUse::built;
    } else {
        const auto start = Clock::now();
        restore_rows({data.color.data(),data.depth.data(),data.order.data()},
                     {pixels_.data(),depth_.data(),data.scratch.data()},width_,region.left,region.top,
                     region.right-region.left,region.bottom-region.top);
        metrics.restore_ns = elapsed_ns(start,Clock::now());
    }
    const auto restored = Clock::now();
    Frame<true> moving_frame(width_,height_,pixels_,depth_,scene,state,mode,region,nullptr,shading);
    moving_frame.owners = data.scratch;
    if (data.capacity) moving_frame.owner_stride = region.right-region.left;
    for (const auto index : data.animated) {
        const auto& box = scene.boxes[index];
        moving_frame.submission = index;
        moving_frame.box(box,state);
    }
    for (std::size_t index = static_boxes; index < scene.boxes.size(); ++index) {
        moving_frame.submission = static_cast<std::uint32_t>(index);
        moving_frame.box(scene.boxes[index],state);
    }
    moving_frame.submission = UINT32_MAX-1;
    draw_surface_range(moving_frame,scene,static_surfaces,scene.surfaces.size());
    if (mode == Diagnostic::depth) depth_view(width_,region,state.camera,pixels_,depth_);
    const auto finish = Clock::now();
    backdrop.metrics_.animated_ns = elapsed_ns(restored,finish);
    backdrop.metrics_.restored_pixels = region.pixels();
    last_view_ = shading == ShadingOptions{} ? mode : Diagnostic::visual_error;
    return moving_frame.work;
}

std::size_t Reference::payload_bytes() const {
    std::size_t layer_bytes = 0;
    for (const auto& layer : layers_)
        layer_bytes += layer.pixels.capacity()*sizeof(std::uint32_t)+layer.depth.capacity()*sizeof(float);
    for (const auto& worker : layer_workers_)
        if (worker) layer_bytes += sizeof(LayerWorker);
    return layer_bytes + layer_lighting_.colors.capacity()*sizeof(std::uint32_t) + shading_owners_.capacity()*sizeof(std::uint32_t) + sizeof(Reference) + pixels_.capacity()*sizeof(pixels_[0]) +
           (depth_.capacity()+occlusion_.capacity())*sizeof(float);
}

std::uint64_t image_checksum(std::span<const std::uint32_t> pixels) {
    std::uint64_t hash = 14695981039346656037ull;
    for (auto pixel : pixels) hash = (hash ^ pixel)*1099511628211ull;
    return hash;
}

} // namespace dre::chamber
