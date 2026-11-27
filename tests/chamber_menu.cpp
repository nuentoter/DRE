#include "menu.hpp"

#include <iostream>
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
        selection.activate(0);
        require(!selection.has_motion() && menu_room(*selection.room) == Room::street &&
                !selection.activate(start_item),"street selection must still require an experiment");
        selection.activate(2);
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
        require(selection.focus == experiment_first,"keyboard must reach experiment list");
        selection.activate(experiment_first+9);
        selection.navigate(MenuMove::tab);
        require(selection.focus == start_item && selection.activate(start_item),"start gate blocked valid selection");
        require(menu_hit(640,480,30,248) == motion_previous && menu_hit(640,480,490,420) == start_item,
                "scaled menu hit targets differ from layout");
        require(menu_hit(320,240,180,184) == experiment_first+9,"last experiment is inaccessible");
        selection.activate(1);
        selection.activate(motion_item);
        require(!selection.has_motion() && selection.motion == Scenario::stress,
                "outdoor room should leave stored throne motion alone");
        require(preview_pages({"",std::vector<std::string>(18)}) == 2,"preview paging lost rows");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
