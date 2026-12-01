#include "dre/cmr/renderer.hpp"
#include "../chamber/view_geometry.hpp"
#include "dre/core.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <thread>

namespace dre::cmr {
namespace {
double length(Vec3 a) { return std::sqrt(dot(a,a)); }
Vec3 unit(Vec3 a) {
    const auto n=length(a);
    return n>0 ? a*(1/n) : Vec3{0,0,0};
}
Vec3 lower(Vec3 a,Vec3 b) { return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)}; }
Vec3 upper(Vec3 a,Vec3 b) { return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)}; }
bool bounded(Vec3 p,double limit) {
    return std::abs(p.x)<=limit && std::abs(p.y)<=limit && std::abs(p.z)<=limit;
}
std::uint32_t pixel(Vec3 rgb) {
    const auto channel=[](double c){return std::uint32_t(std::clamp(c,0.,255.)+.5);};
    return 0xff000000u | (channel(rgb.x)<<16) | (channel(rgb.y)<<8) | channel(rgb.z);
}
Vec3 heat(double v) {
    v=std::clamp(v,0.,1.);
    return {45+210*v,190-108*v,219-185*v};
}
double milliseconds(Clock::time_point begin) {
    return std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
}
constexpr Vec3 light{-0.398014876084,0.796029752168,-0.455838687989};
constexpr auto no_object=std::size_t(-1);
struct Hit {
    Trace trace;
    std::size_t object=no_object;
};
}

void validate(const Settings& s) {
    if (!(std::isfinite(s.phase) && std::abs(s.speed)<=8 &&
          s.epsilon>=.0001 && s.epsilon<=.05 && s.geodesic_step>=.05 && s.geodesic_step<=1 &&
          s.budget_ms>=0 && s.budget_ms<=100) ||
        s.iterations<8 || s.iterations>256 || s.threads<1 || s.threads>4 ||
        s.geodesic_steps<1 || s.geodesic_steps>256 || s.scene>=scenes().size() ||
        s.repetitions<1 || s.repetitions>32 || s.view>=View::count)
        throw std::invalid_argument("invalid CMR frame settings");
    // Field settings are validated even when the renderer can retain its plan.
    validate(s.field);
}

std::size_t Renderer::build_node(std::size_t first,std::size_t last) {
    const auto index=tree_.size();
    auto lo=fields_[first].lower, hi=fields_[first].upper;
    for (auto i=first+1;i<last;++i) {
        lo=lower(lo,fields_[i].lower);
        hi=upper(hi,fields_[i].upper);
    }
    tree_.push_back({lo,hi,first,last});
    if (last-first<=2) return index;

    const auto span=hi-lo;
    const auto coordinate=[&](const Field& f) {
        const auto p=f.primitive.center;
        if (span.x>=span.y && span.x>=span.z) return p.x;
        return span.y>=span.z ? p.y : p.z;
    };
    const auto middle=first+(last-first)/2;
    std::nth_element(fields_.begin()+first,fields_.begin()+middle,fields_.begin()+last,
                     [&](const Field& a,const Field& b){return coordinate(a)<coordinate(b);});
    const auto left=build_node(first,middle), right=build_node(middle,last);
    // Encode an internal node with reversed child indices.
    tree_[index].left=right;
    tree_[index].right=left;
    return index;
}

Stats Renderer::render(std::span<std::uint32_t> pixels,unsigned width,unsigned height,
                       const chamber::Camera& camera,const Settings& s,double seconds,
                       std::span<float> inverse_depth) {
    const auto begin=Clock::now();
    if (!width || !height || width>4096 || height>4096 || pixels.size()!=std::size_t(width)*height ||
        (!inverse_depth.empty() && inverse_depth.size()!=pixels.size()) ||
        !bounded(camera.position,2000) || !std::isfinite(camera.yaw) || !std::isfinite(camera.pitch) ||
        !(camera.vertical_fov>.01 && camera.vertical_fov<3.1 && camera.near_z>=.001 &&
          camera.far_z>camera.near_z && camera.far_z<=256 && std::abs(seconds)<=1e10))
        throw std::invalid_argument("invalid CMR viewport");
    validate(s);
    const bool temporal=s.field.reduction==Reduction::time || s.field.reduction==Reduction::coupled;
    const double phase=wrap_phase(s.phase+(temporal ? seconds*s.speed : 0));
    auto field_settings=s.field;
    if (s.view==View::base) field_settings.harmonics=false;
    const Key key{field_settings,s.scene,s.repetitions};
    Stats result;
    result.cache_hit=s.cache && key_==key;
    if (!result.cache_hit) {
        if (!key_ || key_->scene!=key.scene || key_->repetitions!=key.repetitions)
            primitives_=make_scene(s.scene,s.repetitions);
        fields_.clear();
        tree_.clear();
        fields_.reserve(primitives_.size());
        tree_.reserve(primitives_.size()*2);
        for (const auto& primitive:primitives_) fields_.push_back(compile(primitive,field_settings));
        build_node(0,fields_.size());
        key_=key;
        result.compile_ms=milliseconds(begin);
    }
    result.scene_bytes=primitives_.capacity()*sizeof(Primitive);
    result.cache_bytes=fields_.capacity()*sizeof(Field)+tree_.capacity()*sizeof(Node);
    const chamber::ViewGeometry view(camera,width,height);
    // The largest scene is bounded. Storage is reused inside each frame and
    // per-ray work depends on the visible field and BVH, not scene capacity.
    if (!s.lod || s.budget_ms==0) budget_scale_=1;
    else if (prior_ms_>0) {
        const double ratio=std::clamp(s.budget_ms/prior_ms_,.5,1.5);
        budget_scale_=std::clamp(budget_scale_*(1+.08*(ratio-1)),.25,1.);
    }
    detail_.clear();
    detail_.reserve(fields_.size());
    for (auto& f:fields_) {
        if (f.primitive.spins) {
            const auto angle=wrap_phase(f.primitive.yaw+seconds*s.speed);
            f.yaw_sine=std::sin(angle);
            f.yaw_cosine=std::cos(angle);
        }
        result.harmonics=std::max(result.harmonics,f.count);
        double count=f.count;
        if (s.lod && dot(f.wave,f.wave)>0) {
            const double depth=std::max(.2,dot(f.primitive.center-camera.position,view.forward));
            const double pixels_per_unit=height/(2*view.ty*depth);
            const double wave=length(f.wave)*std::max({f.inverse_scale.x,f.inverse_scale.y,f.inverse_scale.z});
            count=std::min(count,pixels_per_unit*(s.finer_lod ? 2.4 : 1.2)*budget_scale_/wave);
        }
        f.phase_folded=false;
        if (s.compiled && s.fold_phase && count>0 && dot(f.wave,f.wave)==0) {
            f.folded_contribution=evaluate(f,f.primitive.center,phase,count).contribution;
            f.phase_folded=true;
            ++result.field_evaluations;
        }
        detail_.push_back(trace_detail(f,count,s.active_bound));
        result.max_lod=std::max(result.max_lod,static_cast<unsigned>(std::ceil(count)));
    }

    const PhaseTable* table=nullptr;
    if (s.phase_table && s.compiled && result.harmonics) {
        if (!phase_table_ || phase_table_->harmonics()!=result.harmonics) {
            const auto build_start=Clock::now();
            phase_table_=std::make_unique<PhaseTable>(result.harmonics);
            result.compile_ms+=milliseconds(build_start);
        }
        table=phase_table_.get();
    }
    if (phase_table_) result.cache_bytes+=sizeof(PhaseTable);
    result.cache_bytes+=detail_.capacity()*sizeof(TraceDetail);
    const auto render_begin=Clock::now();
    const auto query=[&](const Ray& ray,double near,double far,std::size_t skip,Stats& stats) {
        Hit best;
        const bool straight_primary=skip==no_object && !s.geodesic;
        const auto walk=[&](const auto& self,std::size_t i,double first,double last) -> void {
            const auto& node=tree_[i];
            if (best.trace.hit) last=std::min(last,best.trace.distance);
            if (!interval(ray,node.lower,node.upper,first,last)) return;
            if (node.left>node.right) {
                self(self,node.right,first,last);
                self(self,node.left,first,last);
                return;
            }
            for (auto index=node.left;index<node.right;++index) {
                if (index==skip) continue;
                const auto hit=intersect(fields_[index],ray,first,last,phase,detail_[index],
                                         s.iterations,s.epsilon,s.compiled,s.local_trace,
                                         s.grazing_retry && straight_primary,
                                         s.refine_contacts && straight_primary ? ContactMode::refine : ContactMode::residual,table);
                stats.field_evaluations+=hit.evaluations;
                stats.exhausted+=hit.exhausted;
                stats.phase_steps+=hit.phase_steps;
                stats.retries+=hit.retried;
                stats.recovered_queries+=hit.retried && hit.hit && !hit.contact_fallback;
                stats.contact_fallbacks+=hit.contact_fallback;
                if (hit.hit && (!best.trace.hit || hit.distance<best.trace.distance)) {
                    best={hit,index};
                    last=hit.distance;
                }
            }
        };
        walk(walk,0,near,far);
        return best;
    };
    const auto draw_rows=[&](unsigned y0,unsigned y1,Stats& stats) {
        const Vec3 toward_light=unit(light);
        for (unsigned y=y0;y<y1;++y) {
            const auto row=view.forward+view.up*(view.ty*(1-2*(y+.5)/height));
            for (unsigned x=0;x<width;++x) {
                const auto index=std::size_t(y)*width+x;
                auto& out=pixels[index];
                if (!inverse_depth.empty()) inverse_depth[index]=0;
                Ray ray{camera.position,unit(row+view.right*(view.tx*(2*(x+.5)/width-1)))};
                const auto evaluations=stats.field_evaluations;
                ++stats.rays;
                const double cosine=dot(view.forward,ray.direction);
                const double near=camera.near_z/cosine, far=camera.far_z/cosine;
                Hit hit;
                if (!s.geodesic) hit=query(ray,near,far,no_object,stats);
                else {
                    const auto curve_begin=Clock::now();
                    ray.origin=ray.origin+ray.direction*near;
                    double remaining=far-near;
                    // Piecewise-linear approximation to the ray equation for
                    // a conformal metric with log index .12*sin(x*.55).
                    for (unsigned step=0;step<s.geodesic_steps && remaining>0;++step) {
                        const double dt=std::min(s.geodesic_step,remaining);
                        const Vec3 grad{.066*std::cos(.55*ray.origin.x),0,0};
                        const auto bend=grad-ray.direction*dot(grad,ray.direction);
                        const Ray segment{ray.origin,unit(ray.direction+bend*(.5*dt))};
                        ++stats.geodesic_segments;
                        hit=query(segment,0,dt,no_object,stats);
                        if (hit.trace.hit) {
                            ray=segment;
                            break;
                        }
                        ray.origin=segment.origin+segment.direction*dt;
                        ray.direction=unit(ray.direction+bend*dt);
                        remaining-=dt;
                    }
                    stats.curve_worker_ms+=milliseconds(curve_begin);
                }

                Vec3 rgb{15,24,38};
                if (hit.trace.hit) {
                    const auto& field=fields_[hit.object];
                    const auto point=ray.origin+ray.direction*hit.trace.distance;
                    const auto count=detail_[hit.object].count;
                    if (!inverse_depth.empty()) {
                        const double depth=dot(point-camera.position,view.forward);
                        if (depth>0) inverse_depth[index]=float(1/depth);
                    }
                    const auto sample=evaluate(field,point,phase,count,s.analytic,s.compiled);
                    ++stats.field_evaluations;
                    ++stats.hits;
                    stats.max_residual=std::max(stats.max_residual,std::abs(sample.value));
                    auto normal=unit(sample.gradient);
                    if (!s.analytic) {
                        const auto value=[&](Vec3 d){return evaluate(field,point+d,phase,count,false,s.compiled).value;};
                        constexpr Vec3 dx{.0005,0,0},dy{0,.0005,0},dz{0,0,.0005};
                        normal=unit({value(dx)-value(dx*(-1)),value(dy)-value(dy*(-1)),value(dz)-value(dz*(-1))});
                        stats.field_evaluations+=6;
                    }
                    const auto color=field.primitive.color;
                    const Vec3 base{double(color.r),double(color.g),double(color.b)};
                    double contribution=sample.contribution;
                    if (s.material && !s.shared_sample) {
                        contribution=evaluate(field,point,phase,count,false,s.compiled).contribution;
                        ++stats.field_evaluations;
                    }
                    const double signal=std::clamp(contribution*5,-1.,1.);
                    const auto material=s.material ? base*(1+.37*signal)+Vec3{11,-4,15}*signal : base;
                    switch (s.view) {
                        case View::base:
                        case View::shaded: {
                            double diffuse=std::max(0.,dot(normal,toward_light));
                            const auto halfway=unit(toward_light-ray.direction);
                            const auto specular=std::pow(std::max(0.,dot(normal,halfway)),s.material ? 23+14*signal : 23);
                            double visibility=1;
                            if (s.shadows && diffuse>0) {
                                const Ray shadow{point+normal*(4*s.epsilon),toward_light};
                                if (query(shadow,0,40,hit.object,stats).trace.hit) visibility=.2;
                            }
                            rgb=material*(.27+.69*diffuse*visibility)+Vec3{36,39,44}*(specular*visibility);
                            break;
                        }
                        case View::phase: rgb=heat(wrap_phase(sample.phase)/6.283185307179586); break;
                        case View::harmonic: rgb=heat(.5+.5*signal); break;
                        case View::normals: rgb=(normal+Vec3{1,1,1})*127.5; break;
                        case View::materials: rgb=material; break;
                        case View::metric: rgb=Vec3{115,115,115}+
                            Vec3{1-field.inverse_scale.x,1-field.inverse_scale.y,1-field.inverse_scale.z}*100; break;
                        case View::coupling: rgb=heat(field.primitive.harmonics>0 &&
                            s.field.reduction==Reduction::coupled ? std::abs(s.field.coupling*dot(s.field.axis,normal))*.5 : 0); break;
                        case View::lod: rgb=heat(result.harmonics ? count/result.harmonics : 0); break;
                        case View::cache: rgb=result.cache_hit ? Vec3{57,211,156} : Vec3{224,125,58}; break;
                        case View::iterations: rgb=heat(double(hit.trace.evaluations)/s.iterations); break;
                        case View::residual: rgb=heat(std::abs(sample.value)/s.epsilon); break;
                        case View::bounds:
                        case View::count: break;
                    }
                }
                if (s.view==View::bounds) {
                    double a=near,b=far;
                    if (interval(ray,tree_[0].lower,tree_[0].upper,a,b))
                        rgb=hit.trace.hit ? Vec3{30,82,88} : Vec3{47,132,172};
                    for (const auto& f:fields_) {
                        if (f.primitive.harmonics==0) continue;
                        a=near;
                        b=far;
                        if (interval(ray,f.lower,f.upper,a,b)) rgb={189,123,64};
                    }
                }
                stats.max_evaluations=std::max(stats.max_evaluations,stats.field_evaluations-evaluations);
                out=pixel(rgb);
            }
        }
    };
    const auto threads=std::min(s.threads,height);
    std::array<Stats,4> samples{};
    std::array<std::jthread,3> workers;
    for (unsigned i=1;i<threads;++i)
        workers[i-1]=std::jthread(draw_rows,height*i/threads,height*(i+1)/threads,std::ref(samples[i]));
    draw_rows(0,height/threads,samples[0]);
    for (unsigned i=1;i<threads;++i) workers[i-1].join();
    for (unsigned i=0;i<threads;++i) {
        const auto& row=samples[i];
        result.rays+=row.rays;
        result.field_evaluations+=row.field_evaluations;
        result.max_evaluations=std::max(result.max_evaluations,row.max_evaluations);
        result.hits+=row.hits;
        result.exhausted+=row.exhausted;
        result.phase_steps+=row.phase_steps;
        result.retries+=row.retries;
        result.recovered_queries+=row.recovered_queries;
        result.contact_fallbacks+=row.contact_fallbacks;
        result.geodesic_segments+=row.geodesic_segments;
        result.curve_worker_ms+=row.curve_worker_ms;
        result.max_residual=std::max(result.max_residual,row.max_residual);
    }
    result.render_ms=milliseconds(render_begin);
    prior_ms_=result.render_ms;
    if (!s.cache) key_.reset();
    return result;
}

} // namespace dre::cmr
