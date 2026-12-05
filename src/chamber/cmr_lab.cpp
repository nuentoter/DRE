#include "cmr_lab.hpp"
#include "overlay.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <filesystem>
#include <locale>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace dre::chamber {
namespace {
constexpr double turn=2*std::numbers::pi;
constexpr int panel_w=310, start_y=47, row_h=14;
constexpr std::string_view pages[]{"ENGINE","PHASE","METRIC","RENDER"};
constexpr unsigned row_counts[]{10,10,10,10};
constexpr std::string_view reductions[]{"FIXED","SPATIAL","TIME","AVERAGE","TRUNCATED","COUPLED"};
constexpr std::string_view views[]{"SHADED","BASE FIELD","PHASE","HARMONIC","NORMALS","MATERIAL",
    "METRIC","COUPLING","LOD","CACHE","ITERATIONS","RESIDUAL","BOUNDS"};
static_assert(std::size(views)==unsigned(cmr::View::count));
bool contains(SDL_Rect rect,int x,int y) {
    const SDL_Point point{x,y};
    return SDL_PointInRect(&point,&rect);
}
SDL_Rect tab(unsigned i) { return {8+75*int(i),30,72,15}; }
SDL_Rect row_rect(unsigned i) { return {8,start_y+row_h*int(i),298,row_h-1}; }
std::string value(double x) {
    char buffer[32];
    std::snprintf(buffer,sizeof(buffer),"%.2f",x);
    return buffer;
}
std::string_view toggle(bool x) { return x ? "ON" : "OFF"; }
} // namespace

void CmrLab::enter(std::optional<unsigned> scene) {
    if (scene && *scene < cmr::scenes().size()) {
        settings_.scene = *scene;
        camera_ = cmr::camera(*scene);
    }
    frame_.reset();
    active_=controls_=true;
    SDL_SetRelativeMouseMode(SDL_FALSE);
}

void CmrLab::leave() {
    active_=false;
    SDL_SetRelativeMouseMode(SDL_TRUE);
}

void CmrLab::toggle_controls() {
    controls_=!controls_;
    SDL_SetRelativeMouseMode(controls_ ? SDL_FALSE : SDL_TRUE);
}

bool CmrLab::click(int x,int y) {
    if (!controls_) return false;
    if (contains({244,7,62,16},x,y)) {
        toggle_controls();
        return true;
    }
    for (unsigned i=0;i<std::size(pages);++i) {
        if (!contains(tab(i),x,y)) continue;
        page_=i;
        focus_=0;
        return true;
    }
    for (unsigned i=0;i<row_counts[page_];++i) {
        const auto rect=row_rect(i);
        if (!contains(rect,x,y)) continue;
        focus_=i;
        adjust(i,x>rect.x+rect.w/2 ? 1 : -1);
        return true;
    }
    return false;
}

void CmrLab::key(SDL_Keycode key,int direction) {
    if (key==SDLK_e) toggle_controls();
    else if (key==SDLK_F8) settings_.animation=!settings_.animation;
    else if (key==SDLK_F10) {
        constexpr int n=int(cmr::View::count);
        settings_.view=static_cast<cmr::View>((int(settings_.view)+n+direction)%n);
    } else if (controls_ && key==SDLK_TAB) {
        page_=(int(page_)+4+direction)%4;
        focus_=0;
    } else if (controls_ && (key==SDLK_UP || key==SDLK_DOWN)) {
        const auto count=int(row_counts[page_]);
        focus_=(int(focus_)+count+(key==SDLK_UP ? -1 : 1))%count;
    } else if (controls_ && (key==SDLK_LEFT || key==SDLK_RIGHT || key==SDLK_RETURN)) {
        adjust(focus_,key==SDLK_LEFT ? -1 : 1);
    }
}

void CmrLab::adjust(unsigned row,int direction) {
    const auto old_scene=settings_.scene;
    const auto step=[&](double& x,double size,double lo,double hi){x=std::clamp(x+direction*size,lo,hi);};
    const auto count=[&](unsigned& x,int size,int lo,int hi){x=std::clamp(int(x)+direction*size,lo,hi);};
    auto& f=settings_.field;
    switch (page_) {
        case 0:
            switch (row) {
                case 0: leave(); break;
                case 1: settings_.scene=(int(settings_.scene)+int(cmr::scenes().size())+direction)%cmr::scenes().size(); break;
                case 2: settings_.animation=!settings_.animation; break;
                case 3: settings_.phase=0; phase_time_=0; break;
                case 4: settings_={}; phase_time_=0; scale_=recommended_scale_; reuse_=true; break;
                case 5: preset(true); break;
                case 6: preset(false); break;
                case 7: count(settings_.repetitions,1,1,32); break;
                case 8: step(settings_.budget_ms,5,0,100); break;
                case 9: reuse_=!reuse_; break;
            }
            break;
        case 1:
            switch (row) {
                case 0: f.harmonics=!f.harmonics; break;
                case 1: settings_.phase=cmr::wrap_phase(settings_.phase+direction*turn/72); break;
                case 2: step(f.radius,.1,.25,4); break;
                case 3: step(settings_.speed,.1,-8,8); break;
                case 4: count(f.count,1,0,32); break;
                case 5: step(f.amplitude,.02,0,.5); break;
                case 6: count(f.frequency,1,1,8); break;
                case 7: step(f.spatial,.25,0,12); break;
                case 8: f.reduction=static_cast<cmr::Reduction>((int(f.reduction)+6+direction)%6); break;
                case 9: settings_.material=!settings_.material; break;
            }
            break;
        case 2:
            switch (row) {
                case 0: step(f.deformation,.1,-1,1); break;
                case 1: step(f.coupling,.1,-2,2); break;
                case 2: step(f.axis.x,.1,-2,2); break;
                case 3: step(f.axis.y,.1,-2,2); break;
                case 4: step(f.axis.z,.1,-2,2); break;
                case 5: settings_.geodesic=!settings_.geodesic; break;
                case 6: step(settings_.geodesic_step,.05,.05,1); break;
                case 7: count(settings_.geodesic_steps,8,8,256); break;
                case 8: f.metric=!f.metric; break;
                case 9: {
                    const int current=settings_.refine_contacts ? 2 : settings_.grazing_retry ? 1 : 0;
                    const int next=(current+3+direction)%3;
                    settings_.grazing_retry=next!=0;
                    settings_.refine_contacts=next==2;
                    break;
                }
            }
            break;
        case 3:
            switch (row) {
                case 0: key(SDLK_F10,direction); break;
                case 1: {
                    const int current=!settings_.compiled ? 0 : settings_.phase_table ? 3 : settings_.local_trace ? 2 : 1;
                    const int next=(current+4+direction)%4;
                    settings_.compiled=next!=0;
                    settings_.local_trace=next==2;
                    settings_.phase_table=next==3;
                    break;
                }
                case 2: settings_.cache=!settings_.cache; cache_hits_=cache_total_=0; break;
                case 3: {
                    const int current=!settings_.lod ? 0 : settings_.finer_lod ? 3 :
                        settings_.active_bound ? 2 : 1;
                    const int next=(current+4+direction)%4;
                    settings_.lod=next!=0;
                    settings_.active_bound=next==2;
                    settings_.finer_lod=next==3;
                    break;
                }
                case 4: settings_.analytic=!settings_.analytic; break;
                case 5: count(settings_.iterations,8,8,256); break;
                case 6: step(settings_.epsilon,.0005,.0001,.05); break;
                case 7: count(scale_,25,25,100); break;
                case 8: count(settings_.threads,1,1,4); break;
                case 9: settings_.shadows=!settings_.shadows; break;
            }
            break;
    }
    if (old_scene!=settings_.scene) {
        camera_=cmr::camera(settings_.scene);
        phase_time_=0;
    }
}

void CmrLab::preset(bool write) {
    const std::unique_ptr<char,decltype(&SDL_free)> folder(SDL_GetPrefPath("DRE","WorldLab"),SDL_free);
    if (!folder) {
        preset_status_="PATH UNAVAILABLE";
        return;
    }
    const auto path=std::filesystem::path(folder.get())/"cmr-preset-v1.txt";
    if (write) {
        const auto pending=std::filesystem::path(path.string()+".tmp");
        std::ofstream out(pending);
        out.imbue(std::locale::classic());
        const auto& s=settings_;
        const auto& f=s.field;
        out<<std::setprecision(17)<<"CMR6 "<<scale_<<' '<<unsigned(f.reduction)<<' '<<unsigned(s.view)
           <<' '<<f.count<<' '<<f.frequency<<' '<<f.amplitude<<' '<<f.spatial<<' '<<f.coupling
           <<' '<<f.radius<<' '<<f.deformation<<' '<<f.axis.x<<' '<<f.axis.y<<' '<<f.axis.z
           <<' '<<f.harmonics<<' '<<f.metric<<' '<<s.phase<<' '<<s.speed<<' '<<s.epsilon
           <<' '<<s.geodesic_step<<' '<<s.scene<<' '<<s.threads<<' '<<s.iterations
           <<' '<<s.repetitions<<' '<<s.geodesic_steps<<' '<<s.animation<<' '<<s.compiled
           <<' '<<s.cache<<' '<<s.lod<<' '<<s.analytic<<' '<<s.material<<' '<<s.shadows
           <<' '<<s.geodesic<<' '<<s.shared_sample<<' '<<s.budget_ms<<' '<<s.local_trace<<' '<<reuse_<<' '<<s.active_bound<<' '<<s.finer_lod<<' '<<s.grazing_retry<<' '<<s.refine_contacts<<' '<<s.phase_table<<'\n';
        out.close();
        std::error_code error;
        if (out) std::filesystem::rename(pending,path,error);
        preset_status_=out && !error ? "PRESET SAVED" : "SAVE FAILED";
        return;
    }

    std::ifstream in(path);
    in.imbue(std::locale::classic());
    cmr::Settings s;
    auto& f=s.field;
    unsigned scale,reduction,view;
    bool reuse=true;
    std::string format;
    if (!(in>>std::setw(12)>>format>>scale>>reduction>>view>>f.count>>f.frequency>>f.amplitude
          >>f.spatial>>f.coupling>>f.radius>>f.deformation>>f.axis.x>>f.axis.y>>f.axis.z
          >>f.harmonics>>f.metric>>s.phase>>s.speed>>s.epsilon>>s.geodesic_step>>s.scene
          >>s.threads>>s.iterations>>s.repetitions>>s.geodesic_steps>>s.animation>>s.compiled
          >>s.cache>>s.lod>>s.analytic>>s.material>>s.shadows>>s.geodesic>>s.shared_sample>>s.budget_ms) ||
        (format!="CMR1" && format!="CMR2" && format!="CMR3" && format!="CMR4" && format!="CMR5" && format!="CMR6") ||
        (format!="CMR1" && !(in>>s.local_trace>>reuse)) ||
        ((format=="CMR3" || format=="CMR4" || format=="CMR5" || format=="CMR6") && !(in>>s.active_bound>>s.finer_lod)) ||
        ((format=="CMR4" || format=="CMR5" || format=="CMR6") && !(in>>s.grazing_retry)) ||
        ((format=="CMR5" || format=="CMR6") && !(in>>s.refine_contacts)) ||
        (format=="CMR6" && !(in>>s.phase_table)) || scale<25 || scale>100 || scale%25!=0 ||
        reduction>unsigned(cmr::Reduction::coupled) || view>=unsigned(cmr::View::count)) {
        preset_status_="PRESET UNAVAILABLE";
        return;
    }
    f.reduction=static_cast<cmr::Reduction>(reduction);
    s.view=static_cast<cmr::View>(view);
    try {
        cmr::validate(s);
    } catch (const std::invalid_argument&) {
        preset_status_="INVALID PRESET";
        return;
    }
    settings_=s;
    scale_=scale;
    reuse_=reuse;
    phase_time_=0;
    preset_status_="PRESET LOADED";
}

bool CmrLab::render(SDL_Surface& source,SDL_Surface& dst,double seconds,double frame_ms) {
    if (settings_.animation) phase_time_+=seconds;
    const unsigned width=std::max(1u,(unsigned(dst.w)*scale_+99)/100);
    const unsigned height=std::max(1u,(unsigned(dst.h)*scale_+99)/100);
    SDL_Surface* output=&source;
    if (unsigned(source.w)!=width || unsigned(source.h)!=height) {
        if (!surface_ || unsigned(surface_->w)!=width || unsigned(surface_->h)!=height) {
            frame_.reset();
            surface_.reset();
            pixels_.resize(std::size_t(width)*height);
            surface_.reset(SDL_CreateRGBSurfaceWithFormatFrom(
                pixels_.data(),width,height,32,width*4,SDL_PIXELFORMAT_ARGB8888));
            if (!surface_) throw std::runtime_error(SDL_GetError());
        }
        output=surface_.get();
    }
    // The cache view depends on plan history. A timed LOD controller can
    // change the image even with identical scene and camera inputs.
    const bool reusable=reuse_ && settings_.cache && settings_.view!=cmr::View::cache &&
                        !(settings_.lod && settings_.budget_ms>0);
    const FrameKey key{settings_,camera_,phase_time_,output->pixels,width,height};
    const bool held=reusable && frame_==key;
    if (!held) {
        frame_.reset();
        stats_=renderer_.render({static_cast<std::uint32_t*>(output->pixels),std::size_t(width)*height},
                                width,height,camera_,settings_,phase_time_);
        if (reusable) frame_=key;
        ++cache_total_;
        cache_hits_+=stats_.cache_hit;
    }
    if (SDL_BlitScaled(output,nullptr,&dst,nullptr)!=0) throw std::runtime_error(SDL_GetError());
    frame_ms_=frame_ms;
    const auto dark=SDL_MapRGB(dst.format,14,21,27);
    const auto row_color=SDL_MapRGB(dst.format,33,50,62);
    const auto accent=SDL_MapRGB(dst.format,113,222,211);
    const auto ink=SDL_MapRGB(dst.format,238,243,245);
    const auto fill=[&](SDL_Rect rect,Uint32 color){SDL_FillRect(&dst,&rect,color);};
    const auto text=[&](int x,int y,std::string_view s,Uint32 color){label(dst,x,y,s,color);};
    const auto& scene=cmr::scenes()[settings_.scene];
    const int footer=dst.h-49;
    fill({4,footer,panel_w,45},dark);
    char line[88];
    std::snprintf(line,sizeof(line),"%s  %.1f FPS  %.2f MS  CPU %.2f",scene.id.data(),
                  frame_ms_>0 ? 1000/frame_ms_ : 0,frame_ms_,held ? 0. : stats_.render_ms);
    text(8,footer+3,line,ink);
    std::snprintf(line,sizeof(line),"EVAL %llu  %.1f/RAY  MAX %llu  LIMIT %llu",
        (unsigned long long)stats_.field_evaluations,double(stats_.field_evaluations)/stats_.rays,
        (unsigned long long)stats_.max_evaluations,(unsigned long long)stats_.exhausted);
    text(8,footer+14,held ? "FRAME REUSED   0 FIELD EVALUATIONS" : line,ink);
    std::snprintf(line,sizeof(line),"HARM %u/%u  CACHE %.0f%%  %.2f MS BUILD",
        stats_.max_lod,stats_.harmonics,100.*cache_hits_/cache_total_,held ? 0. : stats_.compile_ms);
    text(8,footer+25,line,ink);
    if (settings_.grazing_retry && !held && controls_) {
        std::snprintf(line,sizeof(line),"RETRY %llu  HIT %llu  BACKUP %llu",
                      (unsigned long long)stats_.retries,(unsigned long long)stats_.recovered_queries,
                      (unsigned long long)stats_.contact_fallbacks);
        text(8,footer+35,line,accent);
    }
    if (settings_.geodesic && !held && dst.h>=290) {
        fill({4,footer-16,panel_w,15},dark);
        std::snprintf(line,sizeof(line),"CURVE %.2f WORKER MS  %llu SEGMENTS",stats_.curve_worker_ms,
                      (unsigned long long)stats_.geodesic_segments);
        text(8,footer-13,line,accent);
    }
    if (!controls_) {
        text(8,footer+35,"E CONTROLS   C RETURN TO WORLD LAB",accent);
        return held;
    }

    fill({4,4,panel_w,183},dark);
    text(8,10,"CMR - COMPACTIFIED METRIC RENDERING",accent);
    fill({244,7,62,16},row_color);
    text(250,11,"HIDE E",ink);
    for (unsigned i=0;i<std::size(pages);++i) {
        const auto rect=tab(i);
        fill(rect,i==page_ ? accent : row_color);
        text(rect.x+5,rect.y+4,pages[i],i==page_ ? dark : ink);
    }
    const auto& f=settings_.field;
    const auto row=[&](unsigned i,std::string_view name,std::string_view current) {
        const auto rect=row_rect(i);
        fill(rect,i==focus_ ? SDL_MapRGB(dst.format,46,75,90) : row_color);
        text(rect.x+5,rect.y+3,name,ink);
        text(rect.x+136,rect.y+3,current,accent);
        text(rect.x+284,rect.y+3,">",accent);
    };
    switch (page_) {
        case 0:
            row(0,"BACKEND","CMR  >  RETURN");
            row(1,"TEST ENVIRONMENT",scene.id);
            row(2,"ANIMATION",toggle(settings_.animation));
            row(3,"RESET PHASE","RESET");
            row(4,"RECOMMENDED","RESTORE DEFAULTS");
            row(5,"STORE PRESET","SAVE TO DISK");
            row(6,"RECALL PRESET",preset_status_.empty() ? "LOAD FROM DISK" : preset_status_);
            row(7,"REPEAT COUNT",std::to_string(settings_.repetitions));
            row(8,"LOD BUDGET MS",settings_.budget_ms>0 ? value(settings_.budget_ms) : "OFF");
            row(9,"REUSE HELD FRAME",toggle(reuse_));
            break;
        case 1:
            row(0,"HARMONIC GEOMETRY",toggle(f.harmonics));
            row(1,"PHASE DEGREES",std::to_string(int(settings_.phase*360/turn+.5)%360));
            row(2,"COMPACT SCALE",value(f.radius));
            row(3,"SPEED RAD/SEC",value(settings_.speed));
            row(4,"HARMONIC COUNT",std::to_string(f.count));
            row(5,"AMPLITUDE",value(f.amplitude));
            row(6,"FREQUENCY",std::to_string(f.frequency));
            row(7,"SPATIAL PHASE",value(f.spatial));
            row(8,"REDUCTION",reductions[unsigned(f.reduction)]);
            row(9,"SHARED MATERIAL",toggle(settings_.material));
            break;
        case 2:
            row(0,"ANISOTROPY",value(f.deformation));
            row(1,"COUPLING",value(f.coupling));
            row(2,"COUPLING X",value(f.axis.x));
            row(3,"COUPLING Y",value(f.axis.y));
            row(4,"COUPLING Z",value(f.axis.z));
            row(5,"CURVED RAYS",toggle(settings_.geodesic));
            row(6,"CURVE STEP",value(settings_.geodesic_step));
            row(7,"CURVE STEP LIMIT",std::to_string(settings_.geodesic_steps));
            row(8,"METRIC DEFORMATION",toggle(f.metric));
            row(9,"SILHOUETTE QUALITY",settings_.refine_contacts ? "REFINE" :
                settings_.grazing_retry ? "RETRY" : "OFF");
            break;
        case 3:
            row(0,"DIAGNOSTIC",views[unsigned(settings_.view)]);
            row(1,"FIELD EVALUATOR",!settings_.compiled ? "DIRECT TRIG" :
                settings_.phase_table ? "COMPILED PHASE" : settings_.local_trace ? "COMPILED LOCAL" : "COMPILED WORLD");
            row(2,"INVARIANCE CACHE",toggle(settings_.cache));
            row(3,"HARMONIC DETAIL",!settings_.lod ? "FULL" : settings_.finer_lod ? "ADAPTIVE FINE" :
                settings_.active_bound ? "ADAPTIVE FAST" : "ADAPTIVE");
            row(4,"ANALYTIC NORMALS",toggle(settings_.analytic));
            row(5,"TRAVERSAL LIMIT",std::to_string(settings_.iterations));
            char epsilon[24];
            std::snprintf(epsilon,sizeof(epsilon),"%.4f",settings_.epsilon);
            row(6,"SURFACE EPSILON",epsilon);
            row(7,"RENDER SCALE",std::to_string(scale_)+"%");
            row(8,"WORKER COUNT",std::to_string(settings_.threads));
            row(9,"CAST SHADOWS",toggle(settings_.shadows));
            break;
    }
    if (dst.h>=275) {
        fill({4,202,panel_w,31},dark);
        std::string display(scene.name);
        for (auto& c:display)
            if (c>='a' && c<='z') c=char(c-'a'+'A');
        text(8,205,display,accent);
        std::snprintf(line,sizeof(line),"SCENE %zu B  CACHE %zu B  %s %llu",stats_.scene_bytes,stats_.cache_bytes,
                      settings_.phase_table ? "LUT" : "SEG", (unsigned long long)(held ? 0 :
                          settings_.phase_table ? stats_.phase_steps : stats_.geodesic_segments));
        text(8,217,line,ink);
    }
    return held;
}
} // namespace dre::chamber
