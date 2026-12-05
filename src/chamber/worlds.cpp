#include "worlds.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace dre::chamber {
namespace {
constexpr Color mortar{88,89,86}, stone{133,128,112}, trim{154,143,118};
constexpr double wall_half = .15;

struct Random {
    std::uint32_t state;
    unsigned pick(unsigned count) {
        state = state*1664525u+1013904223u;
        return (state >> 8)%count;
    }
};

Color tint(Color color, Random& random) {
    const int shade = static_cast<int>(random.pick(29))-14;
    return {static_cast<std::uint8_t>(color.r+shade),
            static_cast<std::uint8_t>(color.g+shade),
            static_cast<std::uint8_t>(color.b+shade)};
}

void box(Scene& scene, Vec3 center, Vec3 half, Color color, bool solid = true, bool emissive = false,
         MaterialPattern pattern = MaterialPattern::flat) {
    scene.boxes.push_back({center,half,color,0,false,emissive,solid,pattern});
}

// Seeded stone courses: the substrate supplies collision and the inset blocks
// supply diffuse color variation and mortar joints on the visible wall faces.
void courses(Scene& scene, Vec3 center, double span, double height, bool along_x,
             int rows, int columns, Random& random) {
    for (int row = 0; row < rows; ++row) {
        const int stones = columns+row%2;
        const double width = span/stones;
        for (int column = 0; column < stones; ++column) {
            const double offset = -span*.5+width*(column+.5);
            const double y = height*(row+.5)/rows;
            const auto half = Vec3{width*.5-.025,height/(2*rows)-.023,wall_half+.018};
            box(scene,center+Vec3{along_x ? offset : 0,y,along_x ? 0 : offset},
                along_x ? half : Vec3{half.z,half.y,half.x},tint(stone,random),false,false,MaterialPattern::stone);
        }
    }
}

void floor_panel(Scene& scene, double x, double z, double width, Color color) {
    const Vec3 a{x,.002,z}, b{x,.002,z+width}, c{x+width,.002,z+width}, d{x+width,.002,z};
    scene.surfaces.push_back({{a,b,c},{0,1,0},color,false,false,MaterialPattern::stone});
    scene.surfaces.push_back({{a,c,d},{0,1,0},color,false,false,MaterialPattern::stone});
}

void lamp(Scene& scene, Vec3 at, Color color, double radius, double power = 2.0) {
    box(scene,at+Vec3{0,.12,0},{.15,.19,.15},trim,false);
    box(scene,at-Vec3{0,.12,0},{.12,.10,.12},color,false,true);
    scene.lights.push_back({{at-Vec3{0,.25,0},color,power},radius});
}

constexpr double stone_height = 10;
Vec3 throne_scale(Vec3 p) { return {p.x*1.5,p.y*(stone_height/6),p.z*1.5}; }

struct MazeLayout {
    int size, center, approach;
    double spacing, height;
    explicit MazeLayout(MazeConfig config)
        : size(static_cast<int>(config.size)), center(size/2), approach(center-2),
          spacing(config.spacing), height(config.height) {}
    Vec3 cell(int x, int z, double y = 0) const {
        return {(x+.5)*spacing,y,(z+.5)*spacing};
    }
    bool chamber(int x, int z) const {
        return std::abs(x-center) <= 1 && std::abs(z-center) <= 1;
    }
    std::array<std::array<int,2>,2> side_chambers() const {
        return {{{0,center+1},{size-2,center-1}}};
    }
};

void validate(MazeConfig config) {
    if ((config.size != 8 && config.size != 16 && config.size != 32 && config.size != 64) ||
        !(config.spacing >= 3 && config.spacing <= 8) || !(config.height >= 3 && config.height <= 6))
        throw std::invalid_argument("maze needs size 8, 16, 32 or 64, spacing 3–8 and height 3–6");
}

constexpr int neighbors_x[]{0,1,0,-1};
constexpr int neighbors_z[]{1,0,-1,0};

std::vector<unsigned char> carve(const MazeLayout& maze, Random& random) {
    const auto index = [&](int x, int z) { return x+z*maze.size; };
    std::vector<unsigned char> exits(maze.size*maze.size);
    std::vector<int> stack;
    stack.reserve(exits.size());
    const auto open = [&](int a, int b, int direction) {
        exits[a] |= 1u<<direction;
        exits[b] |= 1u<<((direction+2)%4);
    };
    // Reserve a long approach and a three-by-three chamber before carving the branches.
    for (int z = 0; z <= maze.center; ++z) {
        const int cell = index(maze.approach,z);
        stack.push_back(cell);
        if (z < maze.center) open(cell,index(maze.approach,z+1),0);
    }
    for (int z : {2,maze.center-1})
        open(index(maze.approach,z),index(maze.approach-1,z),3);
    open(index(maze.approach,maze.center),index(maze.approach+1,maze.center),1);
    for (int z = maze.center-1; z <= maze.center+1; ++z) {
        for (int x = maze.center-1; x <= maze.center+1; ++x) {
            const auto cell = index(x,z);
            stack.push_back(cell);
            if (z <= maze.center) open(cell,index(x,z+1),0);
            if (x <= maze.center) open(cell,index(x+1,z),1);
        }
    }
    // Every carved cell has an exit. DFS only attaches unvisited cells to the
    // connected starting layout, independent of how large the grid is.
    while (!stack.empty()) {
        const int cell = stack.back(), x = cell%maze.size, z = cell/maze.size;
        std::array<int,4> available{};
        unsigned count = 0;
        for (int direction = 0; direction < 4; ++direction) {
            const int nx = x+neighbors_x[direction], nz = z+neighbors_z[direction];
            if (nx >= 0 && nx < maze.size && nz >= 0 && nz < maze.size && !exits[index(nx,nz)])
                available[count++] = direction;
        }
        if (count == 0) {
            stack.pop_back();
            continue;
        }
        const int direction = available[random.pick(count)];
        const int next = index(x+neighbors_x[direction],z+neighbors_z[direction]);
        open(cell,next,direction);
        stack.push_back(next);
    }
    // Join two smaller halls to the carved corridors on opposite sides of the maze.
    for (const auto [x,z] : maze.side_chambers()) {
        open(index(x,z),index(x+1,z),1);
        open(index(x,z+1),index(x+1,z+1),1);
        open(index(x,z),index(x,z+1),0);
        open(index(x+1,z),index(x+1,z+1),0);
        open(index(x,z),index(x,z-1),2);
        open(index(x+1,z+1),index(x+1,z+2),0);
    }
    return exits;
}

bool traverse(Scenario scenario) {
    return scenario == Scenario::camera || scenario == Scenario::camera_cube ||
           scenario == Scenario::dynamic || scenario == Scenario::stress;
}
} // namespace

Scene make_throne(Scenario scenario, unsigned objects, std::uint32_t seed) {
    auto scene = make_scene(scenario,objects,seed);
    for (auto& item : scene.boxes) {
        item.center = throne_scale(item.center);
        item.half_extent = item.animated ? item.half_extent*1.5 : throne_scale(item.half_extent);
    }
    scene.stationary.position = throne_scale(scene.stationary.position);
    scene.tiles.clear();
    for (int z = 0; z < 30; ++z)
        for (int x = -9; x < 9; ++x)
            scene.tiles.push_back({{x+.5,0,z+.5},(x+z+9)%2 == 0 ? Color{170,161,143} : Color{78,83,91},
                                   MaterialPattern::stone});
    // Replace the rear slab with a doorway, its lintel and an entrance vestibule.
    scene.boxes[3] = {{-5.65,5,-.225},{3.35,5,.225},mortar};
    box(scene,{5.65,5,-.225},{3.35,5,.225},mortar);
    box(scene,{0,7.3,-.225},{2.3,2.7,.225},mortar);
    box(scene,{0,-.18,-2},{2.3,.18,2},stone);
    for (const double side : {-1.,1.}) {
        box(scene,{side*2.45,2.25,-.02},{.18,2.25,.27},trim);
        box(scene,{side*2.45,2.25,-2},{.15,2.25,2},mortar);
        lamp(scene,{side*4.9,4.2,12.1},{246,170,101},10);
        lamp(scene,{side*4.9,4.2,23.0},{248,193,113},10);
    }
    box(scene,{0,2.25,-4.025},{2.6,2.25,.15},mortar);
    box(scene,{0,4.6,-2},{2.6,.15,2},mortar);
    Random random{seed};
    for (const double side : {-1.,1.})
        courses(scene,{side*9.14,0,15},29.9,10,false,10,19,random);
    courses(scene,{0,0,30.14},17.9,10,true,10,12,random);
    for (double z : {3.,7.5,15.75,24.,28.}) {
        box(scene,{0,9.62,z},{9,.38,.18},trim);
        for (const double side : {-1.,1.})
            box(scene,{side*7.9,9.17,z},{1.1,.15,.25},stone);
    }
    return scene;
}

State throne_state(Scenario scenario, std::uint64_t tick) {
    auto state = sample(scenario,tick);
    state.camera.position = throne_scale(state.camera.position);
    state.camera.position.z -= 1.5;
    state.moving.position = throne_scale(state.moving.position);
    return state;
}

Scene make_labyrinth(Scenario scenario, unsigned objects, std::uint32_t seed, MazeConfig config) {
    validate(config);
    if (objects > max_stress_objects) throw std::invalid_argument("stress object limit");
    const MazeLayout maze(config);
    Random random{seed};
    Scene scene;
    scene.maze = {config,carve(maze,random)};
    const double edge = maze.spacing*maze.size;
    scene.stationary = {maze.cell(maze.center,maze.center,maze.height-.4),{162,193,234},.95};
    box(scene,{edge*.5,-.25,edge*.5},{edge*.5+.15,.25,edge*.5+.15},mortar);
    box(scene,{edge*.5,maze.height+.15,edge*.5},{edge*.5+.15,.15,edge*.5+.15},
        {94,93,87},true,false,MaterialPattern::stone);
    const auto wall = [&](Vec3 base, bool along_x, bool detailed) {
        const double length = maze.spacing*.5+wall_half;
        const auto half = along_x ? Vec3{length,maze.height*.5,wall_half} :
                                    Vec3{wall_half,maze.height*.5,length};
        box(scene,base+Vec3{0,maze.height*.5,0},half,tint(mortar,random),true,false,MaterialPattern::stone);
        if (detailed) courses(scene,base,maze.spacing-.31,maze.height,along_x,4,3,random);
    };
    for (int z = 0; z < maze.size; ++z) {
        for (int x = 0; x < maze.size; ++x) {
            const auto p = maze.cell(x,z);
            const double half = maze.spacing*.5;
            const auto mask = scene.maze.exits[x+z*maze.size];
            const bool detailed = (x == maze.approach && z <= maze.center) || maze.chamber(x,z);
            const auto floor = tint(maze.chamber(x,z) ? Color{128,141,145} : stone,random);
            for (int dz = 0; dz < 2; ++dz)
                for (int dx = 0; dx < 2; ++dx)
                    floor_panel(scene,p.x+half*(dx-1),p.z+half*(dz-1),half,tint(floor,random));
            if (!(mask&1)) wall(p+Vec3{0,0,half},true,detailed || maze.chamber(x,z+1));
            if (!(mask&2)) wall(p+Vec3{half,0,0},false,detailed || maze.chamber(x+1,z) ||
                                (x+1 == maze.approach && z <= maze.center));
            if (z == 0) wall(p-Vec3{0,0,half},true,detailed);
            if (x == 0) wall(p-Vec3{half,0,0},false,detailed);
        }
    }
    for (int z = 0; z <= maze.center; z += 3)
        lamp(scene,maze.cell(maze.approach,z,maze.height-.4),{246,173,99},maze.spacing*2.0,1.4);
    for (const auto [x,z] : maze.side_chambers()) {
        const auto midpoint = maze.cell(x,z)+Vec3{maze.spacing*.5,0,maze.spacing*.5};
        lamp(scene,midpoint+Vec3{0,maze.height-.5,0},{210,156,102},maze.spacing*1.5,1.15);
    }
    for (int z : {2,maze.center-1}) {
        const auto alcove = maze.cell(maze.approach-1,z);
        box(scene,alcove+Vec3{-.23*maze.spacing,.22,0},{.40,.22,.71},stone);
        lamp(scene,alcove+Vec3{-.24*maze.spacing,maze.height-.5,0},{237,155,93},maze.spacing*1.3);
    }
    for (const int dx : {-1,1}) {
        for (const int dz : {-1,1}) {
            const auto pillar = maze.cell(maze.center,maze.center)+
                Vec3{dx*.73*maze.spacing,0,dz*.73*maze.spacing};
            box(scene,pillar+Vec3{0,maze.height*.5,0},{.30,maze.height*.5,.30},trim);
            box(scene,pillar+Vec3{0,.14,0},{.48,.14,.48},mortar);
            box(scene,pillar+Vec3{0,maze.height-.13,0},{.48,.13,.48},mortar);
            lamp(scene,pillar+Vec3{0,maze.height-.5,-.48},{111,190,208},maze.spacing*1.4,.62);
        }
    }
    // Shallow steps lead to a distinct central platform.
    const auto dais = maze.cell(maze.center,maze.center);
    box(scene,dais+Vec3{0,.11,0},{maze.spacing*.53,.11,maze.spacing*.53},mortar);
    box(scene,dais+Vec3{0,.32,0},{maze.spacing*.36,.10,maze.spacing*.36},trim,true,false,MaterialPattern::stone);
    const Vec3 shrine = dais+Vec3{0,0,maze.spacing*.95};
    box(scene,shrine+Vec3{0,.54,0},{.65,.54,.29},mortar);
    box(scene,shrine+Vec3{0,1.14,0},{.81,.11,.39},trim);
    box(scene,shrine+Vec3{0,1.42,0},{.23,.17,.17},{102,185,193},false,true);
    lamp(scene,dais+Vec3{0,maze.height-.37,0},{163,211,217},maze.spacing*1.6,.65);

    const double gate_x = maze.cell(maze.approach,0).x, gate_z = maze.spacing;
    const double gap = maze.spacing*.38;
    const auto door_tint = Color{79,116,117};
    for (const double side : {-1.,1.}) {
        box(scene,{gate_x+side*(gap+.11),1.16,gate_z},{.11,1.16,.24},trim);
        const auto infill = (maze.spacing*.5+wall_half-gap)*.5;
        box(scene,{gate_x+side*(gap+infill),maze.height*.5,gate_z},
            {infill,maze.height*.5,.15},mortar);
    }
    box(scene,{gate_x,(2.32+maze.height)*.5,gate_z},
        {gap+.22,(maze.height-2.32)*.5,.24},mortar);
    scene.boxes.push_back({{gate_x,1.16,gate_z},{gap,1.16,.10},door_tint,0,false,false,true,
        MaterialPattern::flat,2.35f});
    for (const double side : {-1.,0.,1.})
        scene.boxes.push_back({{gate_x+side*gap*.64,1.16,gate_z-.115},
            {.055,1.02,.026},trim,0,false,false,false,MaterialPattern::flat,2.35f});
    // Keep rotating geometry out of the main aisle. The stress case spreads it across cells.
    const unsigned rotors = scenario == Scenario::stress ? objects : 6;
    for (unsigned i = 0; i < rotors; ++i) {
        const int x = scenario == Scenario::stress ? random.pick(maze.size) :
                      maze.approach+2+int(i%2);
        const int z = scenario == Scenario::stress ? random.pick(maze.size) : 1+int(i/2);
        const double size = .18+random.pick(15)*.01;
        scene.boxes.push_back({maze.cell(x,z,1.25),{size,size,size},{131,106,155},
            static_cast<std::uint16_t>(random.pick(360)),true,false,false});
    }
    return scene;
}

State labyrinth_state(Scenario scenario, std::uint64_t tick, MazeConfig config) {
    validate(config);
    const MazeLayout maze(config);
    State state = sample(scenario,tick);
    state.camera.far_z = std::max(60.,maze.spacing*maze.size);
    state.camera.position = maze.cell(maze.center,maze.center-1,1.68);
    state.camera.pitch = -.08;
    state.moving.position = maze.cell(maze.center,maze.center,maze.height-.8);
    const bool door_moves = scenario == Scenario::light || scenario == Scenario::cube_light ||
                            scenario == Scenario::dynamic || scenario == Scenario::stress;
    const double cycle = 2*std::numbers::pi*(tick%300)/300.;
    if (!traverse(scenario)) {
        state.moving.power = 0;
        if (door_moves) {
            state.lift_fraction = .5-.5*std::cos(cycle);
            state.camera.position = maze.cell(maze.approach,0,1.68);
        }
        if (scenario == Scenario::cube) {
            state.camera.position = maze.cell(maze.approach,0,1.68);
            state.lift_fraction = 1;
        }
        return state;
    }
    if (state.moving.power != 0)
        state.moving.position = state.moving.position+
            Vec3{std::sin(cycle)*maze.spacing,0,.6*std::cos(cycle)*maze.spacing};

    // Ping-pong through the approach, pause to turn, and emerge from the
    // perpendicular entrance. The gate stays raised while the camera crosses it.
    constexpr unsigned turn_ticks = 35;
    const unsigned forward_ticks = static_cast<unsigned>(maze.center*maze.spacing*20);
    const unsigned entry_ticks = static_cast<unsigned>(maze.spacing*1.5*20);
    const unsigned period = 2*forward_ticks+2*entry_ticks+4*turn_ticks+160;
    unsigned t = tick%period;
    const unsigned outbound = 80+forward_ticks+turn_ticks+entry_ticks;
    if (door_moves) {
        state.lift_fraction = std::clamp(std::min(double(t)-15, double(period-t)-15)/55,0.,1.);
    } else state.lift_fraction = 1;
    auto origin = maze.cell(maze.approach,0,1.68);
    const double aisle = maze.center*maze.spacing;
    constexpr double quarter_turn = std::numbers::pi/2;
    const auto phase = [&](unsigned duration) {
        const double progress = static_cast<double>(std::min(t,duration))/duration;
        t -= std::min(t,duration);
        return progress;
    };
    phase(80);
    double z = aisle*phase(forward_ticks);
    double yaw = quarter_turn*phase(turn_ticks);
    const double entry = maze.spacing*1.5;
    double x = entry*phase(entry_ticks);
    if (tick%period >= outbound) {
        yaw += 2*quarter_turn*phase(turn_ticks);
        x -= entry*phase(entry_ticks);
        yaw -= quarter_turn*phase(turn_ticks);
        z -= aisle*phase(forward_ticks);
        yaw -= 2*quarter_turn*phase(turn_ticks);
    }
    state.camera.position = origin+Vec3{x,0,z};
    state.camera.yaw = yaw;
    return state;
}
} // namespace dre::chamber
