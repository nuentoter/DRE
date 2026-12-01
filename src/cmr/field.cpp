#include "dre/cmr/field.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <stdexcept>

namespace dre::cmr {
namespace {
constexpr double turn = 2*std::numbers::pi;
const auto coefficients = [] {
    std::array<Harmonic,32> table{};
    for (unsigned i=0;i<table.size();++i) {
        const double n=i+1, offset=.73*n*n;
        table[i]={std::cos(offset)/(n*n),-std::sin(offset)/(n*n)};
    }
    return table;
}();
double norm(Vec3 v) { return std::sqrt(dot(v,v)); }
Vec3 product(Vec3 a,Vec3 b) { return {a.x*b.x,a.y*b.y,a.z*b.z}; }
Vec3 absolute(Vec3 v) { return {std::abs(v.x),std::abs(v.y),std::abs(v.z)}; }
bool within(Vec3 v,double lo,double hi) {
    return v.x>=lo && v.x<=hi && v.y>=lo && v.y<=hi && v.z>=lo && v.z<=hi;
}
Vec3 scales(const FieldSettings& s) {
    if (!(s.deformation>=-1 && s.deformation<=1 && s.radius>=.25 && s.radius<=4 &&
          s.coupling>=-2 && s.coupling<=2 && within(s.axis,-2,2)))
        throw std::invalid_argument("invalid CMR metric");
    const double d=s.metric ? s.deformation : 0;
    return {1+.55*d,1+.2*d,1-.45*d};
}
Vec3 to_local(const Field& f,Vec3 p) {
    return product(f.inverse_scale,{
        f.yaw_cosine*p.x-f.yaw_sine*p.z,p.y,
        f.yaw_sine*p.x+f.yaw_cosine*p.z});
}
Vec3 world_gradient(const Field& f,Vec3 v) {
    v = product(f.inverse_scale,v);
    return {f.yaw_cosine*v.x+f.yaw_sine*v.z,v.y,-f.yaw_sine*v.x+f.yaw_cosine*v.z};
}
} // namespace

PhaseTable::PhaseTable(unsigned harmonics): harmonics_(harmonics) {
    if (harmonics==0 || harmonics>coefficients.size())
        throw std::invalid_argument("invalid CMR phase table size");
    for (unsigned i=0;i<cells;++i) {
        const double phase=turn*i/cells;
        for (unsigned k=0;k<harmonics_;++k) {
            const auto angle=(k+1)*phase;
            const auto h=coefficients[k];
            values_[i]+=h.cosine*std::cos(angle)+h.sine*std::sin(angle);
        }
    }
    values_[cells]=values_[0];
}

double PhaseTable::error_bound() const {
    // Each normalized harmonic contributes at most one to |H''|.
    // Include headroom for evaluation and phase reduction rounding.
    constexpr double interval=turn/cells;
    return harmonics_*interval*interval/8+1e-9;
}

std::optional<double> PhaseTable::lookup(double phase) const {
    if (!(std::abs(phase)<=65536)) return {};
    const double coordinate=phase*(cells/turn);
    const double whole=std::floor(coordinate);
    const unsigned cell=static_cast<unsigned>(static_cast<int>(whole))&(cells-1);
    return std::lerp(values_[cell],values_[cell+1],coordinate-whole);
}

double wrap_phase(double angle) {
    if (!std::isfinite(angle)) throw std::invalid_argument("non-finite CMR phase");
    const double phase=std::fmod(angle,turn);
    return phase<0 ? phase+turn : phase;
}

double metric_length_squared(const FieldSettings& s,Vec3 displacement,double phase_step) {
    const auto scale=scales(s);
    if (!within(displacement,-1e100,1e100) || !(std::abs(phase_step)<=1e100))
        throw std::invalid_argument("non-finite or out-of-range CMR displacement");
    const Vec3 q{displacement.x/scale.x,displacement.y/scale.y,displacement.z/scale.z};
    const double compact=s.radius*(phase_step+s.coupling*dot(s.axis,displacement));
    return dot(q,q)+compact*compact;
}

void validate(const FieldSettings& s) {
    scales(s);
    if (!(s.amplitude>=0 && s.amplitude<=.5 && s.spatial>=0 && s.spatial<=12) ||
        s.count>32 || s.frequency<1 || s.frequency>8 ||
        static_cast<unsigned>(s.reduction)>static_cast<unsigned>(Reduction::coupled))
        throw std::invalid_argument("invalid CMR field");
}

Field compile(const Primitive& p,const FieldSettings& s) {
    validate(s);
    const auto scale=scales(s);
    if (!within(p.center,-10000,10000) || !within(p.half,.01,100) ||
        !within(p.direction,-4,4) || !(std::abs(p.yaw)<=turn) ||
        !(p.harmonics>=0 && p.harmonics<=1) ||
        static_cast<unsigned>(p.shape)>static_cast<unsigned>(Shape::box))
        throw std::invalid_argument("invalid CMR primitive");
    Field f{};
    f.primitive=p;
    f.frequency=s.frequency;
    // Architectural primitives with zero harmonic weight remain reference geometry.
    f.inverse_scale=p.harmonics>0 ? Vec3{1/scale.x,1/scale.y,1/scale.z} : Vec3{1,1,1};
    f.yaw_sine=std::sin(p.yaw);
    f.yaw_cosine=std::cos(p.yaw);
    const bool spatial=s.reduction==Reduction::spatial || s.reduction==Reduction::truncated ||
                       s.reduction==Reduction::coupled;
    if (spatial) f.wave=p.direction*s.spatial;
    if (s.reduction==Reduction::coupled) f.wave=f.wave+s.axis*(s.coupling/s.radius);
    f.wave=f.wave*double(s.frequency);
    if (s.harmonics && s.reduction!=Reduction::average && s.amplitude*p.harmonics>0)
        f.count=s.reduction==Reduction::truncated ? std::min(2u,s.count) : s.count;

    f.amplitude=s.amplitude*p.harmonics;
    double margin=0, derivative=0;
    for (unsigned i=0;i<f.count;++i) {
        const double n=i+1;
        const double amplitude=f.amplitude/(n*n);
        margin+=amplitude;
        derivative+=n*amplitude;
    }
    const auto base_extent=p.shape==Shape::sphere ? Vec3{p.half.x,p.half.x,p.half.x} : p.half;
    const auto extent=product(base_extent+Vec3{margin,margin,margin},
                              {1/f.inverse_scale.x,1/f.inverse_scale.y,1/f.inverse_scale.z});
    const double c=std::abs(f.yaw_cosine), t=std::abs(f.yaw_sine);
    const double spin_radius=std::hypot(extent.x,extent.z);
    const Vec3 box=p.spins ? Vec3{spin_radius,extent.y,spin_radius}
                           : Vec3{c*extent.x+t*extent.z,extent.y,t*extent.x+c*extent.z};
    const Vec3 roundoff{1e-8,1e-8,1e-8};
    f.lower=p.center-box-roundoff;
    f.upper=p.center+box+roundoff;
    f.harmonic_derivative=derivative;
    f.lipschitz=(1+derivative*norm(f.wave))*std::max({f.inverse_scale.x,f.inverse_scale.y,f.inverse_scale.z});
    return f;
}

namespace {
template<bool gradient>
Sample evaluate_local(const Field& f,Vec3 q,double phase,double count,bool compiled) {
    Sample sample;
    if (f.primitive.shape==Shape::sphere) {
        const double length=norm(q);
        sample.value=length-f.primitive.half.x;
        if (gradient && length>0) sample.gradient=q*(1/length);
    } else {
        const auto edge=absolute(q)-f.primitive.half;
        const Vec3 outside{std::max(0.,edge.x),std::max(0.,edge.y),std::max(0.,edge.z)};
        const double length=norm(outside);
        sample.value=length+std::min(0.,std::max({edge.x,edge.y,edge.z}));
        if (gradient) {
            const Vec3 sign{q.x<0 ? -1. : 1.,q.y<0 ? -1. : 1.,q.z<0 ? -1. : 1.};
            if (length>0) sample.gradient=product(outside,sign)*(1/length);
            else if (edge.x>=edge.y && edge.x>=edge.z) sample.gradient={sign.x,0,0};
            else if (edge.y>=edge.z) sample.gradient={0,sign.y,0};
            else sample.gradient={0,0,sign.z};
        }
    }
    sample.phase=f.frequency*phase+dot(f.wave,q);
    if (count>0 && f.phase_folded) {
        sample.contribution=f.folded_contribution;
        sample.value+=sample.contribution;
    } else if (count>0) {
        const double c=compiled ? std::cos(sample.phase) : 0;
        const double s=compiled ? std::sin(sample.phase) : 0;
        double cn=c,sn=s, derivative=0;
        for (unsigned i=0;i<count;++i) {
            if (!compiled) {
                cn=std::cos((i+1)*sample.phase);
                sn=std::sin((i+1)*sample.phase);
            }
            const double weight=std::min(1.,count-i);
            const auto h=coefficients[i];
            sample.contribution+=weight*(h.cosine*cn+h.sine*sn);
            if constexpr (gradient) derivative+=weight*(i+1)*(h.sine*cn-h.cosine*sn);
            const double next=cn*c-sn*s;
            sn=sn*c+cn*s;
            cn=next;
        }
        sample.contribution*=f.amplitude;
        sample.value+=sample.contribution;
        sample.gradient=sample.gradient+f.wave*(derivative*f.amplitude);
    }
    if constexpr (gradient) sample.gradient=world_gradient(f,sample.gradient);
    return sample;
}
} // namespace

Sample evaluate(const Field& f,Vec3 point,double phase,double count,bool gradient,bool compiled) {
    const auto q=to_local(f,point-f.primitive.center);
    count=std::clamp(count,0.,double(f.count));
    return gradient ? evaluate_local<true>(f,q,phase,count,compiled)
                    : evaluate_local<false>(f,q,phase,count,compiled);
}

bool interval(const Ray& ray,Vec3 lower,Vec3 upper,double& first,double& last) {
    const double position[]{ray.origin.x,ray.origin.y,ray.origin.z};
    const double direction[]{ray.direction.x,ray.direction.y,ray.direction.z};
    const double lo[]{lower.x,lower.y,lower.z}, hi[]{upper.x,upper.y,upper.z};
    for (unsigned i=0;i<3;++i) {
        if (direction[i]==0) {
            if (position[i]<lo[i] || position[i]>hi[i]) return false;
            continue;
        }
        double a=(lo[i]-position[i])/direction[i], b=(hi[i]-position[i])/direction[i];
        if (a>b) std::swap(a,b);
        first=std::max(first,a);
        last=std::min(last,b);
        if (first>last) return false;
    }
    return true;
}

TraceDetail trace_detail(const Field& f,double count,bool active_bound) {
    if (!std::isfinite(count)) throw std::invalid_argument("invalid CMR harmonic count");
    count=std::clamp(count,0.,double(f.count));
    if (!active_bound || count==f.count) return {count,f.harmonic_derivative};

    double derivative=0;
    for (unsigned i=0;i<count;++i) {
        const double n=i+1;
        derivative+=std::min(1.,count-i)*n*(f.amplitude/(n*n));
    }
    return {count,derivative};
}

Trace intersect(const Field& f,const Ray& ray,double first,double last,double phase,
                double count,unsigned iterations,double epsilon,bool compiled,bool local_trace) {
    return intersect(f,ray,first,last,phase,trace_detail(f,count,false),iterations,epsilon,compiled,local_trace);
}

Trace intersect(const Field& f,const Ray& ray,double first,double last,double phase,
                TraceDetail detail,unsigned iterations,double epsilon,bool compiled,bool local_trace,bool retry,ContactMode contact,const PhaseTable* phase_table) {
    if (!(first<=last && first>=0 && std::isfinite(last) && epsilon>0 && epsilon<=.1) ||
        !std::isfinite(phase) || !within(ray.origin,-1e100,1e100) ||
        !(std::abs(dot(ray.direction,ray.direction)-1)<1e-8))
        throw std::invalid_argument("invalid CMR ray interval");
    Trace hit;
    const double count=detail.count;
    if (!interval(ray,f.lower,f.upper,first,last)) return hit;

    // A polynomial or slab intersection is exact for undeformed phase slices
    // with zero harmonics. A sphere with constant phase stays an ellipsoid.
    const Ray local{to_local(f,ray.origin-f.primitive.center),to_local(f,ray.direction)};
    if (compiled && (count==0 || (f.primitive.shape==Shape::sphere && dot(f.wave,f.wave)==0))) {
        double a=-100000,b=100000;
        if (f.primitive.shape==Shape::sphere) {
            const auto offset=f.phase_folded ? f.folded_contribution :
                count ? evaluate(f,f.primitive.center,phase,count).contribution : 0.;
            hit.evaluations=count>0 && !f.phase_folded;
            const double radius=f.primitive.half.x-offset;
            if (radius<0) return hit;
            const auto uu=dot(local.direction,local.direction);
            const auto uv=dot(local.origin,local.direction);
            const auto cross_term=uv*uv-uu*(dot(local.origin,local.origin)-radius*radius);
            if (cross_term<0) return hit;
            const auto delta=std::sqrt(cross_term);
            a=(-uv-delta)/uu;
            b=(-uv+delta)/uu;
        } else {
            if (!interval(local,f.primitive.half*(-1),f.primitive.half,a,b)) return hit;
        }
        hit.distance=a>=first ? a : b;
        hit.hit=hit.distance>=first && hit.distance<=last;
        return hit;
    }

    const auto speed=norm(local.direction);
    // The base field is 1-Lipschitz in local space. The harmonic
    // part contributes at most the active derivative budget times phase speed.
    const double bound=(1+1e-12)*std::min(f.lipschitz,
        speed+detail.harmonic_derivative*std::abs(dot(f.wave,local.direction)));
    const bool can_lookup=phase_table && count==phase_table->harmonics() && !f.phase_folded;
    const double table_error=can_lookup ? f.amplitude*phase_table->error_bound()+1e-12 : 0;
    struct Contact { double distance,residual; };
    std::optional<Contact> fallback;
    const auto march=[&]<bool local_samples>() {
        auto distance=first;
        // Only rays that reach the ordinary limit consume the extra budget.
        // Keep the next conservative sample instead of revisiting the ray.
        const auto sample=[&] {
            Vec3 point;
            if constexpr (local_samples) point=local.origin+local.direction*distance;
            else point=to_local(f,ray.origin+ray.direction*distance-f.primitive.center);
            ++hit.evaluations;
            const auto advance=[&](double residual) {
                const double next=distance+.999*residual/bound;
                if (next>last) return false;
                if (!(next>distance)) {
                    hit.exhausted=true;
                    return false;
                }
                distance=next;
                return true;
            };
            if (can_lookup) {
                const auto base=evaluate_local<false>(f,point,phase,0,compiled);
                if (const auto harmonic=phase_table->lookup(base.phase)) {
                    const double lower=std::abs(base.value+f.amplitude*(*harmonic))-table_error;
                    if (lower>epsilon) {
                        ++hit.phase_steps;
                        return advance(lower);
                    }
                }
            }
            const double residual=std::abs(evaluate_local<false>(f,point,phase,count,compiled).value);
            double tolerance=epsilon;
            if (contact==ContactMode::refine && residual<=epsilon && !fallback)
                fallback=Contact{distance,residual};
            if (contact!=ContactMode::residual && residual<=epsilon && residual>epsilon*.125) {
                const auto slope=evaluate_local<true>(f,point,phase,count,compiled).gradient;
                ++hit.evaluations;
                tolerance=epsilon*std::clamp(std::abs(dot(slope,ray.direction)),.125,1.);
            }
            if (residual<=tolerance) {
                hit.hit=true;
                hit.distance=distance;
                hit.residual=residual;
                return false;
            }
            return advance(residual);
        };
        for (unsigned i=0;i<iterations;++i)
            if (!sample()) return;
        if (retry) {
            hit.retried=true;
            for (unsigned i=0;i<96;++i)
                if (!sample()) return;
        }
        hit.exhausted=true;
    };
    if (local_trace) march.template operator()<true>();
    else march.template operator()<false>();
    if (!hit.hit && fallback) {
        hit.hit=true;
        hit.exhausted=false;
        hit.distance=fallback->distance;
        hit.residual=fallback->residual;
        hit.contact_fallback=true;
    }
    return hit;
}

} // namespace dre::cmr
