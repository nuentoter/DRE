#include "dre/core.hpp"
#include "geometry_lab.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
using namespace dre::chamber;
using Clock = std::chrono::steady_clock;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::uint64_t depth_hash(std::span<const float> depth, std::uint64_t hash = 14695981039346656037ull) {
    for (float value : depth) hash = (hash ^ std::bit_cast<std::uint32_t>(value))*1099511628211ull;
    return hash;
}

void check() {
    constexpr unsigned size = 65;
    std::array<std::uint32_t,size*size> pixels{};
    std::array<float,size*size> depth{}, expected{};
    std::array<std::uint64_t,lab_view_names.size()> checksums{};
    for (unsigned engine = 0; engine < geometry_engines.size(); ++engine) {
        const auto kernel = static_cast<GeometryEngine>(engine);
        for (unsigned view = 0; view < lab_view_names.size(); ++view) {
            const auto work = render_geometry(kernel,static_cast<Diagnostic>(view),geometry_camera,size,size,pixels,depth);
            require(work.covered > 0 && work.covered < pixels.size() && work.queries > 0,"invalid geometry coverage");
            for (float value : depth) require(std::isfinite(value) && value >= 0,"invalid reciprocal depth");
            if (view == 0) expected = depth;
            require(depth == expected,"geometry diagnostic changed depth");
            checksums[view] = image_checksum(pixels);
            for (unsigned previous = 0; previous < view; ++previous)
                require(checksums[view] != checksums[previous],"geometry diagnostics produced identical images");
        }
        if (kernel == GeometryEngine::sphere_orchard)
            require(std::abs(expected[expected.size()/2]-1./7.12) < 1e-7,"analytic center ray is incorrect");
        render_geometry(kernel,Diagnostic::shaded,geometry_camera,size,size,pixels,depth);
        require(image_checksum(pixels) == checksums[0] && depth == expected,"fixed view failed deterministic replay");
        auto moved = geometry_camera;
        moved.position.x = .35;
        render_geometry(kernel,Diagnostic::shaded,moved,size,size,pixels,depth);
        require(depth != expected,"camera movement did not change geometry output");
    }
    std::uint64_t pruned = 0;
    for (const auto offset : {Vec3{0,0,0},Vec3{.35,-.4,0},Vec3{.7,.18,8}}) {
        auto pose = geometry_camera;
        pose.position = offset;
        const auto full = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,pose,size,size,pixels,expected);
        const auto colors = pixels;
        const auto bounded = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,pose,size,size,pixels,depth,
                                             ReefTraversal::bounded);
        require(depth == expected && pixels == colors,"bounded reef changed a pixel");
        require(bounded.covered == full.covered &&
                bounded.queries+bounded.pruned == full.queries,"bounded reef query accounting disagrees");
        pruned += bounded.pruned;
    }
    require(pruned > 0,"no fixture exercised reef pruning");
    auto analytic_camera = geometry_camera;
    analytic_camera.position = {-.83+1.38,.17,7.55};
    std::array<std::uint32_t,1> analytic_pixel{};
    std::array<float,1> analytic_depth{};
    const auto render_contact = [&](ReefTraversal traversal = ReefTraversal::quartic) {
        return render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,analytic_camera,1,1,
                               analytic_pixel,analytic_depth,traversal);
    };
    require(render_contact().covered == 1 && std::abs(analytic_depth[0]-1./.18) < 1e-6,
            "quartic centerline entry disagrees with the analytic tube crossing");
    analytic_camera.position.z = 8;
    require(render_contact().covered == 1 && std::abs(analytic_depth[0]-1./.27) < 1e-6,
            "quartic centerline exit disagrees with the analytic tube crossing");
    analytic_camera.position = {-.83-1.65,.17,7.55};
    require(render_contact().covered == 1 && std::abs(analytic_depth[0]-1./.45) < 1e-6,
            "quartic repeated root missed an outer tangency");
    analytic_camera.position.x -= 1e-5;
    require(render_contact().covered == 0,"quartic gave a contact outside the outer tangency");
    const auto hybrid_miss = render_contact(ReefTraversal::hybrid);
    require(hybrid_miss.fallbacks == 1 && hybrid_miss.covered == 0,
            "hybrid did not reject the near-tangent miss");
    analytic_camera.position.x += 1e-5;
    const auto hybrid_tangent = render_contact(ReefTraversal::hybrid);
    require(hybrid_tangent.fallbacks == 1 && hybrid_tangent.covered == 1 &&
            std::abs(analytic_depth[0]-1./.45) < 1e-6,"hybrid did not resolve the analytic tangent");
    // One ray from the interior sweep whose tentative exit is inside the union.
    const double horizontal = (2*226.5/320-1)*std::tan(geometry_camera.vertical_fov/2)*320/180;
    const double vertical = (1-2*178.5/180)*std::tan(geometry_camera.vertical_fov/2);
    analytic_camera = geometry_camera;
    analytic_camera.position = {-.83+1.38,.17,8};
    analytic_camera.yaw = 3.141592653589793+std::atan(horizontal);
    analytic_camera.pitch = std::atan2(vertical,std::hypot(horizontal,1.));
    const auto hybrid_contact = render_contact(ReefTraversal::hybrid);
    require(hybrid_contact.covered == 1 && hybrid_contact.fallbacks == 0,
            "grazing mode did not reproduce the tentative exit");
    const auto hybrid_exit = analytic_depth[0];
    require(render_contact().covered == 1,"quartic missed the overlapping tube exit");
    const auto quartic_exit = analytic_depth[0];
    require(std::abs(1./hybrid_exit-1./quartic_exit) > .1,"interior test ray no longer exercises the exit error");
    require(render_contact(ReefTraversal::guarded).fallbacks == 1 && analytic_depth[0] == quartic_exit,
            "exit guard did not recover the first exposed crossing");
    const auto guard_color = analytic_pixel[0];
    const auto bounded_exit = render_contact(ReefTraversal::bounded_guard);
    require(bounded_exit.fallbacks == 1 && analytic_depth[0] == quartic_exit && analytic_pixel[0] == guard_color,
            "pruning changed the guarded exit contact");

    for (const auto pose : {geometry_camera,analytic_camera}) {
        for (auto view : {Diagnostic::shaded,Diagnostic::depth,Diagnostic::wireframe,
                         Diagnostic::contours,Diagnostic::silhouettes,Diagnostic::work}) {
            const auto guarded = render_geometry(GeometryEngine::torus_reef,view,pose,size,size,pixels,expected,
                                                 ReefTraversal::guarded);
            const auto colors = pixels;
            const auto combined = render_geometry(GeometryEngine::torus_reef,view,pose,size,size,pixels,depth,
                                                  ReefTraversal::bounded_guard);
            require(depth == expected && (view == Diagnostic::work || pixels == colors),
                    "pruning changed the guarded frame");
            require(guarded.covered == combined.covered && guarded.fallbacks == combined.fallbacks &&
                    guarded.queries == combined.queries+combined.pruned,"guarded pruning accounting differs");
            if (pose == geometry_camera && view == Diagnostic::work)
                require(pixels != colors,"guarded pruning did not change the work view");
        }
    }
    for (const auto boundary : {std::pair{4.89,true},std::pair{4.91,false}}) {
        auto pose = geometry_camera;
        pose.position.z = boundary.first;
        const auto selected = boundary.second ? ReefTraversal::bounded_guard : ReefTraversal::guarded;
        const auto expected_work = render_geometry(GeometryEngine::torus_reef,Diagnostic::work,pose,size,size,
                                                   pixels,expected,selected);
        const auto colors = pixels;
        const auto automatic = render_geometry(GeometryEngine::torus_reef,Diagnostic::work,pose,size,size,
                                               pixels,depth,ReefTraversal::adaptive_guard);
        require(automatic.bounded == boundary.second && automatic.queries == expected_work.queries &&
                automatic.pruned == expected_work.pruned && automatic.fallbacks == expected_work.fallbacks &&
                depth == expected && pixels == colors,"automatic guard chose the wrong boundary path");
    }
    ReefProfile contact_profile;
    const auto profiled_exit = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,analytic_camera,1,1,
                                               analytic_pixel,analytic_depth,ReefTraversal::bounded_guard,&contact_profile);
    const auto exit_stage = contact_profile.stages[static_cast<unsigned>(ReefFallback::exit)];
    require(analytic_depth[0] == quartic_exit && profiled_exit.fallbacks == 1 &&
            exit_stage.rays == 1 && exit_stage.quartics > 0,"profile did not record the buried exit");
    render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,geometry_camera,1,1,
                    analytic_pixel,analytic_depth,ReefTraversal::full,&contact_profile);
    for (const auto& stage : contact_profile.stages)
        require(stage.rays == 0 && stage.quartics == 0 && stage.nanoseconds == 0,"profile did not reset");
    for (const auto pose : {geometry_camera,analytic_camera}) {
        const auto control = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,pose,size,size,
                                             pixels,expected,ReefTraversal::guarded);
        const auto colors = pixels;
        const auto squared = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,pose,size,size,
                                             pixels,depth,ReefTraversal::squared_guard);
        require(pixels == colors && depth == expected && control.covered == squared.covered &&
                control.fallbacks == squared.fallbacks,"squared comparison changed a guarded contact");
        require(squared.pruned > 0 && squared.queries+squared.pruned == control.queries,
                "squared comparison did not account for skipped roots");
    }
    for (const auto pose : {geometry_camera,analytic_camera}) {
        const auto squared = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,pose,size,size,
                                             pixels,expected,ReefTraversal::squared_guard);
        const auto colors = pixels;
        const auto polynomial = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,pose,size,size,
                                                pixels,depth,ReefTraversal::polynomial_guard);
        require(pixels == colors && depth == expected && squared.covered == polynomial.covered &&
                squared.fallbacks == polynomial.fallbacks,"polynomial comparison changed a guarded contact");
        require(polynomial.pruned > 0 && polynomial.queries+polynomial.pruned == squared.queries+squared.pruned,
                "polynomial comparison did not account for skipped roots");
    }
    for (const auto intervals : {ReefTraversal::interval_guard,ReefTraversal::annular_guard,ReefTraversal::banded_guard})
        require(render_contact(intervals).fallbacks == 1 && analytic_depth[0] == quartic_exit,
                "ray intervals changed the guarded interior exit");
    analytic_camera = geometry_camera;
    analytic_camera.position = {-.83-1.65,.17,7.55};
    for (const auto intervals : {ReefTraversal::interval_guard,ReefTraversal::annular_guard,ReefTraversal::banded_guard}) {
        require(render_contact(intervals).covered == 1 &&
                std::abs(analytic_depth[0]-1./.45) < 1e-6,"ray intervals lost the outer tangent");
        analytic_camera.position.x -= 1e-5;
        require(render_contact(intervals).covered == 0,"ray intervals added a near-tangent hit");
        analytic_camera.position.x += 1e-5;
    }
    auto occupied_camera = geometry_camera;
    occupied_camera.position = {-.83+1.38,.17,8};
    auto empty_camera = geometry_camera;
    empty_camera.position = {-.83,.17,8}; // Inside the scene sphere, in the first torus hole.
    for (const auto& [pose, use_intervals] : {std::pair{geometry_camera,true},std::pair{occupied_camera,false},
                                             std::pair{empty_camera,true}}) {
        for (const auto& [adaptive, exterior] : {
                std::pair{ReefTraversal::adaptive_interval,ReefTraversal::interval_guard},
                std::pair{ReefTraversal::adaptive_annular,ReefTraversal::annular_guard}}) {
            const auto selected = use_intervals ? exterior : ReefTraversal::polynomial_guard;
            const auto reference = render_geometry(GeometryEngine::torus_reef,Diagnostic::work,pose,size,size,
                                                   pixels,expected,selected);
            const auto colors = pixels;
            const auto automatic = render_geometry(GeometryEngine::torus_reef,Diagnostic::work,pose,size,size,
                                                   pixels,depth,adaptive);
            require(automatic.intervals == use_intervals && pixels == colors && depth == expected &&
                    automatic.queries == reference.queries && automatic.pruned == reference.pruned &&
                    automatic.fallbacks == reference.fallbacks,
                    "camera occupancy selected the wrong interval kernel");
        }
    }
    const Vec3 axis{1,0,0};
    const std::array<CellSite,2> equal{{{{0,0,0},{},1},{{2,0,0},{},1}}};
    const std::array<CellSite,2> weighted{{{{0,0,0},{},.25},{{3,0,0},{},1}}};
    for (auto traversal : {CellTraversal::analytic,CellTraversal::sampled,CellTraversal::bounded}) {
        const auto plane = trace_cells(equal,{0,0,0},axis,0,8,traversal);
        require(plane.hit && std::abs(plane.distance-1) < 1e-7,"equal weights did not give the midpoint");
        const auto entry = trace_cells(weighted,{0,0,0},axis,0,8,traversal);
        const auto exit = trace_cells(weighted,{3,0,0},axis,0,8,traversal);
        require(entry.hit && exit.hit && std::abs(entry.distance-2) < 1e-7 &&
                std::abs(exit.distance-3) < 1e-7,"weighted cell entry or exit disagrees with the sphere");
    }
    const auto tangent = trace_cells(weighted,{0,2,0},axis,0,6,CellTraversal::analytic);
    require(!tangent.hit,"a tangent with no owner change was reported as entry");
    const auto thin = trace_cells(weighted,{0,1.9998,0},axis,0,6,CellTraversal::analytic);
    const auto sampled_thin = trace_cells(weighted,{0,1.9998,0},axis,0,6,CellTraversal::sampled);
    require(thin.hit && !sampled_thin.hit &&
            std::abs(thin.distance-(4-std::sqrt(4-1.9998*1.9998))) < 1e-7,
            "analytic tracing did not resolve a thin cell between sampled points");
    const auto bounded_thin = trace_cells(weighted,{0,1.9998,0},axis,0,6,CellTraversal::bounded);
    require(bounded_thin.hit && bounded_thin.distance == thin.distance && bounded_thin.owner == thin.owner &&
            bounded_thin.neighbor == thin.neighbor,"Bernstein rejection erased a thin cell");
    const auto clipped = trace_cells(weighted,{0,0,0},axis,0,1,CellTraversal::bounded);
    require(!clipped.hit && clipped.rejected == 1,"bounded path did not reject a competitor beyond the clip interval");
    const auto bounded_tangent = trace_cells(weighted,{0,2,0},axis,0,6,CellTraversal::bounded);
    require(!bounded_tangent.hit,"bounded path reported a tangent as an ownership change");
    const auto ball = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,geometry_camera,size,size,
                                       pixels,expected,ReefTraversal::interval_guard);
    const auto annular = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,geometry_camera,size,size,
                                          pixels,depth,ReefTraversal::annular_guard);
    require(annular.queries+annular.pruned < ball.queries+ball.pruned,
            "annular fixture did not remove any marching steps");
    render_depth_diagnostic(Diagnostic::contours,size,size,depth,pixels);
    const auto contours = image_checksum(pixels);
    render_depth_diagnostic(Diagnostic::silhouettes,size,size,depth,pixels);
    require(contours != image_checksum(pixels),"reference depth diagnostics produced identical images");
}

void benchmark() {
    constexpr unsigned width = 320, height = 180, frames = 36, warmup = 5;
    std::vector<std::uint32_t> pixels(width*height);
    std::vector<float> depth(width*height);
    std::vector<double> times;
    times.reserve(frames);
    std::cout << "pass,engine,view,width,height,warmup,frames,median_ms,p95_ms,p99_ms,"
                 "frame_payload_bytes,queries,covered,color_sequence,depth_sequence\n";
    for (unsigned pass = 0; pass < 3; ++pass) {
        for (unsigned index = 0; index < geometry_engines.size(); ++index) {
            const auto engine = pass == 1 ? geometry_engines.size()-1-index : index;
            std::uint64_t expected_depth = 0;
            for (auto mode : {Diagnostic::shaded,Diagnostic::depth}) {
                times.clear();
                std::uint64_t coverage = 0, queries = 0, colors = 14695981039346656037ull, depths = colors;
                for (unsigned i = 0; i < warmup+frames; ++i) {
                    auto pose = geometry_camera;
                    const double offset = (int(i)-int(warmup))*.035;
                    pose.position.x = offset-.6;
                    pose.yaw = -.025*offset;
                    const auto start = Clock::now();
                    const auto work = render_geometry(static_cast<GeometryEngine>(engine),mode,pose,width,height,pixels,depth);
                    const auto stop = Clock::now();
                    if (i < warmup) continue;
                    times.push_back(std::chrono::duration<double,std::milli>(stop-start).count());
                    queries += work.queries;
                    coverage += work.covered;
                    colors = (colors ^ image_checksum(pixels))*1099511628211ull;
                    depths = depth_hash(depth,depths);
                }
                if (mode == Diagnostic::shaded) expected_depth = depths;
                require(depths == expected_depth,"moving diagnostic changed depth");
                std::cout << pass << ',' << geometry_engines[engine] << ',' << lab_view_names[static_cast<unsigned>(mode)]
                          << ',' << width << ',' << height << ',' << warmup << ',' << frames << ','
                          << dre::percentile(times,.5) << ',' << dre::percentile(times,.95) << ',' << dre::percentile(times,.99)
                          << ',' << pixels.size()*sizeof(pixels[0])+depth.size()*sizeof(depth[0]) << ',' << queries
                          << ',' << coverage << ',' << colors << ',' << depths << '\n';
            }
        }
    }
}
constexpr std::array<std::string_view,5> reef_workloads{"fixed","moving","interior","interior-offset","crossing"};

Camera reef_pose(std::string_view workload, int tick, unsigned frames) {
    auto pose = geometry_camera;
    const double phase = tick*(6.283185307179586/frames);
    if (workload == "moving") {
        pose.position = {1.4*std::sin(phase),.35*std::sin(2*phase),0};
        pose.yaw = -.12*std::sin(phase);
    } else if (workload == "interior") {
        pose.position = {-.83+1.38,.17,8};
        pose.yaw = phase;
    } else if (workload == "interior-offset") {
        pose.position = {-.83+1.38+.06*std::cos(phase),.17+.055*std::sin(phase),8+.05*std::cos(2*phase)};
        pose.yaw = phase+.11;
        pose.pitch = .21*std::sin(2*phase);
    } else if (workload == "crossing") {
        pose.position = {.55,.17,4*(1-std::cos(phase))};
        pose.yaw = .14*std::sin(phase);
    }
    return pose;
}

enum class ReefAudit { bounds, combined, adaptive, squared, polynomial };

void benchmark_reef(ReefAudit audit = ReefAudit::bounds) {
    const bool guarded = audit != ReefAudit::bounds;
    const bool adaptive = audit == ReefAudit::adaptive;
    const bool squared = audit == ReefAudit::squared;
    const bool polynomial = audit == ReefAudit::polynomial;
    constexpr unsigned width = 320, height = 180;
    const unsigned warmup = guarded ? 5 : 8;
    const unsigned frames = guarded ? 24 : 72;
    const auto control = polynomial ? ReefTraversal::squared_guard
                                    : guarded ? ReefTraversal::guarded : ReefTraversal::full;
    const auto candidate = polynomial ? ReefTraversal::polynomial_guard
                         : squared ? ReefTraversal::squared_guard
                                   : guarded ? ReefTraversal::bounded_guard : ReefTraversal::bounded;
    const std::array modes{control,candidate,
                           ReefTraversal::adaptive_guard};
    const unsigned variant_count = adaptive ? modes.size() : 2;
    std::vector<std::uint32_t> pixels(width*height), control_pixels(width*height*frames);
    std::vector<float> depth(width*height), control_depth(width*height*frames);
    std::vector<GeometryWork> control_work(frames);
    std::vector<double> times;
    times.reserve(frames);
    std::cout << "pair,workload,traversal,width,height,warmup,frames,median_ms,p95_ms,p99_ms,"
                 "queries,pruned,covered,color_sequence,depth_sequence";
    if (guarded) std::cout << ",fallbacks";
    if (adaptive) std::cout << ",bounded_frames";
    if (squared || polynomial) std::cout << ",crossing_frame_9_ms,crossing_frame_15_ms,crossing_frame_16_ms";
    std::cout << '\n';
    for (const auto workload : std::span(reef_workloads).first(adaptive || squared || polynomial ? 5 : guarded ? 4 : 2)) {
        for (unsigned frame = 0; frame < frames; ++frame) {
            const auto offset = std::size_t(frame)*pixels.size();
            control_work[frame] = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,
                            reef_pose(workload,frame,frames),width,height,
                            std::span(control_pixels).subspan(offset,pixels.size()),
                            std::span(control_depth).subspan(offset,depth.size()),control);
        }
        for (unsigned pair = 0; pair < 3; ++pair) for (unsigned variant = 0; variant < variant_count; ++variant) {
            const auto traversal = modes[pair == 1 ? variant_count-1-variant : variant];
            times.clear();
            GeometryWork total;
            unsigned bounded_frames = 0;
            std::uint64_t colors = 14695981039346656037ull, depths = colors;
            for (int tick = -int(warmup); tick < int(frames); ++tick) {
                const auto pose = reef_pose(workload,tick,frames);
                const auto start = Clock::now();
                const auto work = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,pose,width,height,
                                                  pixels,depth,traversal);
                const auto stop = Clock::now();
                if (tick < 0) continue;
                times.push_back(std::chrono::duration<double,std::milli>(stop-start).count());
                const auto offset = std::size_t(tick)*pixels.size();
                require(std::equal(pixels.begin(),pixels.end(),control_pixels.begin()+offset) &&
                        std::equal(depth.begin(),depth.end(),control_depth.begin()+offset),"reef benchmark frame differs");
                const auto expected = control_work[tick];
                require(expected.covered == work.covered && expected.fallbacks == work.fallbacks &&
                        expected.queries+expected.pruned == work.queries+work.pruned,"reef benchmark work differs");
                total.queries += work.queries;
                total.pruned += work.pruned;
                total.covered += work.covered;
                total.fallbacks += work.fallbacks;
                bounded_frames += work.bounded;
                colors = (colors ^ image_checksum(pixels))*1099511628211ull;
                depths = depth_hash(depth,depths);
            }
            constexpr const char* labels[]{"full","bounded","quartic","hybrid","guarded","bounded-guard","adaptive","squared","polynomial"};
            const auto label = labels[static_cast<unsigned>(traversal)];
            std::cout << pair << ',' << workload << ',' << label
                      << ',' << width << ',' << height << ',' << warmup << ',' << frames << ','
                      << dre::percentile(times,.5) << ',' << dre::percentile(times,.95) << ',' << dre::percentile(times,.99)
                      << ',' << total.queries << ',' << total.pruned << ',' << total.covered << ',' << colors << ',' << depths;
            if (guarded) std::cout << ',' << total.fallbacks;
            if (adaptive) std::cout << ',' << bounded_frames;
            if (squared || polynomial) {
                for (const auto frame : {9u,15u,16u}) {
                    std::cout << ',';
                    if (workload == "crossing") std::cout << times[frame];
                }
            }
            std::cout << '\n';
        }
    }
}

enum class ContactAudit { full, hybrid, exits, intervals, adaptive_intervals, annular, adaptive_annular, banded };

void benchmark_reef_contacts(ContactAudit audit = ContactAudit::full) {
    constexpr unsigned width = 320, height = 180, frames = 24, warmup = 5;
    constexpr std::size_t count = width*height;
    const bool extended = audit != ContactAudit::full;
    const bool exit_audit = audit == ContactAudit::exits;
    const bool auto_intervals = audit == ContactAudit::adaptive_intervals;
    const bool annular = audit == ContactAudit::annular;
    const bool auto_annular = audit == ContactAudit::adaptive_annular;
    const bool adaptive = auto_intervals || auto_annular;
    const bool interval_audit = audit == ContactAudit::intervals || adaptive || annular || audit == ContactAudit::banded;
    std::vector<std::uint32_t> pixels(count);
    std::vector<float> march(count), quartic(count);
    std::vector<std::uint8_t> previous_disagreement(count);
    std::vector<double> errors, march_times, quartic_times;
    errors.reserve(count*frames);
    march_times.reserve(frames);
    quartic_times.reserve(frames);
    if (extended) std::cout << "traversal,fallbacks,transition_disagreement,";
    if (adaptive) std::cout << "interval_frames,";
    if (interval_audit) std::cout << "queries,pruned,crossing_frame_9_ms,crossing_frame_15_ms,crossing_frame_16_ms,";
    std::cout << "pass,workload,frames,warmup,full_median_ms,full_p95_ms,full_p99_ms,"
                 "quartic_median_ms,quartic_p95_ms,quartic_p99_ms,missed,extra,shared,"
                 "view_z_mae,view_z_p99,view_z_max,view_z_over_0_1,full_depth,quartic_depth\n";
    using Traversal = ReefTraversal;
    std::array variants{Traversal::full, Traversal::hybrid};
    switch (audit) {
        case ContactAudit::full:
        case ContactAudit::hybrid: break;
        case ContactAudit::exits: variants = {Traversal::hybrid, Traversal::guarded}; break;
        case ContactAudit::intervals: variants = {Traversal::polynomial_guard, Traversal::interval_guard}; break;
        case ContactAudit::adaptive_intervals: variants = {Traversal::interval_guard, Traversal::adaptive_interval}; break;
        case ContactAudit::annular: variants = {Traversal::interval_guard, Traversal::annular_guard}; break;
        case ContactAudit::banded: variants = {Traversal::annular_guard, Traversal::banded_guard}; break;
        case ContactAudit::adaptive_annular: variants = {Traversal::annular_guard, Traversal::adaptive_annular}; break;
    }
    const unsigned variant_count = extended ? variants.size() : 1;
    const auto active_workloads = std::span(reef_workloads).first(interval_audit ? reef_workloads.size() : exit_audit ? 4 : 3);
    for (const auto workload : active_workloads) for (unsigned pass = 0; pass < 3; ++pass)
        for (unsigned index = 0; index < variant_count; ++index) {
        const auto variant = variants[pass == 1 ? variant_count-1-index : index];
        std::uint64_t missed = 0, extra = 0, distant = 0, fallbacks = 0, transitions = 0;
        std::uint64_t march_hash = 14695981039346656037ull, quartic_hash = march_hash;
        std::uint64_t queries = 0, pruned = 0;
        unsigned interval_frames = 0;
        double sum = 0, maximum = 0;
        errors.clear();
        march_times.clear();
        quartic_times.clear();
        for (int tick = -int(warmup); tick < int(frames); ++tick) {
            const auto pose = reef_pose(workload,tick,frames);
            const auto timed = [&](ReefTraversal traversal, std::span<float> depth, std::vector<double>& times) {
                const auto start = Clock::now();
                const auto work = render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,
                                                  pose,width,height,pixels,depth,traversal);
                const auto stop = Clock::now();
                if (tick >= 0) {
                    times.push_back(std::chrono::duration<double,std::milli>(stop-start).count());
                    fallbacks += work.fallbacks;
                    if (traversal == variant) {
                        queries += work.queries;
                        pruned += work.pruned;
                        interval_frames += work.intervals;
                    }
                }
            };
            if (pass == 1) timed(ReefTraversal::quartic,quartic,quartic_times);
            timed(variant,march,march_times);
            if (pass != 1) timed(ReefTraversal::quartic,quartic,quartic_times);
            if (tick < 0) continue;
            march_hash = depth_hash(march,march_hash);
            quartic_hash = depth_hash(quartic,quartic_hash);
            for (std::size_t i = 0; i < count; ++i) {
                if (extended) {
                    // The XOR of coverage disagreements on adjacent frames is
                    // exactly the disagreement between their coverage transitions.
                    const bool disagreement = (march[i] > 0) != (quartic[i] > 0);
                    transitions += tick > 0 && previous_disagreement[i] != disagreement;
                    previous_disagreement[i] = disagreement;
                }
                if (march[i] == 0 || quartic[i] == 0) {
                    missed += march[i] == 0 && quartic[i] > 0;
                    extra += march[i] > 0 && quartic[i] == 0;
                    continue;
                }
                const double difference = std::abs(1./march[i]-1./quartic[i]);
                sum += difference;
                maximum = std::max(maximum,difference);
                distant += difference > .1;
                errors.push_back(difference);
            }
        }
        if (extended) {
            constexpr const char* labels[]{
                "full","bounded","quartic","hybrid","guarded","bounded-guard","adaptive","squared","polynomial","interval","auto-interval","annular","auto-annular","banded"
            };
            std::cout << labels[static_cast<unsigned>(variant)] << ',' << fallbacks << ',' << transitions << ',';
        }
        if (adaptive) std::cout << interval_frames << ',';
        if (interval_audit) {
            std::cout << queries << ',' << pruned << ',';
            for (const auto frame : {9u,15u,16u}) {
                if (workload == "crossing") std::cout << march_times[frame];
                std::cout << ',';
            }
        }
        std::cout << pass << ',' << workload << ',' << frames << ',' << warmup;
        for (const auto* times : {&march_times,&quartic_times})
            for (double percentile : {.5,.95,.99}) std::cout << ',' << dre::percentile(*times,percentile);
        std::cout << ',' << missed << ',' << extra << ',' << errors.size() << ','
                  << sum/errors.size() << ',' << dre::percentile(errors,.99) << ',' << maximum
                  << ',' << distant << ',' << march_hash << ',' << quartic_hash << '\n';
    }
}

void benchmark_reef_tail() {
    constexpr unsigned width = 320, height = 180, frames = 24, warmup = 5;
    constexpr std::size_t count = width*height;
    using Ns = std::chrono::nanoseconds;
    struct FrameRecord {
        GeometryWork work;
        ReefProfile profile;
        std::uint64_t color_hash{}, depth_hash{}, elapsed{};
    };
    std::vector<std::uint32_t> pixels(count), expected_pixels(count*frames);
    std::vector<float> depth(count), expected_depth(count*frames);
    std::array<FrameRecord,frames> records{};
    const auto trace = [&](const Camera& pose, std::span<std::uint32_t> color, std::span<float> z, ReefProfile* profile) {
        return render_geometry(GeometryEngine::torus_reef,Diagnostic::shaded,pose,width,height,
                               color,z,ReefTraversal::adaptive_guard,profile);
    };
    for (unsigned tick = 0; tick < frames; ++tick) {
        const auto offset = tick*count;
        trace(reef_pose("crossing",tick,frames),std::span(expected_pixels).subspan(offset,count),
              std::span(expected_depth).subspan(offset,count),nullptr);
    }
    std::cout << "pair,profiled,frame,elapsed_ns,bounded,queries,pruned,covered,fallbacks,"
                 "grazing_rays,grazing_quartics,grazing_ns,exit_rays,exit_quartics,exit_ns,"
                 "exhaustion_rays,exhaustion_quartics,exhaustion_ns,color,depth\n";
    for (unsigned pair = 0; pair < 3; ++pair) for (unsigned run = 0; run < 2; ++run) {
        const bool profiled = (run != 0) != (pair == 1);
        for (int tick = -int(warmup); tick < int(frames); ++tick) {
            const auto pose = reef_pose("crossing",tick,frames);
            ReefProfile profile;
            const auto start = Clock::now();
            const auto work = trace(pose,pixels,depth,profiled ? &profile : nullptr);
            const auto stop = Clock::now();
            if (tick < 0) continue;

            const auto offset = std::size_t(tick)*count;
            require(std::equal(pixels.begin(),pixels.end(),expected_pixels.begin()+offset) &&
                    std::equal(depth.begin(),depth.end(),expected_depth.begin()+offset),
                    "tail instrumentation changed the frame");
            const auto elapsed = std::chrono::duration_cast<Ns>(stop-start).count();
            std::uint64_t fallback_rays = 0, fallback_ns = 0;
            for (const auto& stage : profile.stages) {
                fallback_rays += stage.rays;
                fallback_ns += stage.nanoseconds;
            }
            require(!profiled || (fallback_rays == work.fallbacks && fallback_ns <= std::uint64_t(elapsed)),
                    "tail instrumentation disagrees with the fallback count or frame duration");
            records[tick] = {work,profile,image_checksum(pixels),depth_hash(depth),std::uint64_t(elapsed)};
        }
        for (unsigned tick = 0; tick < frames; ++tick) {
            const auto& frame = records[tick];
            const auto& work = frame.work;
            std::cout << pair << ',' << profiled << ',' << tick << ',' << frame.elapsed << ',' << work.bounded
                      << ',' << work.queries << ',' << work.pruned << ',' << work.covered << ',' << work.fallbacks;
            for (const auto& stage : frame.profile.stages)
                std::cout << ',' << stage.rays << ',' << stage.quartics << ',' << stage.nanoseconds;
            std::cout << ',' << frame.color_hash << ',' << frame.depth_hash << '\n';
        }
    }
}

void benchmark_vault(bool bounded = false) {
    constexpr unsigned width = 320, height = 180, frames = 24, warmup = 5;
    constexpr std::size_t count = width*height;
    std::array<std::vector<std::uint32_t>,2> pixels{std::vector<std::uint32_t>(count),std::vector<std::uint32_t>(count)};
    std::array<std::vector<float>,2> depths{std::vector<float>(count),std::vector<float>(count)};
    std::array<std::vector<double>,2> times;
    for (auto& samples : times) samples.reserve(frames);
    std::vector<double> errors;
    errors.reserve(count*frames);
    std::vector<std::uint8_t> prior_disagreement(count);
    const std::string_view candidate = bounded ? "bounded" : "sampled";
    std::cout << "pass,workload,width,height,warmup,frames,analytic_median_ms,analytic_p95_ms,analytic_p99_ms,";
    for (const auto field : {"_median_ms,","_p95_ms,","_p99_ms,"}) std::cout << candidate << field;
    std::cout << "analytic_queries," << candidate << "_queries,analytic_only," << candidate
              << "_only,shared,view_z_mae,view_z_p99,view_z_max,coverage_transition_disagreement,analytic_color,"
              << candidate << "_color,analytic_depth," << candidate << "_depth";
    if (bounded) std::cout << ",bounded_rejected";
    std::cout << '\n';
    for (bool moving : {false,true}) for (unsigned pass = 0; pass < 3; ++pass) {
        std::array<std::uint64_t,2> work{}, colors{14695981039346656037ull,14695981039346656037ull}, hashes = colors;
        std::uint64_t analytic_only = 0, sampled_only = 0, transitions = 0, rejected = 0;
        double sum = 0, maximum = 0;
        errors.clear();
        for (auto& samples : times) samples.clear();
        for (int tick = -int(warmup); tick < int(frames); ++tick) {
            auto pose = geometry_camera;
            if (moving) {
                const double phase = tick*(6.283185307179586/frames);
                pose.position = {1.05*std::sin(phase),.32*std::cos(phase),2.8*(1-std::cos(phase))};
                pose.yaw = -.13*std::sin(phase);
            }
            for (unsigned index = 0; index < times.size(); ++index) {
                const unsigned variant = pass == 1 ? 1-index : index;
                const auto traversal = variant == 0 ? CellTraversal::analytic
                                     : bounded ? CellTraversal::bounded : CellTraversal::sampled;
                const auto start = Clock::now();
                const auto metrics = render_geometry(GeometryEngine::cell_vault,Diagnostic::shaded,pose,width,height,
                    pixels[variant],depths[variant],ReefTraversal::full,nullptr,traversal);
                const auto stop = Clock::now();
                if (tick < 0) continue;
                times[variant].push_back(std::chrono::duration<double,std::milli>(stop-start).count());
                work[variant] += metrics.queries;
                rejected += metrics.pruned;
                colors[variant] = (colors[variant] ^ image_checksum(pixels[variant]))*1099511628211ull;
                hashes[variant] = depth_hash(depths[variant],hashes[variant]);
            }
            if (tick < 0) continue;
            if (bounded) require(pixels[0] == pixels[1] && depths[0] == depths[1],
                                 "bounded Vault changed the analytic frame");
            for (std::size_t i = 0; i < count; ++i) {
                const auto analytic = depths[0][i], sampled = depths[1][i];
                const bool disagreement = (analytic > 0) != (sampled > 0);
                transitions += tick > 0 && prior_disagreement[i] != disagreement;
                prior_disagreement[i] = disagreement;
                analytic_only += analytic > 0 && sampled == 0;
                sampled_only += analytic == 0 && sampled > 0;
                if (analytic <= 0 || sampled <= 0) continue;
                const double error = std::abs(1./analytic-1./sampled);
                sum += error;
                maximum = std::max(maximum,error);
                errors.push_back(error);
            }
        }
        std::cout << pass << ',' << (moving ? "moving" : "fixed") << ',' << width << ',' << height
                  << ',' << warmup << ',' << frames;
        for (const auto& samples : times)
            for (double quantile : {.5,.95,.99}) std::cout << ',' << dre::percentile(samples,quantile);
        require(!errors.empty(),"Vault benchmark produced no shared contacts");
        std::cout << ',' << work[0] << ',' << work[1] << ',' << analytic_only << ',' << sampled_only << ','
                  << errors.size() << ',' << sum/errors.size() << ',' << dre::percentile(errors,.99) << ','
                  << maximum << ',' << transitions << ',' << colors[0] << ',' << colors[1] << ','
                  << hashes[0] << ',' << hashes[1];
        if (bounded) std::cout << ',' << rejected;
        std::cout << '\n';
    }
}

}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--check") check();
        else if (argc == 2 && std::string_view(argv[1]) == "--reef") benchmark_reef();
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-contacts") benchmark_reef_contacts();
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-hybrid") benchmark_reef_contacts(ContactAudit::hybrid);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-exits") benchmark_reef_contacts(ContactAudit::exits);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-combined") benchmark_reef(ReefAudit::combined);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-adaptive") benchmark_reef(ReefAudit::adaptive);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-tail") benchmark_reef_tail();
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-squared") benchmark_reef(ReefAudit::squared);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-polynomial") benchmark_reef(ReefAudit::polynomial);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-intervals") benchmark_reef_contacts(ContactAudit::intervals);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-auto-intervals") benchmark_reef_contacts(ContactAudit::adaptive_intervals);
        else if (argc == 2 && std::string_view(argv[1]) == "--vault") benchmark_vault();
        else if (argc == 2 && std::string_view(argv[1]) == "--vault-bounded") benchmark_vault(true);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-annular") benchmark_reef_contacts(ContactAudit::annular);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-auto-annular") benchmark_reef_contacts(ContactAudit::adaptive_annular);
        else if (argc == 2 && std::string_view(argv[1]) == "--reef-banded") benchmark_reef_contacts(ContactAudit::banded);
        else if (argc == 1) benchmark();
        else throw std::invalid_argument("expected --check, --reef, --reef-contacts, --reef-hybrid, --reef-exits, --reef-combined, --reef-adaptive, --reef-tail, --reef-squared, --reef-polynomial, --reef-intervals, --reef-auto-intervals, --vault, --vault-bounded, --reef-annular, --reef-auto-annular, --reef-banded, or no arguments");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
