#include "menu.hpp"
#include "geometry_lab.hpp"
#include "cmr_lab.hpp"

#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
using namespace dre::chamber;
void require(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}
}

int main() {
    try {
        Selection selection;
        require(!selection.activate(start_item),"start without a room and experiment");
        require(menu_hit(320,240,30,61,selection) == 0 && menu_room(0) == Room::world_lab,"hub is not first");
        selection.activate(0);
        selection.navigate(MenuMove::tab);
        require(selection.focus == start_item && selection.activate(start_item),"hub should launch directly");
        selection.activate(1);
        require(!selection.has_motion() && menu_room(*selection.room) == Room::street &&
                !selection.activate(start_item),"street selection must still require an experiment");
        selection.activate(3);
        require(selection.has_motion() && menu_room(*selection.room) == Room::chamber,"throne room missing");
        selection.navigate(MenuMove::tab);
        require(selection.focus == motion_item,"keyboard must reach motion setting");
        selection.navigate(MenuMove::right);
        require(selection.motion == Scenario::cube,"could not select cube motion");
        selection.activate(motion_previous);
        require(selection.motion == Scenario::static_room,"left selector did not reverse");
        selection.activate(motion_previous);
        require(selection.motion == Scenario::stress,"motion selector did not wrap");
        selection.navigate(MenuMove::tab);
        require(selection.focus == experiment_first+12,"keyboard must reach experiment list");
        selection.activate(experiment_first+9);
        selection.navigate(MenuMove::tab);
        require(selection.focus == start_item && selection.activate(start_item),"start gate blocked valid selection");
        require(menu_hit(640,480,30,382,selection) == motion_previous && menu_hit(640,480,490,420,selection) == start_item,
                "scaled menu hit targets differ from layout");
        require(menu_hit(320,240,180,74,selection) == experiment_first+9,"tile replay is inaccessible");
        selection.activate(2);
        selection.activate(motion_item);
        require(!selection.has_motion() && selection.motion == Scenario::stress,
                "outdoor room should leave stored throne motion alone");
        require(menu_hit(320,240,30,108,selection) == 4 && menu_room(4) == Room::throne &&
                menu_hit(320,240,30,120,selection) == 5 && menu_room(5) == Room::labyrinth,
                "world laboratory rooms are inaccessible");
        selection.activate(5);
        require(selection.has_motion() && selection.activate(start_item),"labyrinth cannot launch from menu");
        for (int index = 6; index < passage_item; ++index) {
            require(menu_hit(320,240,30,61+12*index,selection) == index &&
                    environment_id(menu_room(index)) == (index == 9 ? 3u : unsigned(index-2)),"detail environment menu slot");
            selection.activate(index);
            require(!selection.has_motion() && selection.activate(start_item),"detail environment cannot launch");
        }
        require(menu_hit(320,240,30,181,selection) == passage_item,"passage menu row");
        selection.activate(passage_item);
        require(menu_room(passage_item) == Room::dimensional_passage && !selection.has_motion() &&
                selection.activate(start_item,true),"passage does not launch as an ordinary destination");
        for (const auto id : {hd_experiment,fx_experiment}) {
            const auto item = experiment_first+int(id)-1;
            selection.select_category(4);
            require(menu_hit(320,240,180,74+13*(int(id)-int(hd_experiment)),selection) == item,
                    "live experiment menu hit");
            selection.activate(item);
            require(selection.activate(start_item),"live experiment failed to launch");
            require(run_preview(id,baseline_seed).status == "LIVE RENDER EXPERIMENT","live experiment help missing");
        }
        for (int category = 0; category < category_count; ++category) {
            const int tab = category_first+category;
            require(menu_hit(320,240,12+44*category,35,selection) == tab,"category hit target");
            const auto selected = selection.experiment;
            selection.activate(tab);
            require(selection.category == category && selection.experiment == selected,
                    "browsing a category changed the launch selection");
            const auto first = menu_hit(320,240,180,61,selection);
            require(first && *first >= experiment_first && *first < start_item,"empty category");
            selection.activate(*first);
            selection.navigate(MenuMove::down);
            const auto second = menu_hit(320,240,180,74,selection);
            require(selection.focus == second.value_or(start_item),"keyboard order differs from displayed rank");
        }
        require(run_preview(16,baseline_seed).status.starts_with("RECORDED RESEARCH"),
                "recorded result should be identified");
        Selection catalog;
        catalog.select_category(0);
        catalog.navigate(MenuMove::down);
        require(menu_hit(320,240,180,74,catalog) == experiment_first+geometry_experiment_first-1,
                "geometry engines must be visible on the first scene page");
        for (int row = 1; row < 6; ++row) catalog.navigate(MenuMove::down);
        require(menu_hit(320,240,180,61,catalog) == catalog.focus &&
                catalog.focus == experiment_first+hyper_experiment-1,
                "crossing a page boundary did not move the visible experiment rows");
        Selection setup;
        setup.activate(1);
        require(setup.activate(start_item,true),"main menu requires an experiment for ordinary play");
        require(!setup.activate(start_item),"portal launched without an experiment");
        setup.cycle_category(-1);
        require(setup.category == category_count-1,"previous research category did not wrap");
        setup.cycle_category(1);
        require(setup.category == 0,"next research category did not wrap");
        setup.activate(6);
        setup.activate(experiment_first+hd_experiment-1);
        require(setup.launch_settings().shading.rate == ShadingRate::adaptive &&
                setup.launch_settings().shading.texture == TextureMode::stone,"HD launch preset disappeared");
        setup.adjust_settings(SDLK_F2,false);
        setup.adjust_settings(SDLK_F3,false);
        setup.adjust_settings(SDLK_F4,false);
        setup.adjust_settings(SDLK_F5,false);
        setup.adjust_settings(SDLK_F6,false);
        setup.adjust_settings(SDLK_F7,true);
        setup.adjust_settings(SDLK_F8,false);
        const auto launch = setup.launch_settings();
        require(launch.npcs && launch.npc_detail == NpcDetail::high && launch.detail == Detail::triple_density &&
                launch.shading.rate == ShadingRate::coarse && launch.shading.texture == TextureMode::flat &&
                launch.shading.shine == ShineMode::banded && launch.paused,"menu settings did not carry into launch");
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> view(
            SDL_CreateRGBSurfaceWithFormat(0,320,240,32,SDL_PIXELFORMAT_ARGB8888),SDL_FreeSurface);
        require(bool(view),"could not allocate view-control test surface");
        for (unsigned selected=0;selected<lab_view_names.size();++selected) {
            const auto mode=static_cast<Diagnostic>(selected);
            for (const auto level : {0,255}) {
                const auto backing=SDL_MapRGB(view->format,level,level,level);
                SDL_FillRect(view.get(),nullptr,backing);
                draw_lab_view(*view,mode,true);
                for (unsigned i=0;i<lab_view_names.size();++i) {
                    const auto x=30+48*i;
                    const auto* row=static_cast<const Uint32*>(view->pixels)+220*(view->pitch/4);
                    const auto color=i==selected ? SDL_MapRGB(view->format,126,222,214)
                                                 : SDL_MapRGB(view->format,41,57,69);
                    require(row[x]==color && lab_view_hit(320,240,x,220,true)==static_cast<Diagnostic>(i),
                            "diagnostic control inherits scene brightness or misses a detent");
                }
            }
        }
        require(!lab_view_hit(320,240,270,220),"engine-only diagnostic appears in the reference selector");
        for (unsigned id = 1; id <= experiment_count; ++id)
            require(!menu_experiment_name(id-1).empty() && !run_preview(id,baseline_seed).rows.empty(),
                    "portal catalog entry has no experiment results");
        require(!lab_view_hit(320,240,20,222),"view selector covers unrelated input");
        require(lab_graphics_hit(640,480,350,95)==SDLK_c,"CMR graphics entry misses its button");
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> cmr_source(
            SDL_CreateRGBSurfaceWithFormat(0,160,120,32,SDL_PIXELFORMAT_ARGB8888),SDL_FreeSurface);
        require(bool(cmr_source),"could not allocate CMR reuse test surface");
        CmrLab cmr(320,240);
        cmr.enter();
        require(!cmr.render(*cmr_source,*view,0,16) && cmr.render(*cmr_source,*view,0,16),
                "CMR did not retain consecutive held frames");
        cmr.camera().yaw+=.05;
        require(!cmr.render(*cmr_source,*view,0,16),"CMR retained a stale camera frame");
        cmr.key(SDLK_F8,1);
        require(!cmr.render(*cmr_source,*view,.02,16) && !cmr.render(*cmr_source,*view,.02,16),
                "CMR reused pixels during changing phase");
        cmr.key(SDLK_F8,1);
        require(!cmr.render(*cmr_source,*view,0,16) && cmr.render(*cmr_source,*view,0,16),
                "CMR failed to reuse after pausing phase");
        cmr.leave();
        cmr.enter();
        require(!cmr.render(*cmr_source,*view,0,16),"CMR assumed borrowed pixels survived a backend switch");
        require(cmr.click(260,178) && !cmr.render(*cmr_source,*view,0,16) &&
                !cmr.render(*cmr_source,*view,0,16),"CMR frame reuse switch did not force rendering");
        PerformanceSettings performance;
        require(lab_graphics_hit(640,480,350,182) == SDLK_u &&
                lab_graphics_hit(640,480,470,28) == switch_lab_page,
                "graphics panel scaled hit targets differ from layout");
        require(move_graphics_focus(SDLK_F2,MenuMove::right) == SDLK_F10 &&
                move_graphics_focus(SDLK_F10,MenuMove::down) == SDLK_u,"graphics panel keyboard grid");
        for (unsigned scale : {75u,50u,100u}) {
            require(performance.adjust(SDLK_u) && performance.scale == scale,"render scale cycle");
        }
        for (auto mode : {LabPipeline::serial,LabPipeline::layered,LabPipeline::banded,LabPipeline::automatic}) {
            require(performance.adjust(SDLK_p) && performance.pipeline == mode,"pipeline cycle");
        }
        require(performance.adjust(SDLK_y) && performance.reuse,"exact frame reuse toggle");
        for (auto detail : {LabRelief::medium,LabRelief::low,LabRelief::high}) {
            require(performance.adjust(SDLK_k) && performance.relief == detail,"relief detail cycle");
        }
        Selection portal;
        press_lab_button(portal,LabButton::room_next);
        require(portal.room == 1 && !portal.ready(),"first portal selection should leave the arch closed");
        press_lab_button(portal,LabButton::room_previous);
        require(portal.room == room_count-1,"portal destination cycle wrapped into the hub");
        for (unsigned i = 0; i < 3; ++i) press_lab_button(portal,LabButton::room_next);
        require(portal.room == 3 && portal.has_motion(),"portal destination cycle missed the throne");
        press_lab_button(portal,LabButton::scenario_next);
        press_lab_button(portal,LabButton::experiment_previous);
        require(portal.ready() && portal.motion == Scenario::cube && portal.experiment == experiment_count-1,
                "portal console did not retain scenario and experiment");
        require(preview_pages({"",std::vector<std::string>(18)}) == 2,"preview paging lost rows");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
