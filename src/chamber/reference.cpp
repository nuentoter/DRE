#include "dre/chamber/reference.hpp"
#include "view_geometry.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <stdexcept>

namespace dre::chamber {
namespace {

struct Screen { std::int64_t x, y; double inv_z; };
using Quad = std::array<Vec3, 4>;
constexpr auto subpixel = 256;
constexpr std::uint32_t background = 0xff10141cu;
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

    Screen project(Vec3 p) const {
        const double nx = std::clamp(p.x/(p.z*view.tx),-1.0,1.0);
        const double ny = std::clamp(p.y/(p.z*view.ty),-1.0,1.0);
        return {std::llround((nx+1)*.5*width*subpixel),
                std::llround((1-ny)*.5*height*subpixel), 1/p.z};
    }

    void triangle(Screen a, Screen b, Screen c, std::uint32_t color) {
        auto area = edge(a,b,c.x,c.y);
        if (!area) return;
        if (area < 0) { std::swap(b,c); area = -area; }
        const auto bounds = [](std::int64_t v, unsigned size) {
            return std::clamp(v/subpixel, std::int64_t{0}, std::int64_t{size-1});
        };
        const auto x0 = std::max(bounds(std::min({a.x,b.x,c.x}),width),std::int64_t(region.left));
        const auto x1 = std::min(bounds(std::max({a.x,b.x,c.x}),width),std::int64_t(region.right)-1);
        const auto y0 = std::max(bounds(std::min({a.y,b.y,c.y}),height),std::int64_t(region.top));
        const auto y1 = std::min(bounds(std::max({a.y,b.y,c.y}),height),std::int64_t(region.bottom)-1);
        if (x0 > x1 || y0 > y1) return;
        const auto raster_start = profile ? Clock::now() : Clock::time_point{};
        const auto px = x0*subpixel+subpixel/2, py = y0*subpixel+subpixel/2;
        const Screen from[]{b,c,a}, to[]{c,a,b};
        std::int64_t row[3], dx[3], dy[3], bias[3];
        double wire_limit[3]{};
        for (unsigned i = 0; i < 3; ++i) {
            row[i] = edge(from[i],to[i],px,py);
            dx[i] = (from[i].y-to[i].y)*subpixel;
            dy[i] = (to[i].x-from[i].x)*subpixel;
            bias[i] = top_left(from[i],to[i]) ? 0 : -1;
            if (mode == Diagnostic::wireframe)
                wire_limit[i] = subpixel*std::hypot(double(to[i].x-from[i].x),double(to[i].y-from[i].y));
        }
        const double inv_area = 1.0/double(area);
        const double z0 = a.inv_z*inv_area, z1 = b.inv_z*inv_area, z2 = c.inv_z*inv_area;
        ++work.triangles_rasterized;
        work.samples_tested += (x1-x0+1)*(y1-y0+1);
        for (auto y = y0; y <= y1; ++y) {
            auto e0 = row[0], e1 = row[1], e2 = row[2];
            auto index = std::size_t(y)*width+x0;
            for (auto x = x0; x <= x1; ++x, ++index, e0+=dx[0], e1+=dx[1], e2+=dx[2]) {
                if ((e0+bias[0]) < 0 || (e1+bias[1]) < 0 || (e2+bias[2]) < 0) continue;
                ++work.samples_covered;
                const auto reciprocal = float(e0*z0 + e1*z1 + e2*z2);
                if (reciprocal <= depth[index]) continue;
                ++work.depth_writes;
                depth[index] = reciprocal;
                if (mode == Diagnostic::wireframe)
                    pixels[index] = e0 < wire_limit[0] || e1 < wire_limit[1] || e2 < wire_limit[2]
                        ? 0xffc1e8eau : 0xff182129u;
                else pixels[index] = color;
            }
            for (unsigned i = 0; i < 3; ++i) row[i] += dy[i];
        }
        if (profile) profile->raster_ns += elapsed_ns(raster_start,Clock::now());
    }

public:
    Work work;
    Frame(unsigned w, unsigned h, std::span<std::uint32_t> p, std::span<float> d,
          const Scene& scene, const State& state, Diagnostic diagnostic,
          PixelRegion scissor, RasterProfile* phases)
        : width(w), height(h), pixels(p), depth(d), camera(state.camera),
          stationary(scene.stationary), moving(state.moving), locals(scene.lights), mode(diagnostic),
          view(camera,width,height), region(scissor), profile(phases) {}

    void face(std::span<const Vec3> points, Vec3 center, Vec3 normal, Color color, bool emissive = false) {
        ++work.faces_submitted;
        if (dot(camera.position-center,normal) <= 0) { ++work.faces_culled; return; }
        std::array<Vec3, 12> in{}, out{};
        unsigned count = points.size();
        for (unsigned i = 0; i < count; ++i) {
            const auto p = points[i]-camera.position;
            in[i] = view.to_view(p);
        }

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
            std::swap(in,out);
            count = next;
        }
        auto rgb = background;
        if (mode == Diagnostic::shaded)
            rgb = emissive ? 0xff000000u | (std::uint32_t(color.r)<<16) | (std::uint32_t(color.g)<<8) | color.b
                           : shade(color,center,normal,stationary,moving,locals);
        const auto first = project(in[0]);
        auto second = project(in[1]);
        for (unsigned i = 2; i < count; ++i) {
            const auto third = project(in[i]);
            triangle(first,second,third,rgb);
            second = third;
        }
    }

    void box(const Box& box, double angle) {
        const YawRotation rotation(angle);
        std::array<Vec3,8> v;
        for (unsigned i = 0; i < 8; ++i) v[i] = box_corner(box,rotation,i);
        constexpr unsigned indices[6][4]{{0,4,6,2},{1,3,7,5},{0,1,5,4},
                                         {2,6,7,3},{0,2,3,1},{4,5,7,6}};
        constexpr Vec3 normals[]{{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
        for (unsigned f = 0; f < 6; ++f) {
            const auto& i = indices[f];
            face(Quad{v[i[0]],v[i[1]],v[i[2]],v[i[3]]}, (v[i[0]]+v[i[2]])*.5,
                 rotation.apply(normals[f]), box.color, box.emissive);
        }
    }
};

} // namespace

Reference::Reference(unsigned w, unsigned h)
    : width_(w), height_(h), pixels_(pixel_count(w,h)), depth_(pixels_.size()) {}

Work Reference::render(const Scene& scene, const State& state, Diagnostic mode, RasterProfile* profile) {
    return render_region(scene,state,{0,0,width_,height_},mode,profile);
}

Work Reference::render_region(const Scene& scene, const State& state, PixelRegion region,
                              Diagnostic mode, RasterProfile* profile) {
    if (mode != Diagnostic::shaded && mode != Diagnostic::depth && mode != Diagnostic::wireframe)
        throw std::invalid_argument("diagnostic reserved for a future renderer");
    const auto& camera = state.camera;
    if (!(camera.near_z >= .001 && camera.far_z > camera.near_z && std::isfinite(camera.far_z) &&
          camera.vertical_fov > .01 && camera.vertical_fov < 3.0 &&
          std::isfinite(camera.yaw) && std::isfinite(camera.pitch) &&
          std::isfinite(dot(camera.position,camera.position))))
        throw std::invalid_argument("invalid camera");
    if (region.left > region.right || region.top > region.bottom ||
        region.right > width_ || region.bottom > height_)
        throw std::invalid_argument("render region outside image");
    if (profile) *profile = {};
    if (last_view_ != mode) region = {0,0,width_,height_};
    if (!region.pixels()) return {};
    last_view_ = mode;
    const auto clear_start = profile ? Clock::now() : Clock::time_point{};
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
    const auto geometry_start = profile ? Clock::now() : Clock::time_point{};
    Frame frame(width_,height_,pixels_,depth_,scene,state,mode,region,profile);
    for (const auto& box : scene.boxes) frame.box(box,box_yaw(box,state));
    for (const auto& tile : scene.tiles) {
        const auto p = tile.center;
        frame.face(Quad{p+Vec3{-.5,0,-.5},p+Vec3{-.5,0,.5},p+Vec3{.5,0,.5},p+Vec3{.5,0,-.5}},
                   p,{0,1,0},tile.color);
    }
    for (const auto& surface : scene.surfaces) {
        const auto& p = surface.vertices;
        frame.face(p,(p[0]+p[1]+p[2])*(1.0/3),surface.normal,surface.color,surface.emissive);
    }
    const auto diagnostic_start = profile ? Clock::now() : Clock::time_point{};
    if (mode == Diagnostic::depth) {
        for (auto y = region.top; y < region.bottom; ++y) {
            const auto row = std::size_t(y)*width_;
            for (auto x = region.left; x < region.right; ++x) {
                const auto i = row+x;
                const double z = depth_[i] > 0 ? 1.0/depth_[i] : camera.far_z;
                const auto gray = static_cast<std::uint32_t>(255*std::clamp(1-z/camera.far_z,0.0,1.0)+.5);
                pixels_[i] = 0xff000000u | gray*0x010101u;
            }
        }
    }
    if (profile) {
        profile->clear_ns = elapsed_ns(clear_start,geometry_start);
        profile->geometry_ns = elapsed_ns(geometry_start,diagnostic_start)-profile->raster_ns;
        profile->diagnostic_ns = elapsed_ns(diagnostic_start,Clock::now());
    }
    return frame.work;
}

std::size_t Reference::payload_bytes() const {
    return sizeof(Reference) + pixels_.capacity()*sizeof(pixels_[0]) + depth_.capacity()*sizeof(depth_[0]);
}

std::uint64_t image_checksum(std::span<const std::uint32_t> pixels) {
    std::uint64_t hash = 14695981039346656037ull;
    for (auto pixel : pixels) hash = (hash ^ pixel)*1099511628211ull;
    return hash;
}

} // namespace dre::chamber
