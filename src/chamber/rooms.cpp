#include "dre/chamber/scene.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace dre::chamber {
namespace {

struct Random {
    std::uint32_t seed;
    double next() {
        seed = seed*1664525u + 1013904223u;
        return double(seed >> 8)/16777216;
    }
};

void triangle(Scene& scene, Vec3 a, Vec3 b, Vec3 c, Color color, bool emissive = false, bool walkable = false) {
    const auto u = b-a, v = c-a;
    const Vec3 normal{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
    scene.surfaces.push_back({{a,b,c},normal*(1/std::sqrt(dot(normal,normal))),color,emissive,walkable});
}

void gem(Scene& scene, Vec3 at, Vec3 extent, Color color) {
    const Vec3 around[]{{extent.x,0,0},{0,0,-extent.z},{-extent.x,0,0},{0,0,extent.z}};
    for (unsigned i = 0; i < 4; ++i) {
        const auto a = at+around[i], b = at+around[(i+1)%4];
        triangle(scene,a,b,at+Vec3{0,extent.y,0},color);
        triangle(scene,b,a,at-Vec3{0,extent.y,0},color);
    }
}

void glowing_apple(Scene& scene, Vec3 at) {
    constexpr unsigned sides = 8;
    constexpr double radii[]{.15,.23,.18};
    constexpr double elevations[]{-.14,.01,.145};
    std::array<std::array<Vec3,sides>,3> rings;
    for (unsigned i = 0; i < sides; ++i) {
        const double angle = -2*std::numbers::pi*i/sides;
        for (unsigned ring = 0; ring < rings.size(); ++ring)
            rings[ring][i] = at+Vec3{radii[ring]*std::cos(angle),elevations[ring],
                                     radii[ring]*std::sin(angle)};
    }
    for (unsigned i = 0; i < sides; ++i) {
        const auto j = (i+1)%sides;
        const Color skin = i%2 == 0 ? Color{255,81,36} : Color{241,65,29};
        triangle(scene,rings[0][j],rings[0][i],at+Vec3{0,-.205,0},{220,59,26},true);
        for (unsigned r = 0; r+1 < rings.size(); ++r) {
            triangle(scene,rings[r][i],rings[r][j],rings[r+1][i],skin,true);
            triangle(scene,rings[r][j],rings[r+1][j],rings[r+1][i],skin,true);
        }
        triangle(scene,rings[2][i],rings[2][j],at+Vec3{0,.11,0},{255,115,53},true);
    }
}

Scene street(std::uint32_t seed) {
    Random random{seed};
    Scene scene;
    scene.stationary = {{-2,14,20},{252,230,201},1.8};
    scene.boxes.push_back({{0,-.22,37},{4,.22,43},{57,62,70}});
    for (const double side : {-1.,1.})
        scene.boxes.push_back({{side*4.1,-.05,37},{.85,.2,43},{128,126,120}});
    for (int i = 0; i < 20; ++i)
        scene.boxes.push_back({{0,.012,2.+3.7*i},{.075,.012,.85},{226,197,122},0,false,false,false});

    constexpr Color facade[]{{139,119,111},{110,125,140},{111,105,121},{156,136,112}};
    for (const double side : {-1.,1.}) {
        for (int i = 0; i < 9; ++i) {
            const double z = 8*i+4, height = 14+19*random.next();
            const double face = side*(4.9+.65*random.next());
            const auto stone = facade[static_cast<unsigned>(4*random.next())];
            scene.boxes.push_back({{face+side*3.1,height/2,z},{3.1,height/2,3.86},stone});
            scene.boxes.push_back({{face+side*2.95,height,z},{3.35,.25,3.91},{95,89,88}});
            for (double y = 2.25; y < height-1; y += 2.5) {
                for (int bay = -1; bay <= 1; ++bay) {
                    const bool glow = random.next() > .80;
                    const Color glass = glow ? Color{199,154,88} : Color{61,83,110};
                    scene.boxes.push_back({{face-side*.045,y,z+2.15*bay},{.06,.66,.54},glass,0,false,glow,false});
                }
            }
            if (i%2 == 0) {
                const Vec3 lamp{side*3.55,3.65,z+2.8};
                scene.boxes.push_back({{lamp.x,1.8,lamp.z},{.075,1.8,.075},{62,64,63}});
                scene.boxes.push_back({lamp,{.26,.10,.20},{255,198,112},0,false,true});
                scene.lights.push_back({{lamp,{255,180,94},2.2},6});
            }
        }
    }
    return scene;
}

double field_height(double x, double z) {
    return .62*std::sin(x*.28+z*.12) + .56*std::cos(z*.26-x*.17) - .42;
}

Scene forest(std::uint32_t seed) {
    Random random{seed};
    Scene scene;
    scene.stationary = {{-12,13,20},{174,195,231},1.1};
    for (int z = -4; z < 64; z += 2) {
        for (int x = -30; x < 30; x += 2) {
            const auto point = [](double x, double z) { return Vec3{x,field_height(x,z),z}; };
            const auto a = point(x,z), b = point(x,z+2), c = point(x+2,z+2), d = point(x+2,z);
            const bool path = std::abs(x+1-1.7*std::sin(z*.2)) < 2;
            const int tint = static_cast<int>(random.next()*17);
            const auto green = static_cast<std::uint8_t>(102+tint);
            const Color color = path ? Color{128,101,69} : Color{64,green,50};
            triangle(scene,a,b,c,color,false,true);
            triangle(scene,a,c,d,color,false,true);
        }
    }
    for (int row = 0; row < 7; ++row) {
        for (int lane = 0; lane < 5; ++lane) {
            const double side = lane%2 ? -1 : 1;
            const double x = side*(3.3+4.7*(lane/2)+random.next()*2.2);
            const double z = 5.5+6.6*row+random.next()*3;
            const double y = field_height(x,z);
            const double trunk = 2.2+random.next()*1.5;
            scene.boxes.push_back({{x,y+trunk*.5,z},{.22,trunk*.5+.15,.22},{109,77,52}});
            gem(scene,{x,y+trunk,z},{1.65,1.4,1.75},{62,118,61});
            gem(scene,{x-.55,y+trunk+.65,z+.35},{1.36,1.55,1.4},{63,127,70});
            gem(scene,{x+.65,y+trunk+.35,z-.45},{1.25,1.3,1.3},{79,132,64});
            // Hang the visible fruit below and just forward of the canopy.
            const Vec3 apple{x-side*.75,y+trunk-.42,z-1.23};
            scene.boxes.push_back({apple+Vec3{0,.21,0},{.028,.13,.028},{101,67,38}});
            glowing_apple(scene,apple);
            scene.lights.push_back({{apple,{255,110,52},2.15},4.5});
        }
    }
    return scene;
}
} // namespace

Scene make_room(Room room, Scenario scenario, unsigned objects, std::uint32_t seed) {
    if (room == Room::street) return street(seed);
    if (room == Room::forest) return forest(seed);
    return make_scene(scenario,objects,seed);
}

State room_state(Room room, Scenario scenario, std::uint64_t tick) {
    if (room == Room::chamber) return sample(scenario,tick);
    State state;
    state.camera.position = {0,room == Room::forest ? 2.1 : 1.85,1.1};
    state.camera.pitch = room == Room::street ? .10 : -.035;
    state.camera.far_z = 85;
    return state;
}
} // namespace dre::chamber
