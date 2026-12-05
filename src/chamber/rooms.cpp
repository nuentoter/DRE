#include "dre/chamber/scene.hpp"
#include "worlds.hpp"
#include "dre/chamber/world_lab.hpp"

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
template<class Height, class Tint>
void terrain(Scene& scene, double x0, double z0, double width, double length,
             int columns, int rows, Height height, Tint tint, bool walkable) {
    const auto point = [&](int x, int z) {
        const double px = x0+width*x/columns, pz = z0+length*z/rows;
        return Vec3{px,height(px,pz),pz};
    };
    for (int z = 0; z < rows; ++z) {
        for (int x = 0; x < columns; ++x) {
            const auto a = point(x,z), b = point(x,z+1);
            const auto c = point(x+1,z+1), d = point(x+1,z);
            const auto color = tint((a+c)*.5);
            triangle(scene,a,b,c,color,false,walkable);
            triangle(scene,a,c,d,color,false,walkable);
        }
    }
}

double wilderness_path(double z) { return 2.5*std::sin(z*.085); }

double wilderness_height(double x, double z) {
    return field_height(x,z)*.75 + .85*std::cos(x*.095-z*.047);
}

Scene wilderness(std::uint32_t seed, unsigned density) {
    Random random{seed};
    Scene scene;
    scene.stationary = {{-4,6,9},{225,240,209},3.8};
    for (double z : {22.,42.,66.,88.})
        scene.lights.push_back({{{wilderness_path(z)-2.5,5.5,z},{171,217,189},2.4},15});
    terrain(scene,-48,-8,96,104,36,40,wilderness_height,[](Vec3 p) {
        return std::abs(p.x-wilderness_path(p.z)) < 2.6 ? Color{155,125,91} :
            p.y < 0 ? Color{67,107,76} : Color{79,124,92};
    },true);

    for (int row = 0; row < 16; ++row) {
        for (int col = 0; col < 10; ++col) {
            const double x = (col-4.5)*8+3*(random.next()-.5);
            const double z = 4+5.7*row+3*random.next();
            if (std::abs(x-wilderness_path(z)) < 3.1) continue;
            const double y = wilderness_height(x,z);
            const double height = 3+3*random.next();
            scene.boxes.push_back({{x,y+height*.46,z},{.25,height*.55,.25},
                                   {93,71,53}});
            for (int crown = 0; crown < 3; ++crown) {
                const double width = 2.2-.43*crown;
                const double haze = std::clamp((z-25)/70,0.,1.);
                const Color canopy{std::uint8_t(57+38*haze),
                                   std::uint8_t(112+17*(crown%2)+20*haze),
                                   std::uint8_t(85+52*haze)};
                gem(scene,{x,y+height*(.67+.19*crown),z},{width,1.4,width},canopy);
            }
        }
    }
    const auto target = forest(seed).source_triangles()*density;
    while (scene.source_triangles() < target) {
        const double z = 3+89*random.next();
        const double side = random.next() < .5 ? -1 : 1;
        const double x = wilderness_path(z)+side*(2+37*random.next());
        const double scale = .19+.47*random.next();
        gem(scene,{x,wilderness_height(x,z)+scale*.45,z},{scale,scale*1.3,scale*.55},
            random.next() < .3 ? Color{158,172,86} : Color{77,140,105});
    }
    return scene;
}

Scene neon_district(std::uint32_t seed, unsigned density) {
    auto scene = street(seed);
    const auto target = scene.source_triangles()*density;
    scene.stationary = {{0,30,18},{120,140,192},.73};
    for (auto& box : scene.boxes) {
        const auto c = box.color;
        if (box.emissive) box.color = {252,119,72};
        else box.color = {std::uint8_t(c.r*.46),std::uint8_t(c.g*.50),std::uint8_t(c.b*.64)};
    }
    scene.lights.clear();
    constexpr Color cyan{39,225,252}, magenta{250,48,171}, amber{254,144,47};
    for (double z : {12.,28.,44.,60.}) {
        scene.boxes.push_back({{0,7.2,z},{5.7,.38,1.0},{39,44,61}});
        scene.boxes.push_back({{0,6.85,z-.92},{4.9,.045,.06},cyan,0,false,true,false});
        scene.boxes.push_back({{0,7.65,z-.94},{4.9,.045,.06},magenta,0,false,true,false});
        for (const double side : {-1.,1.}) {
            const auto color = side < 0 ? cyan : magenta;
            const Vec3 sign{side*4.4,3.9,z-2.5};
            scene.boxes.push_back({sign,{.15,1.22,.44},color,0,false,true,false});
            scene.boxes.push_back({{side*4.45,2.4,z+2},{.26,2.25,.38},{48,53,67}});
            scene.lights.push_back({{sign,color,2.65},9.5});
        }
    }
    scene.boxes.push_back({{0,6.1,10.85},{1.55,.55,.09},{25,28,43},0,false,false,false});
    constexpr unsigned sign_rows[]{0b10101110111,0b11101000101,0b11101100101,0b10101000101,0b10101110111};
    for (unsigned row = 0; row < 5; ++row)
        for (unsigned col = 0; col < 11; ++col)
            if (sign_rows[row] & (1u << (10-col)))
                scene.boxes.push_back({{(double(col)-5)*.18,6.46-.18*row,10.75},
                                       {.071,.071,.025},amber,0,false,true,false});
    Random random{seed ^ 0x789ad23bu};
    while (scene.source_triangles() < target) {
        const double side = random.next() < .5 ? -1 : 1;
        const double z = 2+68*random.next(), y = 1.2+12*random.next();
        const double length = .12+.38*random.next();
        const bool glow = random.next() < .36;
        const auto color = glow ? (side < 0 ? cyan : magenta) : Color{49,53,73};
        scene.boxes.push_back({{side*(4.55+.08*random.next()),y,z},{.03,.028,length},color,0,false,glow,false});
    }
    return scene;
}

double horizon_height(double x, double z) {
    const double basin = -19*std::sin(std::min(z,115.)*.013);
    const double first = (9+11*std::pow(std::cos(x*.024),2))*std::exp(-std::pow((z-123-x*.18)/34,2));
    const double second = (19+23*std::pow(std::sin(x*.014+.9),2))*std::exp(-std::pow((z-259+x*.15)/47,2));
    const double highlands = (35+48*std::pow(std::cos(x*.010),2))*std::exp(-std::pow((z-441+x*.10)/74,2));
    return 8+basin+first+second+highlands;
}

double overlook_height(double x, double z) {
    const double join = std::clamp((z-8)/56,0.,1.);
    return (1-join)*11+join*horizon_height(x,64);
}

Scene horizon(unsigned density) {
    Scene scene;
    scene.stationary = {{-140,220,65},{247,211,175},1.6};
    const auto tint = [](Vec3 p) {
        if (p.z > 350) return p.y > 52 ? Color{156,169,185} : Color{92,119,155};
        if (p.z > 190) return Color{91,119,130};
        if (p.z > 95) return p.y > 4 ? Color{105,125,89} : Color{72,103,84};
        return p.y > 4 ? Color{137,121,83} : Color{100,119,80};
    };
    // The walkable overlook has a fixed mesh. The distant landscape is
    // resampled at each detail level with the same geographic extent.
    constexpr int columns = 90;
    terrain(scene,-450,-8,900,72,columns,12,overlook_height,tint,true);
    terrain(scene,-450,64,900,536,columns,30*density-12,horizon_height,tint,false);
    // Emissive bands supply a fixed dawn sky behind the terrain.
    for (int band = 0; band < 12; ++band) {
        const double bottom = -34+46.*band, top = bottom+46;
        const double glow = std::exp(-band*.29);
        const Color sky{std::uint8_t(46+122*glow),std::uint8_t(67+53*glow),std::uint8_t(107-21*glow)};
        const Vec3 a{-650,bottom,615}, b{-650,top,615}, c{650,top,615}, d{650,bottom,615};
        triangle(scene,a,b,c,sky,true);
        triangle(scene,a,c,d,sky,true);
    }
    return scene;
}

Scene chaos_chamber(std::uint32_t seed, unsigned density) {
    Scene scene;
    scene.stationary = {{0,7,18},{218,218,244},1.5};
    scene.boxes.push_back({{0,-.3,24},{12,.3,29},{62,65,82}});
    scene.boxes.push_back({{0,6,53},{12,6,.3},{44,34,69}});
    for (const double side : {-1.,1.}) {
        scene.boxes.push_back({{side*12,6,24},{.3,6,29},{48,42,74}});
        for (int band = 0; band < 8; ++band) {
            const double z = 5+6.*band;
            scene.boxes.push_back({{side*3.2,5.7,z},{1.25,.11,.14},
                                   {240,69,147},0,false,true,false});
        }
    }
    const auto target = make_throne(Scenario::static_room,0,seed).source_triangles()*density;
    Random random{seed};
    constexpr Color palette[]{{234,55,142},{61,211,237},{249,190,43},{119,82,240},{224,229,247}};
    while (scene.source_triangles() < target) {
        const double z = 2+49*random.next(), y = .4+9.5*random.next();
        const double sign = random.next() < .5 ? -1 : 1;
        const double x = sign*((y < 2.8 ? 2.3 : .25)+8*random.next());
        const double size = .10+.43*random.next();
        const auto color = palette[static_cast<unsigned>(5*random.next())];
        const auto phase = static_cast<std::uint16_t>(360*random.next());
        scene.boxes.push_back({{x,y,z},{size,.43*size,1.7*size},color,phase,true,phase%7 == 0,false});
    }
    return scene;
}
} // namespace

double outdoor_npc_ground(Room room, double x, double z) {
    double x0, z0, step_x, step_z;
    double (*height)(double,double);
    switch (room) {
        case Room::forest:
            x0 = -30; z0 = -4; step_x = 2; step_z = 2; height = field_height;
            break;
        case Room::wilderness:
            x0 = -48; z0 = -8; step_x = 96./36; step_z = 104./40; height = wilderness_height;
            break;
        case Room::horizon:
            x0 = -450; z0 = -8; step_x = 10; step_z = 6; height = overlook_height;
            break;
        default: return 0;
    }
    const double cell_x = std::floor((x-x0)/step_x), cell_z = std::floor((z-z0)/step_z);
    x0 += cell_x*step_x;
    z0 += cell_z*step_z;
    const double u = (x-x0)/step_x, v = (z-z0)/step_z;
    const auto a = height(x0,z0), c = height(x0+step_x,z0+step_z);
    if (u <= v) return a*(1-v)+height(x0,z0+step_z)*(v-u)+c*u;
    return a*(1-u)+height(x0+step_x,z0)*(u-v)+c*v;
}

Scene make_room(Room room, Scenario scenario, unsigned objects, std::uint32_t seed, MazeConfig maze, Detail detail) {
    if (room == Room::world_lab) return make_world_lab();
    const auto density = static_cast<unsigned>(detail);
    if (room == Room::wilderness) return wilderness(seed,density);
    if (room == Room::neon_district) return neon_district(seed,density);
    if (room == Room::horizon) return horizon(density);
    if (room == Room::chaos_chamber) return chaos_chamber(seed,density);
    if (room == Room::street) return street(seed);
    if (room == Room::forest) return forest(seed);
    if (room == Room::throne) return make_throne(scenario,objects,seed);
    if (room == Room::labyrinth) return make_labyrinth(scenario,objects,seed,maze);
    return make_scene(scenario,objects,seed);
}

State room_state(Room room, Scenario scenario, std::uint64_t tick, MazeConfig maze) {
    if (room == Room::chamber) return sample(scenario,tick);
    if (room == Room::throne) return throne_state(scenario,tick);
    if (room == Room::labyrinth) return labyrinth_state(scenario,tick,maze);
    State state;
    if (room == Room::world_lab) {
        state.camera.position = {-.84,1.65,.65};
        state.camera.yaw = -.12;
        state.camera.pitch = .09;
        state.camera.vertical_fov = 1.20;
        const double phase = 2*std::numbers::pi*double(tick%31)/31;
        state.lift_fraction = .5+.5*std::sin(phase);
        return state;
    }
    if (environment_id(room)) {
        const double phase = 2*std::numbers::pi*double(tick%1800)/1800;
        state.camera.position = {0,1.7,1+19*(1-std::cos(phase))};
        state.camera.yaw = .24*std::sin(phase);
        state.camera.far_z = 85;
        if (room == Room::wilderness) {
            state.camera.position.x = wilderness_path(state.camera.position.z);
            state.camera.position.y = wilderness_height(state.camera.position.x,state.camera.position.z)+1.65;
        } else if (room == Room::horizon) {
            state.camera.position = {15*std::sin(phase),12.65,1};
            state.camera.yaw = .19*std::sin(phase);
            state.camera.pitch = -.09;
            state.camera.far_z = 950;
        } else if (room == Room::chaos_chamber) {
            state.cube_angle = 2*std::numbers::pi*double(tick%97)/97;
        }
        return state;
    }
    state.camera.position = {0,room == Room::forest ? 2.1 : 1.85,1.1};
    state.camera.pitch = room == Room::street ? .10 : -.035;
    state.camera.far_z = 85;
    return state;
}
} // namespace dre::chamber
