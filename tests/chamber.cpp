#include "dre/chamber/reference.hpp"
#include "dre/chamber/npcs.hpp"
#include "dre/chamber/world_lab.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace {
using namespace dre::chamber;
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool equal(Vec3 a, Vec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

void scenarios() {
    constexpr bool expected[][3]{{0,0,0},{0,1,0},{1,0,0},{0,0,1},
                                {1,1,0},{0,1,1},{1,1,1},{1,1,1}};
    Reference reference(80,60);
    const auto base = make_scene(Scenario::static_room);
    require(base.boxes.size() == 34 && base.tiles.size() == 240,"baseline geometry");
    for (unsigned i = 0; i < 8; ++i) {
        const auto scenario = static_cast<Scenario>(i+1);
        const auto scene = make_scene(scenario,17);
        require(scene.boxes.size() == base.boxes.size()+(i == 7 ? 17 : 0),"scenario geometry");
        const auto a = sample(scenario,0);
        const auto b = sample(scenario,89);
        require(!equal(a.camera.position,b.camera.position) == expected[i][0],"camera channel");
        require((box_yaw(scene.boxes[33],a) != box_yaw(scene.boxes[33],b)) == expected[i][1],"cube channel");
        require(!equal(a.moving.position,b.moving.position) == expected[i][2],"light channel");
        require((b.moving.power > 0) == expected[i][2],"light toggle");
        const auto work = reference.render(scene,a);
        require(work.depth_writes > 0 && work.depth_writes <= work.samples_covered &&
                work.samples_covered <= work.samples_tested,"work counters");
        const auto hash = image_checksum(reference.pixels());
        reference.render(scene,b);
        require((image_checksum(reference.pixels()) != hash) == (i != 0),"image changes");
        reference.render(scene,sample(scenario,0));
        require(image_checksum(reference.pixels()) == hash,"seek/repeat image");
    }
    const auto a = make_scene(Scenario::stress,2,0);
    const auto b = make_scene(Scenario::stress,2,0);
    const auto c = make_scene(Scenario::stress,2,1);
    require(equal(a.boxes.back().center,b.boxes.back().center) &&
            !equal(a.boxes.back().center,c.boxes.back().center),"stress seed");
}

void outdoor_rooms() {
    const auto street = make_room(Room::street,Scenario::static_room,0,baseline_seed);
    auto forest = make_room(Room::forest,Scenario::static_room,0,baseline_seed);
    require(std::ranges::any_of(street.boxes,[](const Box& box) { return box.half_extent.y > 10; }),
            "street should have tall buildings");
    require(std::ranges::any_of(forest.surfaces,[](const Surface& surface) {
        return !surface.emissive && surface.normal.y > .8 && surface.normal.y < .99;
    }),"forest should have sloped ground");
    require(std::ranges::count_if(forest.surfaces,[](const Surface& surface) { return surface.emissive; }) ==
            static_cast<std::ptrdiff_t>(forest.lights.size()*48) && !forest.lights.empty(),
            "forest should have luminous fruits and matching lights");
    Reference renderer(160,120);
    renderer.render(forest,room_state(Room::forest,Scenario::static_room,0));
    const auto lit = image_checksum(renderer.pixels());
    forest.lights.clear();
    renderer.render(forest,room_state(Room::forest,Scenario::static_room,0));
    require(lit != image_checksum(renderer.pixels()),"fruit must light visible surfaces");
}

void detail_environments() {
    constexpr Room rooms[]{Room::neon_district,Room::horizon,Room::chaos_chamber,Room::wilderness};
    constexpr Room baselines[]{Room::street,Room::forest,Room::throne,Room::forest};
    Reference renderer(160,120);
    for (unsigned i = 0; i < std::size(rooms); ++i) {
        const auto baseline = make_room(baselines[i],Scenario::static_room,0,baseline_seed);
        const auto state = room_state(rooms[i],Scenario::static_room,0);
        auto detail = default_detail;
        std::uint64_t last_image = 0;
        for (unsigned multiplier = 2; multiplier <= 4; ++multiplier) {
            const auto scene = make_room(rooms[i],Scenario::static_room,0,baseline_seed,{},detail);
            const auto target = multiplier*baseline.source_triangles();
            const bool horizon = rooms[i] == Room::horizon;
            require(horizon ? scene.source_triangles() == target+24 :
                    (scene.source_triangles() >= target && scene.source_triangles() < target+12),
                    "environment triangle budget");
            const auto walkable = std::ranges::count_if(scene.surfaces,&Surface::walkable);
            require((walkable > 0) == (rooms[i] == Room::wilderness || rooms[i] == Room::horizon),
                    "outdoor environments need walkable terrain");
            if (rooms[i] == Room::chaos_chamber) {
                require(std::ranges::count_if(scene.boxes,&Box::animated) > 1000,
                        "chaos chamber needs a dense moving workload");
                auto moved = room_state(rooms[i],Scenario::static_room,1);
                moved.camera = state.camera;
                renderer.render(scene,moved);
                const auto moving_image = image_checksum(renderer.pixels());
                renderer.render(scene,state);
                require(image_checksum(renderer.pixels()) != moving_image,"chaos workload must animate");
            }
            require(renderer.render(scene,state).depth_writes > 0,"environment renders no geometry");
            const auto image = image_checksum(renderer.pixels());
            require(image != last_image,"detail change should be visible");
            last_image = image;
            detail = next_detail(detail);
        }
        require(detail == default_detail,"detail cycle should wrap");
    }
}

void lab_portal() {
    const auto high_relief = make_world_lab();
    const auto medium_relief = make_world_lab(false,nullptr,LabRelief::medium);
    const auto low_relief = make_world_lab(false,nullptr,LabRelief::low);
    require(high_relief.surfaces.size() > medium_relief.surfaces.size() &&
            medium_relief.surfaces.size() > low_relief.surfaces.size(),"relief controls did not reduce triangles");
    require(high_relief.boxes.size() == low_relief.boxes.size(),"relief controls changed room boxes");
    const auto state = room_state(Room::world_lab,Scenario::static_room,0);
    require(near_lab_console(state.camera.position),"lab spawn cannot reach console");
    const auto aim = [](double x,double y) {
        Camera camera;
        camera.position = {-4.10+x,1.68,2.5};
        camera.pitch = std::atan2(1.24+.72*y+.6939740629158989*.074-camera.position.y,
                                  3.94+.6939740629158989*y-.72*.074-camera.position.z);
        return camera;
    };
    for (unsigned row=0;row<3;++row) {
        for (unsigned column=0;column<2;++column)
            require(aim_lab_button(aim(column ? -.58 : -2.69,.326-.28*row)) ==
                    static_cast<LabButton>(row*2+column),"console selector misses its button");
    }
    require(!aim_lab_button(aim(-1.63,.326)),"readout text activates a selector");
    require(aim_lab_button(aim(-1.64,-.619))==LabButton::graphics,"setup button misses its visual target");
    require(aim_lab_button(aim(-.66,-.619))==LabButton::cmr,"CMR shortcut misses its visual target");
    const auto controls = lab_graphic_controls();
    for (unsigned i=0;i<static_cast<unsigned>(LabGraphic::four_d);++i) {
        const auto count=controls[i].values.size();
        for (unsigned step=0;step<count;++step) {
            const auto x=.33+1.01*(i%3)-.43+(step+.5)*.86/count;
            const auto hit=aim_lab_graphic(aim(x,.395-.319*(i/3)));
            require(hit && static_cast<unsigned>(hit->control)==i && hit->step==step,
                    "console misses a graphics detent");
        }
    }
    const auto presets=lab_presets();
    require(presets.size()==5,"Top 5 preset count");
    for (unsigned row=0;row<presets.size();++row) {
        auto preset_camera=aim(1.41,.382-.273*row);
        preset_camera.position.x+=7.70;
        require(aim_lab_preset(preset_camera)==row,"preset button misses its visual target");
        preset_camera.position.x-=1.41;
        require(!aim_lab_preset(preset_camera),"preset label activates its button");
        for (unsigned step=0;step<presets[row].steps.size();++step)
            require(presets[row].steps[step]<controls[unsigned(LabGraphic::shading)+step].values.size(),
                    "preset step is outside the graphics control range");
    }
    auto camera=aim(2.35,.671);
    require(aim_lab_graphic(camera) && aim_lab_graphic(camera)->control==LabGraphic::four_d,
            "red 4D button cannot be targeted");
    camera.yaw=std::numbers::pi;
    require(!aim_lab_graphic(camera) && !aim_lab_button(camera),"console activated while looking away");
    std::size_t desk_start = 0;
    auto panel = make_world_lab(false,&desk_start,LabRelief::high,true);
    LabGraphicSteps steps{};
    set_lab_display(panel,desk_start,{},false,&steps);
    const auto initial_count = panel.surfaces.size();
    steps[static_cast<unsigned>(LabGraphic::shine)] = 6;
    set_lab_display(panel,desk_start,{},false,&steps);
    const auto changed_count = panel.surfaces.size();
    set_lab_display(panel,desk_start,{},false,&steps);
    require(panel.surfaces.size() == changed_count && changed_count > desk_start && initial_count > desk_start,
            "graphics desk readout accumulated geometry during edits");
    require(crosses_lab_portal({0,1.65,19},{0,1.65,20}),"valid far-wall crossing missed");
    require(crosses_lab_portal({2,1.65,19},{2,1.65,20}),"far wall retains a narrow arch");
    require(!crosses_lab_portal({0,1.65,20},{0,1.65,19}),"wall accepted rear approach");
    require(!crosses_lab_portal({8,1.65,19},{8,1.65,20}),"wall accepted crossing outside the room");
    require(!crosses_lab_portal({0,6,19},{0,6,20}),"wall accepted crossing above the room");
    auto through = make_world_lab(true);
    const auto before = through.source_triangles();
    const auto next = make_room(Room::street,Scenario::static_room,0,baseline_seed);
    const auto arrival = room_state(Room::street,Scenario::static_room,0);
    append_lab_destination(through,next,arrival);
    require(through.source_triangles() > before,"open wall did not show the selected level");
    auto lab_camera = Camera{};
    lab_camera.position = {0,1.68,19.78};
    require(cross_lab_wall(lab_camera,arrival.camera).position == arrival.camera.position,
            "far-wall transform does not match the destination seam");

    Reference renderer(320,240);
    std::size_t display_start = 0;
    auto lab = make_world_lab(false,&display_start);
    renderer.render(lab,state);
    const auto closed = image_checksum(renderer.pixels());
    renderer.render(lab,room_state(Room::world_lab,Scenario::static_room,8));
    require(image_checksum(renderer.pixels()) != closed,"lab tube sparks do not animate");
    auto console_view = state;
    console_view.camera.yaw = -.82;
    console_view.camera.pitch = -.09;
    renderer.render(lab,console_view);
    const auto empty_console = image_checksum(renderer.pixels());
    set_lab_display(lab,display_start,{"THE LABYRINTH","CORRIDOR ROUTE","GEN-001 SCALAR MATH"},false);
    renderer.render(lab,console_view);
    require(image_checksum(renderer.pixels()) != empty_console,"integrated monitor does not show the selected destination");
    renderer.render(make_world_lab(true),state);
    require(image_checksum(renderer.pixels()) != closed,"open portal has no visible feedback");
}

void lab_retained_frames() {
    std::size_t display_start = 0;
    auto lab = make_world_lab(true,&display_start);
    const auto initial = room_state(Room::world_lab,Scenario::static_room,0);
    Reference control(320,240), candidate(320,240);
    StaticBackdrop backdrop(0,BackdropPolicy::full_frame);
    const PixelRegion whole{0,0,320,240};
    const auto verify = [&](const Scene& baseline, const State& state, Diagnostic view, ProjectionUse expected) {
        control.render(baseline,state,view);
        candidate.render_backdrop_region(lab,state,whole,view,backdrop);
        require(backdrop.last_use() == expected,"unexpected full lab backdrop admission");
        require(std::ranges::equal(control.pixels(),candidate.pixels()),"lab color differs from full redraw");
        require(std::ranges::equal(control.inverse_depth(),candidate.inverse_depth()),"lab depth differs from full redraw");
    };

    auto unbatched = lab;
    unbatched.decorative_batches.clear();
    verify(unbatched,initial,Diagnostic::shaded,ProjectionUse::deferred);
    verify(unbatched,initial,Diagnostic::shaded,ProjectionUse::built);
    verify(unbatched,room_state(Room::world_lab,Scenario::static_room,8),Diagnostic::shaded,ProjectionUse::reused);
    auto moved = initial;
    moved.camera.position.z += 1.5;
    moved.camera.yaw += .6;
    verify(unbatched,moved,Diagnostic::shaded,ProjectionUse::deferred);
    verify(unbatched,moved,Diagnostic::shaded,ProjectionUse::built);
    set_lab_display(lab,display_start,{"THE LABYRINTH","CORRIDOR ROUTE","GEN-001 SCALAR MATH"},true);
    backdrop.invalidate();
    verify(lab,moved,Diagnostic::shaded,ProjectionUse::deferred);
    verify(lab,moved,Diagnostic::shaded,ProjectionUse::built);
    for (const auto view : {Diagnostic::depth,Diagnostic::wireframe}) {
        verify(lab,moved,view,ProjectionUse::deferred);
        verify(lab,moved,view,ProjectionUse::built);
    }
    const auto static_boxes = lab.boxes.size();
    const NpcCast cast(Room::world_lab,baseline_seed);
    const ShadingOptions shine{ShadingRate::full,TextureMode::authored,ShineMode::scalar};
    for (const unsigned tick : {8u,14u,20u}) {
        lab.boxes.resize(static_boxes);
        cast.emit(lab,NpcDetail::medium,tick);
        const auto state = room_state(Room::world_lab,Scenario::static_room,tick);
        control.render_experimental(lab,state,Diagnostic::shaded,shine);
        candidate.render_backdrop_region(lab,state,whole,Diagnostic::shaded,backdrop,0,shine,static_boxes);
        require(std::ranges::equal(control.pixels(),candidate.pixels()),"lab backdrop lost dynamic NPC color or shine");
        require(std::ranges::equal(control.inverse_depth(),candidate.inverse_depth()),"lab backdrop lost dynamic NPC depth");
    }
    candidate.render_layered(lab,moved,Diagnostic::shaded);
    control.render(lab,moved);
    require(std::ranges::equal(control.pixels(),candidate.pixels()),"layered lab color differs from full redraw");
    require(std::ranges::equal(control.inverse_depth(),candidate.inverse_depth()),"layered lab depth differs from full redraw");
    for (const auto& pose : {initial,moved}) {
        for (const auto shading : {ShadingOptions{}, ShadingOptions{ShadingRate::full,TextureMode::stone,ShineMode::banded}}) {
            control.render_experimental(lab,pose,Diagnostic::shaded,shading);
            const auto bands = candidate.render_banded(lab,pose,Diagnostic::shaded,shading);
            require(bands.depth_writes > 0,"banded lab drew nothing");
            require(std::ranges::equal(control.pixels(),candidate.pixels()),"banded lab color differs from full redraw");
            require(std::ranges::equal(control.inverse_depth(),candidate.inverse_depth()),"banded lab depth differs from full redraw");
        }
    }
}

void lab_readout_backdrop() {
    std::size_t suffix = 0;
    auto scene = make_world_lab(true,&suffix,LabRelief::high,true);
    Reference full(319,241), retained(319,241);
    StaticBackdrop backdrop(0,BackdropPolicy::full_frame);
    const PixelRegion whole{0,0,319,241};
    std::uint64_t revision = 0;
    for (const auto view : {Diagnostic::shaded,Diagnostic::depth,Diagnostic::wireframe}) {
        std::uint64_t before = 0;
        for (unsigned frame=0; frame<5; ++frame) {
            const LabSelections text = frame%2 ? LabSelections{"THRONE","STATIC","GEN-005"}
                                               : LabSelections{"LABYRINTH","CORRIDOR","GEN-001"};
            LabGraphicSteps settings{};
            settings[static_cast<unsigned>(LabGraphic::npc_detail)] = frame%3;
            settings[static_cast<unsigned>(LabGraphic::four_d)] = frame%2;
            set_lab_display(scene,suffix,text,true,&settings);
            auto state = room_state(Room::world_lab,Scenario::static_room,0);
            state.camera.yaw = -.70;
            state.camera.pitch = -.10;
            full.render(scene,state,view);
            if (view==Diagnostic::shaded && frame==1)
                require(image_checksum(full.pixels())!=before,"readout edit is outside the test viewport");
            before=image_checksum(full.pixels());
            retained.render_backdrop_region(scene,state,whole,view,backdrop,0,{},SIZE_MAX,true,
                                            {suffix,++revision});
            require(std::ranges::equal(full.pixels(),retained.pixels()),"readout replay differs in color");
            require(std::ranges::equal(full.inverse_depth(),retained.inverse_depth()),"readout replay differs in depth");
            if (frame>=2) require(backdrop.last_use()==ProjectionUse::reused,"readout edit invalidated the prefix");
        }
    }
}

void npc_casts() {
    constexpr Room rooms[]{Room::chamber,Room::throne,Room::street,Room::forest,Room::labyrinth,
        Room::wilderness,Room::neon_district,Room::horizon,Room::chaos_chamber};
    Reference renderer(240,180);
    for (const auto room : rooms) {
        auto scene = make_room(room,Scenario::static_room,0,baseline_seed);
        const NpcCast cast(room,baseline_seed);
        require(cast.size() > 0,"missing room cast");
        const auto state = room_state(room,Scenario::static_room,0);
        renderer.render(scene,state);
        const auto baseline = image_checksum(renderer.pixels());
        std::size_t parts = 0;
        const auto base_count = scene.boxes.size();
        auto detail = NpcDetail::low;
        std::uint64_t previous = baseline;
        for (unsigned tier = 0; tier < 3; ++tier) {
            cast.emit(scene,detail,0);
            const auto added = std::span<const Box>(scene.boxes).subspan(base_count);
            require(added.size() > parts,"NPC detail tier added no geometry");
            require(std::ranges::none_of(added,&Box::solid),"NPC should not obstruct the walking model");
            parts = added.size();
            renderer.render(scene,state);
            const auto image = image_checksum(renderer.pixels());
            require(image != previous,"NPCs or additional detail should be visible");
            scene.boxes.resize(base_count);
            previous = image;
            detail = next_npc_detail(detail);
        }
        require(detail == NpcDetail::low,"NPC detail did not wrap");
        cast.emit(scene,NpcDetail::high,31);
        renderer.render(scene,state);
        require(image_checksum(renderer.pixels()) != previous,"NPC animation did not change at a fixed camera");
        scene.boxes.resize(base_count);
        cast.emit(scene,NpcDetail::high,0);
        renderer.render(scene,state);
        require(image_checksum(renderer.pixels()) == previous,"NPC pose was not deterministic");
    }
}

void live_shading() {
    Scene scene;
    scene.boxes.push_back({{0,0,5},{3,2,.2},{55,65,75}});
    scene.stationary = {{0,0,0},{255,240,221},1};
    State state;
    state.camera.position = {0,0,0};
    state.camera.pitch = 0;
    Reference control(321,241), candidate(321,241);
    const auto same_depth = [&] {
        require(std::ranges::equal(control.inverse_depth(),candidate.inverse_depth()),
                "changing live shading changed visibility");
    };
    control.render(scene,state);
    candidate.render_experimental(scene,state,Diagnostic::shaded,{});
    require(std::ranges::equal(control.pixels(),candidate.pixels()),"default live shading differs from reference");

    ShadingOptions options;
    options.texture = TextureMode::stone;
    candidate.render_experimental(scene,state,Diagnostic::shaded,options);
    same_depth();
    require(!std::ranges::equal(control.pixels(),candidate.pixels()),"stone override has no effect");
    for (const auto rate : {ShadingRate::adaptive,ShadingRate::coarse}) {
        options.rate = rate;
        const auto work = candidate.render_experimental(scene,state,Diagnostic::shaded,options);
        require(work.shared_material_blocks > 0,"live 2x2 mode shaded no shared blocks");
        same_depth();
    }

    options.texture = TextureMode::flat;
    const ShadingOptions flat{ShadingRate::full,TextureMode::flat,ShineMode::off};
    const auto full_flat=control.render_banded(scene,state,Diagnostic::shaded,flat);
    for (const auto rate:{ShadingRate::adaptive,ShadingRate::coarse}) {
        const ShadingOptions alternate{rate,TextureMode::flat,ShineMode::off};
        const auto aliased=candidate.render_banded(scene,state,Diagnostic::shaded,alternate);
        require(std::ranges::equal(control.pixels(),candidate.pixels()) &&
                aliased.faces_submitted==full_flat.faces_submitted &&
                aliased.samples_tested==full_flat.samples_tested,
                "flat rate switched the pipeline or changed output");
        same_depth();
    }
    control.render(scene,state);
    options.shine = ShineMode::scalar;
    const auto scalar = candidate.render_experimental(scene,state,Diagnostic::shaded,options);
    require(scalar.shared_material_blocks == 0,"flat texture should bypass material sharing");
    same_depth();
    require(!std::ranges::equal(control.pixels(),candidate.pixels()),"scalar shine has no effect");
    const auto scalar_shine = image_checksum(candidate.pixels());
    options.shine = ShineMode::lookup;
    candidate.render_experimental(scene,state,Diagnostic::shaded,options);
    same_depth();
    require(scalar_shine == image_checksum(candidate.pixels()),"aligned lookup shine differs from scalar");
    options.shine = ShineMode::ggx_mul;
    candidate.render_experimental(scene,state,Diagnostic::shaded,options);
    same_depth();
    require(scalar_shine == image_checksum(candidate.pixels()),"aligned multiplication GGX differs from scalar");
    std::array<std::uint64_t,3> styles{};
    unsigned index = 0;
    for (const auto style : {ShineMode::reflection,ShineMode::satin,ShineMode::banded}) {
        options.shine = style;
        candidate.render_experimental(scene,state,Diagnostic::shaded,options);
        same_depth();
        require(!std::ranges::equal(control.pixels(),candidate.pixels()),"stylized shine has no effect");
        styles[index++] = image_checksum(candidate.pixels());
    }
    require(styles[0] != styles[1] && styles[0] != styles[2] && styles[1] != styles[2],
            "stylized shine modes produced the same image");
    auto angled = state;
    angled.camera.position.x = 1.5;
    angled.camera.position.z = 2;
    scene.stationary.position.x = -.9;
    options.shine = ShineMode::scalar;
    control.render_experimental(scene,angled,Diagnostic::shaded,options);
    options.shine = ShineMode::ggx_mul;
    candidate.render_experimental(scene,angled,Diagnostic::shaded,options);
    same_depth();
    for (std::size_t i = 0; i < control.pixels().size(); ++i) {
        for (const unsigned shift : {0u,8u,16u}) {
            const auto channel = [shift](std::uint32_t pixel) { return int((pixel>>shift)&255); };
            require(std::abs(channel(control.pixels()[i])-channel(candidate.pixels()[i])) <= 1,
                    "angled multiplication GGX exceeded one channel level");
        }
    }
    control.render(scene,state);
    candidate.render_region(scene,state,{0,0,1,1});
    require(std::ranges::equal(control.pixels(),candidate.pixels()),"regional redraw retained experimental shading");
}

void projection() {
    Reference reference(64,48);
    State state;
    state.camera.position = {0,0,0};
    state.camera.pitch = 0;
    constexpr std::size_t center = 24*64+32;
    Scene scene;
    scene.boxes = {{{0,0,4},{1,1,.25},{50,100,150}},
                   {{0,0,8},{2,2,.25},{150,100,50}}};
    auto work = reference.render(scene,state);
    require(work.samples_covered > work.depth_writes,"occluded samples");
    require(std::abs(reference.inverse_depth()[center]-1/3.75) < 1e-7,"inverse depth");
    const auto nearest = reference.pixels()[center];
    std::reverse(scene.boxes.begin(),scene.boxes.end());
    reference.render(scene,state);
    require(reference.pixels()[center] == nearest,"depth independent of submission order");

    // The visible right face straddles the near plane and the left frustum boundary.
    scene.boxes = {{{-.15,0,.17},{.09,.07,.14},{200,150,100}}};
    work = reference.render(scene,state);
    require(work.depth_writes > 0 && work.depth_writes < 64*48,"near and side clipping");
    for (float z : reference.inverse_depth()) require(z >= 0 && z <= 10.000001,"clipped inverse depth");
    scene.boxes[0].center.z = -.5;
    require(reference.render(scene,state).depth_writes == 0,"geometry behind camera");
    scene.boxes[0].center.z = 61;
    require(reference.render(scene,state).depth_writes == 0,"far plane");

    const auto room = make_scene(Scenario::static_room);
    const auto room_state = sample(Scenario::static_room,0);
    reference.render(room,room_state,Diagnostic::depth);
    for (auto pixel : reference.pixels())
        require((pixel&0xffffffu) == (pixel&0xffu)*0x010101u,"depth is gray");
    reference.render(room,room_state,Diagnostic::wireframe);
    require(std::ranges::find(reference.pixels(),0xffc1e8eau) != reference.pixels().end(),"visible wires");
    try {
        reference.render(room,room_state,Diagnostic::visual_error);
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error("reserved diagnostic accepted");
}

void row_occlusion() {
    Reference control(101,73), candidate(101,73,true);
    Scene scene;
    scene.boxes = {{{0,0,3},{4,4,.25},{200,50,50}},
                   {{0,0,3},{4,4,.25},{50,200,50}},
                   {{0,0,5},{6,6,.25},{50,50,200}}};
    State state;
    const auto compare = [&](Diagnostic mode) {
        const auto expected = control.render(scene,state,mode);
        const auto actual = candidate.render(scene,state,mode);
        require(std::ranges::equal(control.pixels(),candidate.pixels()),"occlusion color mismatch");
        require(std::ranges::equal(control.inverse_depth(),candidate.inverse_depth()),"occlusion depth mismatch");
        require(expected.depth_writes == actual.depth_writes,"occlusion changed depth winners");
        return actual.samples_occluded;
    };
    require(compare(Diagnostic::shaded) > 0,"expected covered blocks to reject far samples");
    require(compare(Diagnostic::wireframe) > 0,"expected wireframe occlusion");
    scene.boxes.erase(scene.boxes.begin(),scene.boxes.begin()+2);
    require(compare(Diagnostic::wireframe) == 0,"occlusion floors survived framebuffer clear");
}

void box_occlusion() {
    Reference control(101,73), candidate(101,73,OcclusionPolicy::box_depth);
    Scene scene;
    scene.boxes = {{{0,0,3},{4,4,.25},{200,50,50}},
                   {{0,0,5},{.5,.5,.25},{50,50,200}},
                   {{0,0,.18},{.05,.05,.12},{50,200,50}}};
    State state;
    state.camera.position = {0,0,0};
    state.camera.pitch = 0;
    const auto compare = [&](Diagnostic mode) {
        const auto expected = control.render(scene,state,mode);
        const auto actual = candidate.render(scene,state,mode);
        require(std::ranges::equal(control.pixels(),candidate.pixels()),"box occlusion color mismatch");
        require(std::ranges::equal(control.inverse_depth(),candidate.inverse_depth()),"box occlusion depth mismatch");
        require(expected.depth_writes == actual.depth_writes,"box occlusion changed depth winners");
        require(expected.faces_submitted == actual.faces_submitted+6*actual.boxes_occluded,
                "box occlusion face count");
        return actual.boxes_occluded;
    };
    require(compare(Diagnostic::shaded) == 1,"expected only the hidden box to be skipped");
    require(compare(Diagnostic::wireframe) == 1,"expected hidden wireframe box to be skipped");
    scene.boxes.erase(scene.boxes.begin());
    require(compare(Diagnostic::shaded) == 0,"box query reused stale depth");

    Reference cells(101,73,OcclusionPolicy::cell_depth);
    scene.boxes = {{{0,0,3},{4,4,.25},{200,50,50}}};
    const Surface panel{{Vec3{-.5,-.5,5},Vec3{0,.5,5},Vec3{.5,-.5,5}},
                        {0,0,-1},{50,50,200}};
    scene.surfaces.assign(9,panel);
    const auto compare_cells = [&](std::uint64_t skipped) {
        const auto expected = control.render(scene,state);
        const auto actual = cells.render(scene,state);
        require(std::ranges::equal(control.pixels(),cells.pixels()),"cell occlusion color mismatch");
        require(std::ranges::equal(control.inverse_depth(),cells.inverse_depth()),"cell occlusion depth mismatch");
        require(expected.faces_submitted == actual.faces_submitted+skipped,"cell occlusion face count");
        require(actual.surfaces_occluded == skipped,"cell occlusion rejected the wrong group");
    };
    compare_cells(9);
    for (auto& point : scene.surfaces.front().vertices) point.z = 2;
    compare_cells(1);
    scene.boxes.clear();
    compare_cells(0);
}
}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--row-occlusion") {
            row_occlusion();
            return 0;
        }
        if (argc == 2 && std::string_view(argv[1]) == "--box-occlusion") {
            box_occlusion();
            return 0;
        }
        scenarios();
        projection();
        outdoor_rooms();
        detail_environments();
        live_shading();
        npc_casts();
        lab_portal();
        lab_retained_frames();
        lab_readout_backdrop();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
