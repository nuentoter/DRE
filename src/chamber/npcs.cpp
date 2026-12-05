#include "dre/chamber/npcs.hpp"
#include "worlds.hpp"

#include <cmath>
#include <numbers>
#include <utility>

namespace dre::chamber {
namespace {
constexpr Color gold{240,180,52}, steel{143,163,185}, dark{42,35,49}, lamp{89,246,234};

struct Model {
    Scene& scene;
    Vec3 origin, forward;
    double scale;
    NpcDetail detail;

    void part(Vec3 offset, Vec3 half, Color color, bool emissive = false) const {
        const Vec3 right{forward.z,0,-forward.x};
        const Vec3 at = origin+(right*offset.x+Vec3{0,offset.y,0}+forward*offset.z)*scale;
        if (forward.x != 0) std::swap(half.x,half.z);
        scene.boxes.push_back({at,half*scale,color,0,false,emissive,false});
    }
    bool medium() const { return detail != NpcDetail::low; }
    bool high() const { return detail == NpcDetail::high; }
};

void person(const Model& model, Color coat, double stride, bool seated, bool guard, bool carrying) {
    constexpr Color skin{210,157,116};
    const double waist = seated ? .29 : .83;
    const double head = waist+.69;
    model.part({0,waist+.24,0},{.22,.26,.13},coat);
    model.part({0,head,0},{.135,.15,.125},skin);
    for (const double side : {-1.,1.}) {
        const double step = side*stride;
        model.part({side*.12,seated ? -.03 : .42,seated ? .18 : step},{.088,seated ? .11 : .38,.11},dark);
        model.part({side*.29,waist+.28,-step*.7},{.075,.21,.075},coat);
        if (model.medium()) {
            model.part({side*.12,seated ? -.32 : .075,seated ? .39 : step+.045},{.091,.075,.135},dark);
            model.part({side*.29,waist+.02,-step*.7},{.064,.063,.065},skin);
        }
        if (model.high()) {
            model.part({side*.05,head+.02,.124},{.017,.016,.01},dark);
            model.part({side*.19,waist+.41,-step*.32},{.065,.044,.137},coat);
        }
    }
    if (seated) model.part({0,head+.17,0},{.143,.062,.13},gold);
    else model.part({0,head+.12,0},{.135,.065,.125},guard ? steel : dark);
    if (guard) model.part({.36,.93,.08},{.027,.66,.025},steel);
    if (carrying) model.part({0,waist+.26,-.18},{.17,.22,.095},{87,98,66});
    if (model.medium()) {
        model.part({0,waist+.07,.01},{.225,.038,.14},seated || guard ? gold : dark);
        if (seated)
            for (double x : {-.10,0.,.10}) model.part({x,head+.24,.10},{.026,.043,.027},gold);
    }
    if (model.high()) {
        model.part({0,head-.025,.132},{.024,.033,.027},skin);
        for (double y : {.19,.28,.37})
            model.part({0,waist+y,.139},{.025,.025,.012},seated || guard ? gold : steel);
    }
}

void animal(const Model& model, Color fur, double stride, bool squirrel) {
    const double tail = squirrel ? .43 : .16;
    model.part({0,.16,0},{.12,.115,.23},fur);
    model.part({0,.19,.23},{.09,.084,.102},fur);
    model.part({0,tail,-.33},{.06,squirrel ? .24 : .032,.17},fur);
    if (model.medium()) {
        for (double side : {-1.,1.}) {
            model.part({side*.065,.27,.22},{.031,.051,.03},fur);
            for (double direction : {-1.,1.})
                model.part({side*.086,.036,direction*.14+side*direction*stride*.42},{.041,.032,.059},fur);
        }
    }
    if (model.high()) {
        for (double side : {-1.,1.}) model.part({side*.086,.215,.25},{.014,.015,.018},dark);
        model.part({0,.18,.335},{.032,.023,.023},{174,107,102});
        model.part({0,tail+(squirrel ? .18 : 0),-.46},{.045,.045,.085},fur);
    }
}

void bird(const Model& model, Color feathers, double flap) {
    model.part({0,0,0},{.12,.09,.19},feathers);
    model.part({0,.045,.18},{.082,.077,.092},feathers);
    for (double side : {-1.,1.}) {
        model.part({side*.24,flap*.11,-.05},{.18,.035,.125},feathers);
        if (model.medium()) model.part({side*.46,flap*.21,-.10},{.084,.027,.09},feathers);
    }
    if (model.medium()) {
        model.part({0,.035,.297},{.035,.025,.044},gold);
        model.part({0,-.015,-.235},{.063,.032,.091},feathers);
    }
    if (model.high()) {
        for (double side : {-1.,1.}) {
            model.part({side*.076,.073,.202},{.015,.016,.016},dark);
            model.part({side*.39,flap*.18,-.18},{.091,.023,.047},steel);
        }
    }
}

void drone(const Model& model, Color color) {
    model.part({0,0,0},{.29,.18,.25},color);
    model.part({0,0,.255},{.18,.05,.02},lamp,true);
    for (double side : {-1.,1.}) {
        model.part({side*.40,0,0},{.135,.06,.13},steel);
        if (model.medium()) model.part({side*.40,-.065,0},{.089,.039,.091},gold,true);
        if (model.high()) {
            model.part({side*.40,.09,0},{.13,.04,.048},color);
            model.part({side*.42,-.025,.133},{.034,.027,.015},lamp,true);
        }
    }
    if (model.high()) model.part({0,.27,-.13},{.025,.1,.025},steel);
}
}

NpcCast::NpcCast(Room room, std::uint32_t seed, MazeConfig maze) : room_(room) {
    constexpr Color clothes[]{{188,82,104},{65,158,183},{201,145,67},{103,165,120},{160,121,187}};
    constexpr Color fur{132,83,54}, soot{103,94,106}, plumage{201,213,226};
    const auto add = [&](Role role, Vec3 center, Vec3 travel, Color color, double scale, unsigned period) {
        seed = seed*1664525u+1013904223u;
        actors_.push_back({role,center,travel,color,scale,period,(seed>>8)%period});
    };
    switch (room) {
        case Room::dimensional_passage: break;
        case Room::world_lab:
            add(Role::worker,{-5.1,0,4.4},{.55,0,.36},clothes[2],1,225);
            add(Role::drone,{4.7,2.4,8.8},{.50,.30,.60},clothes[1],.84,180);
            break;
        case Room::chamber:
        case Room::throne: {
            const double span = room == Room::throne ? 1.5 : 1.;
            add(Role::king,{0,room == Room::throne ? 2.82 : 1.69,17.85*span},{},{119,42,91},1.08,270);
            for (double side : {-1.,1.}) {
                add(Role::guard,{side*2.45*span,0,7*span},{},steel,1.06,180);
                add(Role::guard,{side*2.72*span,0,15.65*span},{},steel,1.04,210);
                add(Role::courtier,{side*1.8*span,0,11.25*span},{0,0,.9},clothes[side < 0 ? 2 : 4],1,280);
                add(Role::courtier,{side*1.45*span,0,6.5*span},{.18,0,.52},clothes[side < 0 ? 0 : 3],.98,240);
            }
            break;
        }
        case Room::street:
        case Room::neon_district:
            for (double side : {-1.,1.}) {
                for (unsigned i = 0; i < 15; ++i)
                    add(room == Room::street || i%3 != 0 ? Role::citizen : Role::worker,
                        {side*(3.83+.51*(i%2)),.15,4.5+4.1*i},{0,0,1.8+.45*(i%3)},
                        clothes[(i+(side > 0 ? 2 : 0))%5],.90+.08*(i%3),250+22*i);
                for (unsigned i = 0; i < 4; ++i)
                    add(Role::rat,{side*3.1,0,7.+9*i},{.35,0,1.4},soot,.81,180+15*i);
            }
            break;
        case Room::forest:
        case Room::wilderness:
            for (unsigned i = 0; i < 10; ++i) {
                const double side = i%2 ? -1. : 1.;
                add(Role::bird,{side*(1.7+.48*i),2.7+.28*(i%3),6.+3.4*i},{2.4,.45,2.1},plumage,.86,220+18*i);
                add(Role::squirrel,{side*(1.2+.45*(i%4)),0,5.+3.25*i},{.75,0,.85},fur,1.05,140+9*i);
            }
            break;
        case Room::horizon:
            for (unsigned i = 0; i < 6; ++i) {
                const double side = i%2 ? -1. : 1.;
                add(Role::bird,{side*(3.+2*i),3.+.5*i,10.+3.8*i},{5.5,.65,3.8},plumage,1.3,320+25*i);
                add(Role::hiker,{side*(1.9+.95*i),0,8.+3.6*i},{.6,0,1.4},clothes[i%5],1,310+13*i);
            }
            break;
        case Room::labyrinth: {
            const double cell = maze.spacing, center = (maze.size/2+.5)*cell;
            const double approach = center-2*cell;
            for (double side : {-1.,1.}) {
                add(Role::guard,{center+side*.63*cell,0,center+.36*cell},{0,0,.11*cell},steel,.97,220);
                add(Role::rat,{center+side*.28*cell,0,center-.65*cell},{.12*cell,0,.09*cell},soot,.92,170);
                add(Role::rat,{approach+side*.30*cell,0,cell*.68},{.055*cell,0,.19*cell},soot,.85,150);
            }
            break;
        }
        case Room::chaos_chamber:
            for (unsigned i = 0; i < 20; ++i)
                add(Role::drone,{(i%2 ? -1. : 1.)*(1.1+.28*(i%5)),1.05+.34*(i%4),4.+2.25*i},
                    {1.15,.38,1.35},clothes[i%5],1.2,155+12*i);
            break;
    }
}

void NpcCast::emit(Scene& scene, NpcDetail detail, std::uint64_t tick) const {
    constexpr double turn = 2*std::numbers::pi;
    for (const auto& actor : actors_) {
        const double t = double((tick%actor.period+actor.phase)%actor.period)*turn/actor.period;
        const double direction = std::cos(t);
        Vec3 at = actor.center+actor.travel*std::sin(t);
        at.y += outdoor_npc_ground(room_,at.x,at.z);
        const auto pace = double((tick%120+actor.phase)%120)*turn/120;
        const bool moving = actor.travel.x != 0 || actor.travel.z != 0;
        const double stride = moving ? .16*std::sin(pace*2) : 0;
        if (actor.role == Role::drone) at.y += .14*std::sin(pace*2);
        const Vec3 facing = std::abs(actor.travel.x) > std::abs(actor.travel.z)
            ? Vec3{std::copysign(1.,direction*actor.travel.x),0,0}
            : Vec3{0,0,moving ? std::copysign(1.,direction*actor.travel.z) : -1.};
        const Model model{scene,at,facing,actor.scale,detail};
        switch (actor.role) {
            case Role::bird: bird(model,actor.color,std::sin(pace*5)); break;
            case Role::squirrel:
            case Role::rat: animal(model,actor.color,stride,actor.role == Role::squirrel); break;
            case Role::drone: drone(model,actor.color); break;
            default:
                person(model,actor.color,stride,actor.role == Role::king,actor.role == Role::guard,
                       actor.role == Role::worker || actor.role == Role::hiker);
        }
    }
}

} // namespace dre::chamber
