#pragma once

#include "dre/cmr/field.hpp"
#include "dre/core.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string_view>
#include <sys/utsname.h>
#include <vector>

namespace dre::cmr::audit {

inline constexpr double epsilon=.002;

struct Fixture {
    Ray ray;
    double phase;
    std::optional<double> crossing;
    bool uncertain;
};

// Uniform samples and bisection give a separate numerical check. A sign
// change brackets a crossing. Agreement between grids cannot certify misses.
inline std::optional<double> crossing(const Field& f,const Ray& ray,double phase,unsigned divisions) {
    double lo=0,hi=8;
    if (!interval(ray,f.lower,f.upper,lo,hi)) return {};
    const auto sample=[&](double t) { return evaluate(f,ray.origin+ray.direction*t,phase,f.count).value; };
    double previous_t=lo, previous=sample(lo);
    for (unsigned i=1;i<=divisions;++i) {
        const auto t=lo+(hi-lo)*i/divisions;
        const auto value=sample(t);
        if ((previous<=0)!=(value<=0)) {
            auto a=previous_t,b=t;
            for (unsigned step=0;step<24;++step) {
                const auto m=(a+b)*.5;
                if ((sample(m)<=0)==(previous<=0)) a=m;
                else b=m;
            }
            return (a+b)*.5;
        }
        previous_t=t;
        previous=value;
    }
    return {};
}

inline void run(unsigned width,unsigned height,unsigned frames,unsigned warmup,std::string_view build) {
    const auto machine=hardware();
    utsname system{};
    uname(&system);
    std::cout<<"shape,mode,width,height,passes,warmup,rays,reference_crossings,reference_uncertain,"
                "false_hits,missed_crossings,mean_depth_error,max_depth_error,exhausted,fallbacks,field_evals,"
                "median_ms,p95_ms,p99_ms,fixture_bytes,checksum,cpu,compiler,os,build\n"<<std::setprecision(10);
    for (const auto shape:{Shape::sphere,Shape::box}) {
        Primitive primitive;
        primitive.shape=shape;
        primitive.yaw=.38;
        FieldSettings settings;
        settings.count=24;
        settings.frequency=3;
        settings.spatial=6;
        settings.deformation=.38;
        const auto field=compile(primitive,settings);
        const auto detail=trace_detail(field,field.count,false);
        std::vector<Fixture> rays;
        std::size_t reference_hits=0, uncertain=0;
        for (const auto phase:{.19,.91}) for (unsigned y=0;y<height;++y) for (unsigned x=0;x<width;++x) {
            const Vec3 d{.47*(2*(x+.5)/width-1),.40*(2*(y+.5)/height-1),1};
            const Ray ray{{.16,.11,-4},d*(1/std::sqrt(dot(d,d)))};
            const auto coarse=crossing(field,ray,phase,512), fine=crossing(field,ray,phase,2048);
            const bool disagreement=bool(coarse)!=bool(fine) || (fine && std::abs(*fine-*coarse)>1e-6);
            uncertain+=disagreement;
            reference_hits+=fine.has_value() && !disagreement;
            rays.push_back({ray,phase,fine,disagreement});
        }

        constexpr std::string_view labels[]{"64_steps","grazing_retry","slope_contact","refine_contact"};
        std::vector<Trace> traces(rays.size());
        for (unsigned mode=0;mode<std::size(labels);++mode) {
            const auto render=[&] {
                for (std::size_t i=0;i<rays.size();++i) {
                    const auto& r=rays[i];
                    traces[i]=intersect(field,r.ray,0,8,r.phase,detail,64,epsilon,true,false,mode>0,
                        mode==3 ? ContactMode::refine : mode==2 ? ContactMode::slope : ContactMode::residual);
                }
            };
            for (unsigned i=0;i<warmup;++i) render();
            std::vector<double> times;
            std::uint64_t checksum=0;
            for (unsigned i=0;i<frames;++i) {
                const auto start=Clock::now();
                render();
                times.push_back(std::chrono::duration<double,std::milli>(Clock::now()-start).count());
                for (const auto& t:traces) checksum=checksum*1099511628211ull+
                    std::uint64_t(t.hit ? t.distance*1e7 : 0)+t.evaluations;
            }
            double sum=0, maximum=0;
            std::size_t false_hits=0, missed=0, comparable=0, exhausted=0, fallbacks=0, evaluations=0;
            for (std::size_t i=0;i<rays.size();++i) {
                const auto& r=rays[i];
                const auto& t=traces[i];
                exhausted+=t.exhausted;
                fallbacks+=t.contact_fallback;
                evaluations+=t.evaluations;
                if (r.uncertain) continue;
                false_hits+=t.hit && !r.crossing;
                missed+=!t.hit && r.crossing;
                if (t.hit && r.crossing) {
                    const auto error=std::abs(t.distance-*r.crossing);
                    sum+=error;
                    maximum=std::max(maximum,error);
                    ++comparable;
                }
            }
            std::cout<<(shape==Shape::sphere ? "sphere" : "box")<<','<<labels[mode]<<','<<width<<','<<height
                <<','<<frames<<','<<warmup<<','<<rays.size()<<','<<reference_hits<<','<<uncertain
                <<','<<false_hits<<','<<missed<<','<<(comparable ? sum/comparable : 0)<<','<<maximum
                <<','<<exhausted<<','<<fallbacks<<','<<evaluations<<','<<percentile(times,.5)<<','<<percentile(times,.95)
                <<','<<percentile(times,.99)<<','<<rays.capacity()*sizeof(Fixture)+traces.capacity()*sizeof(Trace)
                <<','<<checksum<<','<<std::quoted(machine.cpu)<<','<<std::quoted(__VERSION__)<<','
                <<std::quoted(std::string(system.sysname)+" "+system.release)<<','<<build<<'\n';
        }
    }
}

} // namespace dre::cmr::audit
