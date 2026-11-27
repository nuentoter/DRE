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

namespace dre::chamber {
namespace {

struct Screen { std::int64_t x, y; double inv_z; };
struct ProjectedTriangle { Screen a,b,c; std::uint32_t color; };
struct AnimatedSlot { std::size_t box, before; };
struct ProjectionKey {
    const Scene* scene;
    std::uint64_t revision;
    Camera camera;
    Light moving;
    unsigned width,height;
    Diagnostic mode;
    bool operator==(const ProjectionKey&) const = default;
};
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

PixelRegion triangle_bounds(Screen a, Screen b, Screen c, unsigned width, unsigned height) {
    const auto bound = [](std::int64_t v, unsigned size) {
        return static_cast<unsigned>(std::clamp(v/subpixel,std::int64_t{0},std::int64_t{size-1}));
    };
    return {bound(std::min({a.x,b.x,c.x}),width),bound(std::min({a.y,b.y,c.y}),height),
            bound(std::max({a.x,b.x,c.x}),width)+1,bound(std::max({a.y,b.y,c.y}),height)+1};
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

    Screen project(Vec3 p) const {
        const double nx = std::clamp(p.x/(p.z*view.tx),-1.0,1.0);
        const double ny = std::clamp(p.y/(p.z*view.ty),-1.0,1.0);
        return {std::llround((nx+1)*.5*width*subpixel),
                std::llround((1-ny)*.5*height*subpixel), 1/p.z};
    }

public:
    void triangle(Screen a, Screen b, Screen c, std::uint32_t color) {
        auto area = edge(a,b,c.x,c.y);
        if (!area) return;
        if (area < 0) { std::swap(b,c); area = -area; }
        const auto bounds = triangle_bounds(a,b,c,width,height);
        const auto x0 = std::int64_t(std::max(bounds.left,region.left));
        const auto y0 = std::int64_t(std::max(bounds.top,region.top));
        const auto x1 = std::int64_t(std::min(bounds.right,region.right))-1;
        const auto y1 = std::int64_t(std::min(bounds.bottom,region.bottom))-1;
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
            std::size_t owner_index = 0;
            if constexpr (track_owner) {
                if (output_stride)
                    index = std::size_t(y-output_top)*output_stride+x0-output_left;
                owner_index = owner_stride ? std::size_t(y-region.top)*owner_stride+x0-region.left : index;
            }
            for (auto x = x0; x <= x1; ++x, ++index, e0+=dx[0], e1+=dx[1], e2+=dx[2], ++owner_index) {
                if ((e0+bias[0]) < 0 || (e1+bias[1]) < 0 || (e2+bias[2]) < 0) continue;
                ++work.samples_covered;
                const auto reciprocal = float(e0*z0 + e1*z1 + e2*z2);
                if constexpr (track_owner) {
                    if (reciprocal < depth[index] ||
                        (reciprocal == depth[index] && (reciprocal == 0 || submission >= owners[owner_index]))) continue;
                    owners[owner_index] = submission;
                } else if (reciprocal <= depth[index]) continue;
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
    std::span<std::uint32_t> owners;
    unsigned output_stride = 0, output_left = 0, output_top = 0, owner_stride = 0;
    std::uint32_t submission = 0;
    std::vector<ProjectedTriangle>* capture = nullptr;
    std::size_t capacity_limit = 0;
    bool overflow = false;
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
            if (!capture) triangle(first,second,third,rgb);
            else if (!overflow) {
                if (capture->size() == capacity_limit) overflow = true;
                else {
                    if (capture->size() == capture->capacity())
                        capture->reserve(std::min(capacity_limit,std::max<std::size_t>(64,capture->size()*2)));
                    capture->push_back({first,second,third,rgb});
                }
            }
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

void draw_surfaces(auto& frame, const Scene& scene) {
    for (const auto& tile : scene.tiles) {
        const auto p = tile.center;
        frame.face(Quad{p+Vec3{-.5,0,-.5},p+Vec3{-.5,0,.5},p+Vec3{.5,0,.5},p+Vec3{.5,0,-.5}},
                   p,{0,1,0},tile.color);
    }
    for (const auto& surface : scene.surfaces) {
        const auto& p = surface.vertices;
        frame.face(p,(p[0]+p[1]+p[2])*(1.0/3),surface.normal,surface.color,surface.emissive);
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

Reference::Reference(unsigned w, unsigned h)
    : width_(w), height_(h), pixels_(pixel_count(w,h)), depth_(pixels_.size()) {}

Work Reference::render(const Scene& scene, const State& state, Diagnostic mode, RasterProfile* profile) {
    return render_region(scene,state,{0,0,width_,height_},mode,profile);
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
                            std::uint64_t revision) {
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
    Frame<> frame(width_,height_,pixels_,depth_,scene,state,mode,region,profile);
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
                    if (box.animated) {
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
                    frame.triangle(t.a,t.b,t.c,t.color);
                    ++cursor;
                }
            };
            for (const auto& slot : data.animated) {
                replay_until(slot.before);
                const auto& box = scene.boxes[slot.box];
                frame.box(box,box_yaw(box,state));
            }
            replay_until(data.triangles.size());
        } else frame.work = {};
    }
    if (!admit || cache->last_use_ == ProjectionUse::bypassed) {
        for (const auto& box : scene.boxes) frame.box(box,box_yaw(box,state));
        draw_surfaces(frame,scene);
    }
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
    std::uint64_t access = 0;
    bool force_full = false;
    explicit Storage(unsigned capacity) : capacity(std::min(capacity,512u)) {}
};

StaticBackdrop::StaticBackdrop(unsigned tile_capacity) : storage(std::make_unique<Storage>(tile_capacity)) {}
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
                                       Diagnostic mode, StaticBackdrop& backdrop, std::uint64_t revision) {
    if (region.left > region.right || region.top > region.bottom ||
        region.right > width_ || region.bottom > height_)
        throw std::invalid_argument("render region outside image");
    if (!valid_camera(state.camera)) throw std::invalid_argument("invalid camera");
    auto& data = *backdrop.storage;
    backdrop.metrics_ = {};
    backdrop.last_use_ = ProjectionUse::skipped;
    const ProjectionKey key{&scene,revision,state.camera,state.moving,width_,height_,mode};
    const PixelRegion whole{0,0,width_,height_};
    if (last_view_ != mode || data.force_full || (data.observed && data.observed != key)) region = whole;
    data.observed = key;
    data.force_full = false;
    if (!region.pixels()) return {};
    constexpr unsigned max_backdrop_pixels = 4096*2160;
    constexpr unsigned max_boxes = 8192;
    if (region.pixels() > pixels_.size()/4 || pixels_.size() > max_backdrop_pixels ||
        scene.boxes.size() > max_boxes) {
        backdrop.last_use_ = ProjectionUse::deferred;
        return render_region(scene,state,region,mode);
    }

    const auto static_geometry = [&](auto& frame) {
        for (std::uint32_t i = 0; i < scene.boxes.size(); ++i) {
            if (scene.boxes[i].animated) continue;
            frame.submission = i;
            frame.box(scene.boxes[i],0);
        }
        frame.submission = static_cast<std::uint32_t>(scene.boxes.size());
        draw_surfaces(frame,scene);
    };
    using Store = StaticBackdrop::Storage;
    constexpr auto edge = Store::edge;
    constexpr auto tile_pixels = edge*edge;
    const auto columns = (width_+edge-1)/edge;
    auto& metrics = backdrop.metrics_;
    backdrop.last_use_ = ProjectionUse::reused;
    try {
        if (data.saved != key) {
            const auto start = Clock::now();
            data.saved.reset();
            data.animated.clear();
            for (std::uint32_t i = 0; i < scene.boxes.size(); ++i)
                if (scene.boxes[i].animated) data.animated.push_back(i);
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
                Frame<true> static_frame(width_,height_,data.color,data.depth,scene,state,mode,whole,nullptr);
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
        return render_region(scene,state,region,mode);
    }

    if (data.capacity) {
        for (auto ty = region.top/edge; ty <= (region.bottom-1)/edge; ++ty) {
            for (auto tx = region.left/edge; tx <= (region.right-1)/edge; ++tx) {
                const auto tile = ty*columns+tx;
                const PixelRegion area{tx*edge,ty*edge,std::min(width_,(tx+1)*edge),
                                                               std::min(height_,(ty+1)*edge)};
                auto slot = data.positions[tile];
                if (slot == Store::missing) {
                    const auto start = Clock::now();
                    ++metrics.tile_misses;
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
                    static_geometry(frame);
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
    Frame<true> moving_frame(width_,height_,pixels_,depth_,scene,state,mode,region,nullptr);
    moving_frame.owners = data.scratch;
    if (data.capacity) moving_frame.owner_stride = region.right-region.left;
    for (const auto index : data.animated) {
        const auto& box = scene.boxes[index];
        moving_frame.submission = index;
        moving_frame.box(box,box_yaw(box,state));
    }
    if (mode == Diagnostic::depth) depth_view(width_,region,state.camera,pixels_,depth_);
    const auto finish = Clock::now();
    backdrop.metrics_.animated_ns = elapsed_ns(restored,finish);
    backdrop.metrics_.restored_pixels = region.pixels();
    last_view_ = mode;
    return moving_frame.work;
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
