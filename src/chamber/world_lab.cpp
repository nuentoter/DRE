#include "dre/chamber/world_lab.hpp"
#include "view_geometry.hpp"
#include "bitmap_font.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string_view>

namespace dre::chamber {
namespace {
constexpr double portal_z = 19.78, opening = 7.50;
constexpr Vec3 console_face{-4.10,1.24,3.94};
constexpr Vec3 preset_face{3.60,1.24,3.94};
constexpr Vec3 console_up{0,.72,.6939740629158989};
constexpr Vec3 console_normal{0,.6939740629158989,-.72};
constexpr double key_face = .074, key_width = .149, key_height = .086;
constexpr Color iron{65,73,86}, brass{179,122,56}, porcelain{181,174,132},
                cyan{78,235,224}, violet{192,82,232}, amber{255,157,63};
constexpr Color ink{224,238,226};
constexpr Color button_colors[]{amber,cyan,violet};
constexpr Color bank_colors[]{cyan,violet,amber,cyan};
constexpr Vec3 setup_button{-1.64,-.619,key_face};
constexpr Vec3 cmr_button{-.66,-.619,key_face};
constexpr double cmr_width=.26, shortcut_height=.088;
constexpr Vec3 hyper_button{2.35,.671,key_face};
constexpr Vec3 button_center(unsigned row, unsigned column) {
    return {column ? -.58 : -2.69,.326-.28*row,key_face};
}

constexpr Vec3 panel_direction(Vec3 local) {
    return Vec3{local.x,0,0}+console_up*local.y+console_normal*local.z;
}

Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}

void box(Scene& scene, Vec3 center, Vec3 half, Color color, bool emissive = false, bool solid = true) {
    scene.boxes.push_back({center,half,color,0,false,emissive,solid});
}

void quad(Scene& scene, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 normal, Color color, bool emissive) {
    scene.surfaces.push_back({{a,b,c},normal,color,emissive});
    scene.surfaces.push_back({{a,c,d},normal,color,emissive});
}

void stencil(Scene& scene, Vec3 at, std::string_view text, double pixel, Color ink) {
    at.x -= (6*text.size()-1)*pixel*.5;
    at.y += 3.5*pixel;
    for (const char letter : text) {
        for (const auto& glyph : font) {
            if (glyph.letter != letter) continue;
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5;) {
                    const int first = col++;
                    if (!(glyph.rows[row] & (16 >> first))) continue;
                    while (col < 5 && (glyph.rows[row] & (16 >> col))) ++col;
                    const auto a = at+Vec3{first*pixel,-row*pixel,0};
                    const auto b = a+Vec3{(col-first)*pixel,0,0};
                    quad(scene,a,b,b-Vec3{0,pixel,0},a-Vec3{0,pixel,0},{0,0,-1},ink,true);
                }
            }
            break;
        }
        at.x += 6*pixel;
    }
}

void panel_box(Scene& scene, Vec3 center, Vec3 half, Color color, bool emissive = false, Vec3 face = console_face) {
    constexpr Vec3 normals[]{{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
    constexpr unsigned faces[][4]{{0,2,6,4},{1,5,7,3},{0,4,5,1},{2,3,7,6},{0,1,3,2},{4,6,7,5}};
    Vec3 corners[8];
    for (unsigned i = 0; i < 8; ++i) {
        const Vec3 offset{i&1 ? half.x : -half.x,i&2 ? half.y : -half.y,i&4 ? half.z : -half.z};
        corners[i] = face+panel_direction(center+offset);
    }
    for (unsigned i = 0; i < 6; ++i) {
        const auto& f = faces[i];
        quad(scene,corners[f[0]],corners[f[1]],corners[f[2]],corners[f[3]],
             panel_direction(normals[i]),color,emissive);
    }
}

void panel_label(Scene& scene, Vec3 at, std::string_view text, double pixel, Color color, Vec3 face = console_face) {
    const auto first = scene.surfaces.size();
    stencil(scene,at,text,pixel,color);
    for (auto i = first; i < scene.surfaces.size(); ++i) {
        auto& glyph = scene.surfaces[i];
        for (auto& vertex : glyph.vertices)
            vertex = face+panel_direction(vertex);
        glyph.normal = console_normal;
    }
}

constexpr std::string_view on_off[]{"OFF","ON"};
constexpr std::string_view details[]{"LOW","MED","HIGH"};
constexpr std::string_view mesh[]{"2X","3X","4X"};
constexpr std::string_view shading[]{"FULL","ADAPT","COARSE"};
constexpr std::string_view textures[]{"AUTH","STONE","FLAT"};
constexpr std::string_view shines[]{"OFF","GGX","LUT","MUL","REFL","SATIN","BAND"};
constexpr std::string_view views[]{"SHADE","DEPTH","WIRE","BANDS","EDGES"};
constexpr std::string_view scales[]{"100%","75%","50%"};
constexpr std::string_view pipelines[]{"AUTO","SERIAL","LAYERS","BANDS"};
constexpr std::string_view reliefs[]{"HIGH","MED","LOW"};
constexpr std::string_view ticks[]{"LIVE","HELD"};
constexpr LabGraphicControl graphic_controls[]{
    {"NPCS",on_off}, {"NPC DETAIL",details}, {"LEVEL MESH",mesh},
    {"SHADING",shading}, {"TEXTURE",textures}, {"SHINE",shines},
    {"VIEW",views}, {"RENDER SCALE",scales}, {"PIPELINE",pipelines},
    {"EXACT REUSE",on_off}, {"LAB RELIEF",reliefs}, {"TICK",ticks}, {"4D",on_off},
};
static_assert(std::size(graphic_controls) == static_cast<unsigned>(LabGraphic::count));
constexpr double track_half = .43, track_button_height = .044;
constexpr Vec3 track_center(unsigned i) {
    return {.33+1.01*(i%3),.395-.319*(i/3),key_face};
}

// Floating-point chamfered outline, shared by the shell and the inset face.
void panel_plate(Scene& scene, double x, double y, double z, double w, double h, double corner, Color color, Vec3 face = console_face) {
    const Vec3 outline[]{{x-w+corner,y-h,z},{x+w-corner,y-h,z},{x+w,y-h+corner,z},{x+w,y+h-corner,z},
                         {x+w-corner,y+h,z},{x-w+corner,y+h,z},{x-w,y+h-corner,z},{x-w,y-h+corner,z}};
    const auto center = face+panel_direction({x,y,z});
    for (unsigned i=0;i<std::size(outline);++i) {
        const auto p=face+panel_direction(outline[i]);
        const auto q=face+panel_direction(outline[(i+1)%std::size(outline)]);
        scene.surfaces.push_back({{center,p,q},console_normal,color,true});
    }
}

constexpr LabPreset presets[]{
    {"NATIVE DETAIL","100% AUTO HIGH", {0,0,0,0,0,0,1,0}},
    {"NATIVE MOTION","100% BANDS MED", {0,0,0,0,0,3,1,1}},
    {"BALANCED","75% BANDS MED", {0,0,0,0,1,3,1,1}},
    {"SCENE DETAIL","50% LAYERS HIGH", {0,0,0,0,2,2,1,0}},
    {"MAX FPS","50% BANDS LOW", {0,0,0,0,2,3,1,2}},
};
static_assert(presets[0].steps.size() ==
    unsigned(LabGraphic::relief)-unsigned(LabGraphic::shading)+1);
constexpr Vec3 preset_button(unsigned row) { return {1.41,.382-.273*row,key_face}; }
constexpr double preset_key_width = .27, preset_key_height = .091;

void build_presets(Scene& scene) {
    box(scene,{preset_face.x,.43,4.16},{1.73,.38,.43},iron);
    for (const double offset : {-1.37,1.37})
        box(scene,{preset_face.x+offset,.10,4.14},{.45,.10,.53},{115,83,51});
    panel_box(scene,{0,0,-.14},{1.91,.865,.13},{53,68,79},false,preset_face);
    panel_plate(scene,0,0,.006,1.96,.89,.14,brass,preset_face);
    panel_plate(scene,0,0,.030,1.87,.822,.10,{17,24,34},preset_face);
    panel_label(scene,{0,.673,.045},"TOP 5 PRESETS",.029,cyan,preset_face);
    for (unsigned row=0;row<std::size(presets);++row) {
        const auto key=preset_button(row);
        panel_plate(scene,0,key.y,.041,1.78,.125,.042,{29,44,57},preset_face);
        panel_label(scene,{-.27,key.y+.039,.057},presets[row].name,.021,ink,preset_face);
        panel_label(scene,{-.27,key.y-.054,.057},presets[row].summary,.013,cyan,preset_face);
        panel_box(scene,key-Vec3{0,0,.012},{preset_key_width,preset_key_height,.012},
                  {45,97,110},true,preset_face);
        panel_label(scene,key+Vec3{0,0,.009},"SET",.019,ink,preset_face);
    }
}

void build_console(Scene& scene) {
    constexpr Color dark{17,24,34}, bezel{44,63,75}, brass_edge{115,83,51};
    // Low steel cabinet, recessed toe kick and two grounded end supports.
    box(scene,{-4.10,.43,4.16},{2.34,.38,.43},{31,46,61});
    for (const double x : {-6.06,-2.16}) {
        box(scene,{x,.095,4.14},{.61,.095,.56},brass_edge);
        box(scene,{x,.43,4.14},{.44,.37,.42},iron);
    }
    for (const double x : {-5.87,-2.31}) {
        box(scene,{x,.38,3.722},{.51,.145,.012},{44,58,71},false,false);
        for (unsigned slat=0;slat<7;++slat)
            box(scene,{x-.39+.13*slat,.38,3.706},{.034,.091,.006},{19,30,42},false,false);
    }
    box(scene,{-4.10,.73,3.71},{1.38,.012,.008},{53,134,146},true,false);
    panel_box(scene,{0,0,-.147},{2.86,.846,.13},{53,68,79});
    panel_plate(scene,0,0,.006,2.92,.87,.16,brass_edge);
    panel_plate(scene,0,0,.030,2.77,.786,.12,dark);
    panel_box(scene,{-.284,0,.034},{.018,.718,.012},brass_edge,true);
    panel_box(scene,{0,-.765,.039},{2.52,.012,.006},{50,114,126},true);

    panel_box(scene,{-1.632,.133,.037},{1.20,.596,.014},bezel,true);
    panel_plate(scene,-1.632,.133,.054,1.108,.553,.08,{8,24,31});
    panel_label(scene,{-1.60,.665,.062},"DESTINATION",.026,amber);
    panel_label(scene,{.91,.689,.044},"GRAPHICS",.025,cyan);
    panel_box(scene,hyper_button-Vec3{0,0,.012},{.32,.093,.012},{173,31,37},true);
    panel_label(scene,hyper_button+Vec3{0,0,.009},"4D",.025,ink);
    panel_box(scene,setup_button-Vec3{0,0,.014},{.64,.088,.014},{31,111,126},true);
    panel_label(scene,setup_button+Vec3{0,0,.008},"SETUP MENU",.020,ink);
    panel_box(scene,cmr_button-Vec3{0,0,.014},{cmr_width,shortcut_height,.014},{37,123,98},true);
    panel_label(scene,cmr_button+Vec3{0,0,.008},"CMR",.023,ink);

    constexpr std::string_view captions[]{"ROOM","SCENARIO","EXPERIMENT"};
    for (unsigned row=0;row<std::size(captions);++row) {
        const auto y=button_center(row,0).y;
        panel_label(scene,{-1.635,y+.074,.062},captions[row],.014,button_colors[row]);
        for (unsigned column=0;column<2;++column) {
            const auto point=button_center(row,column);
            panel_box(scene,point-Vec3{0,0,.012},{key_width,key_height,.012},button_colors[row],true);
            panel_label(scene,point+Vec3{0,0,.008},column ? ">" : "<",.025,{17,25,32});
        }
        if (row<2) panel_box(scene,{-1.63,y-.144,.058},{.71,.004,.002},{26,70,78},true);
    }
    for (const double x : {-2.71,2.70}) for (const double y : {-.72,.72})
        panel_box(scene,{x,y,.040},{.025,.021,.010},porcelain);
    for (unsigned notch=0;notch<9;++notch)
        panel_box(scene,{-.02+.065*notch,.748,.039},{.014,.014,.004},
                  notch%3==0 ? amber : Color{52,114,122},true);

    for (unsigned i=0;i<static_cast<unsigned>(LabGraphic::four_d);++i) {
        const auto center=track_center(i);
        const auto& control=graphic_controls[i];
        panel_plate(scene,center.x,center.y-.020,.037,.487,.150,.035,{26,40,53});
        panel_label(scene,center+Vec3{0,.103,-.010},control.name,.013,ink);
        const auto pitch=2*track_half/control.values.size();
        for (unsigned step=0;step<control.values.size();++step) {
            const auto x=center.x-track_half+(step+.5)*pitch;
            panel_box(scene,{x,center.y,key_face-.010},{pitch*.41,track_button_height,.010},
                      {48,69,82},true);
        }
    }
}

void draw_graphics_readout(Scene& scene, const LabGraphicSteps& active) {
    if (active[static_cast<unsigned>(LabGraphic::four_d)])
        panel_box(scene,hyper_button+Vec3{0,0,.002},{.32,.093,.001},{255,73,52},true);
    for (unsigned i=0;i<static_cast<unsigned>(LabGraphic::four_d);++i) {
        const auto center=track_center(i);
        const auto& control=graphic_controls[i];
        const bool enabled=active[i]<control.values.size();
        const auto color=enabled ? bank_colors[i/3] : amber;
        if (enabled) {
            const auto pitch=2*track_half/control.values.size();
            const auto x=center.x-track_half+(active[i]+.5)*pitch;
            panel_box(scene,{x,center.y,key_face+.001},{pitch*.41,track_button_height,.001},color,true);
        }
        panel_label(scene,center+Vec3{0,-.102,-.010},enabled ? control.values[active[i]] :
                    i==unsigned(LabGraphic::shading) ? "N/A FLAT" : "PICK ROOM",.015,color);
    }
}

// Chipped edges and shallow, irregular relief change the silhouette and catch the existing lights.
void stone_face(Scene& scene, Vec3 center, Vec3 u, Vec3 v, Color color, unsigned seed, double relief, unsigned divisions) {
    const auto first = scene.surfaces.size();
    Vec3 half_extent{};
    Vec3 grid[11][11];
    const auto n = cross(u,v);
    const auto normal = n*(1/std::sqrt(dot(n,n)));
    const auto noise = [seed](unsigned x, unsigned y) {
        auto bits = (seed+1)*0x9e3779b9u ^ (x+1)*0x85ebca6bu ^ (y+1)*0xc2b2ae35u;
        bits = (bits^(bits>>16))*0x7feb352du;
        return double((bits^(bits>>15)) & 255u)/255;
    };
    for (unsigned y = 0; y <= divisions; ++y) {
        for (unsigned x = 0; x <= divisions; ++x) {
            const bool edge = x == 0 || y == 0 || x == divisions || y == divisions;
            const double bevel = edge ? -.62 : .30;
            const double du = x == 0 || x == divisions ? 0 : (noise(x,y)-.5)*.095;
            const double dv = y == 0 || y == divisions ? 0 : (noise(y+21,x)-.5)*.095;
            grid[y][x] = center+u*(2.*x/divisions-1+du)+v*(2.*y/divisions-1+dv)
                +normal*(relief*(bevel+.75*noise(x+11,y)));
            const auto offset = grid[y][x]-center;
            half_extent.x = std::max(half_extent.x,std::abs(offset.x));
            half_extent.y = std::max(half_extent.y,std::abs(offset.y));
            half_extent.z = std::max(half_extent.z,std::abs(offset.z));
        }
    }
    const auto triangle = [&](Vec3 a, Vec3 b, Vec3 c) {
        const auto direction = cross(b-a,c-a);
        scene.surfaces.push_back({{a,b,c},direction*(1/std::sqrt(dot(direction,direction))),
                                  color,false,false,MaterialPattern::stone});
    };
    for (unsigned y = 0; y < divisions; ++y) {
        for (unsigned x = 0; x < divisions; ++x) {
            triangle(grid[y][x],grid[y][x+1],grid[y+1][x+1]);
            triangle(grid[y][x],grid[y+1][x+1],grid[y+1][x]);
        }
    }
    scene.decorative_batches.push_back({first,scene.surfaces.size()-first,center,half_extent});
}

void pipe_shell(Scene& scene, Vec3 center, double radius, double half_length, Color color) {
    constexpr int facets = 20;
    for (int i = 0; i < facets; ++i) {
        const double a = i*2*std::numbers::pi/facets, b = (i+1)*2*std::numbers::pi/facets;
        const Vec3 p{radius*std::cos(a),radius*std::sin(a),-half_length};
        const Vec3 q{radius*std::cos(b),radius*std::sin(b),-half_length};
        const Vec3 length{0,0,2*half_length};
        quad(scene,center+p,center+q,center+q+length,center+p+length,
             {std::cos((a+b)*.5),std::sin((a+b)*.5),0},color,false);
    }
}

void ring_wall(Scene& scene, Vec3 base, double radius, double height, Color color,
               bool emissive = false, bool glass = false) {
    constexpr int facets = 24;
    const Vec3 top{0,height,0};
    for (int i = 0; i < facets; ++i) {
        const double a = i*2*std::numbers::pi/facets;
        const double b = (i+1.)*2*std::numbers::pi/facets;
        const double mid = (a+b)*.5;
        const Vec3 normal{std::cos(mid),0,std::sin(mid)};
        const auto p = base+Vec3{radius*std::cos(a),0,radius*std::sin(a)};
        const auto q = base+Vec3{radius*std::cos(b),0,radius*std::sin(b)};
        if (glass) {
            // Leave each facet open around a narrow reflection so the electrodes stay visible.
            const auto stripe = p+(q-p)*(i%3 == 0 ? .34 : .12);
            quad(scene,p,stripe,stripe+top,p+top,normal,color,true);
        } else {
            quad(scene,p,q,q+top,p+top,normal,color,emissive);
        }
    }
}

void discharge_tube(Scene& scene, Vec3 foot, double height, Color glow, unsigned phase) {
    constexpr double radius = .20;
    for (const double y : {0.,height}) {
        const auto collar = foot+Vec3{0,y,0};
        ring_wall(scene,collar,radius+.055,.075,iron);
        ring_wall(scene,collar+Vec3{0,.075,0},radius+.032,.035,brass);
        ring_wall(scene,collar+Vec3{0,.11,0},radius+.014,.026,porcelain);
    }
    ring_wall(scene,foot+Vec3{0,.136,0},radius,height-.136,{85,129,139},true,true);
    ring_wall(scene,foot+Vec3{0,.14,0},.074,.23,brass);
    ring_wall(scene,foot+Vec3{0,height-.22,0},.064,.22,brass);
    const auto arc_base = foot+Vec3{0,.35,0};
    Vec3 last = arc_base;
    constexpr double offsets[]{0,.085,-.04,.10,-.09,.045,-.055,0};
    for (unsigned i = 1; i < 8; ++i) {
        const double x = offsets[i]*(phase%2 ? -1 : 1);
        const auto next = arc_base+Vec3{x,(height-.55)*i/7.,0};
        const Vec3 width{.011,0,0}, depth{0,0,.011};
        quad(scene,last-width,next-width,next+width,last+width,{0,0,-1},glow,true);
        quad(scene,last-width,next-width,next+width,last+width,{0,0,1},glow,true);
        quad(scene,last-depth,next-depth,next+depth,last+depth,{-1,0,0},glow,true);
        quad(scene,last-depth,next-depth,next+depth,last+depth,{1,0,0},glow,true);
        box(scene,next+Vec3{x*.6,-.13,-.035},{.015,.023,.014},{229,255,241},true,false);
        scene.boxes.back().lift = i%2 ? .12f : -.12f;
    }
}

void equipment(Scene& scene, double x, double z, Color glow) {
    box(scene,{x,.69,z},{1.36,.69,.65},iron);
    box(scene,{x,1.415,z},{1.42,.07,.71},brass);
    box(scene,{x,.93,z-.666},{1.21,.27,.024},{25,28,29},false,false);
    for (int i = 0; i < 9; ++i)
        box(scene,{x-.43+.076*i,.94,z-.695},{.013,.18,.019},{100,93,77},false,false);
    box(scene,{x+.72,.95,z-.702},{.40,.19,.026},{22,39,37},false,false);
    for (int i = 0; i < 24; ++i) {
        const double y = .95+.105*std::sin(i*.78)*std::sin(i*.135);
        box(scene,{x+.364+.031*i,y,z-.734},{.017,.016,.009},glow,true,false);
    }
    for (int i = 0; i < 4; ++i)
        box(scene,{x-1.05+.14*(i%2),1.04-.18*(i/2),z-.70},{.038,.04,.023},
            i == 1 ? amber : iron,i == 1,false);
    for (int i = 0; i < 4; ++i) {
        const double tube_x = x-.9+.6*i;
        box(scene,{tube_x,1.52,z},{.245,.055,.28},iron,false,false);
        discharge_tube(scene,{tube_x,1.57,z},1.13+.19*(i%3),glow,i);
    }
    box(scene,{x,3.39,z},{1.38,.14,.32},iron,false,false);
    for (int i = 0; i < 9; ++i)
        box(scene,{x-1.13+.28*i,3.39,z-.33},{.060,.025,.02},i%3 ? glow : amber,true,false);
    scene.lights.push_back({{{x,2.6,z-.53},glow,1.22},6.1});
}

void instrument(Scene& scene, double x, double z) {
    box(scene,{x,1.49,z},{.78,1.49,.47},iron);
    box(scene,{x,2.30,z-.48},{.62,.46,.026},{24,37,32},false,false);
    for (int i = 0; i < 29; ++i) {
        const double y = .28*std::sin(i*.59)*std::sin(i*.15);
        box(scene,{x-.56+.04*i,2.30+y,z-.514},{.022,.017,.01},{117,188,95},true,false);
    }
    for (int row = 0; row < 3; ++row) {
        for (int i = 0; i < 7; ++i) {
            const double dx = x-.54+.18*i;
            const double y = .57+.29*row;
            box(scene,{dx,y,z-.484},{.057,.072,.024},brass,false,false);
            box(scene,{dx,y,z-.517},{.025,.035,.016},i%3 == row ? amber : Color{49,65,56},i%3 == row,false);
        }
    }
}
}

Scene make_world_lab(bool portal_open, std::size_t* display_start, LabRelief relief, bool graphics_readout) {
    const auto divisions = static_cast<unsigned>(relief);
    if (relief != LabRelief::low && relief != LabRelief::medium && relief != LabRelief::high)
        throw std::invalid_argument("invalid World Lab relief detail");
    Scene scene;
    scene.surfaces.reserve(85000);
    scene.stationary = {{0,4.65,5.4},{197,179,143},.85};
    box(scene,{0,-.22,9},{8,.22,11},{47,50,48});
    scene.boxes.back().pattern = MaterialPattern::stone;
    box(scene,{0,5.6,9},{8,.18,11},{42,44,39});
    box(scene,{0,2.75,-2},{8,2.75,.22},iron);
    if (!portal_open) box(scene,{0,2.75,20},{8,2.75,.22},iron);
    for (int row = 0; row < 12; ++row) {
        for (int col = 0; col < 10; ++col) {
            const double x = -6.98+1.55*col+.12*(row%2);
            const double z = -.95+1.24*row;
            const std::uint8_t gray = 45+(row*13+col*7)%14;
            stone_face(scene,{x,.012,z},{.759,0,0},{0,0,-.605},
                       {gray,gray,static_cast<std::uint8_t>(gray-5)},row*10+col,.015,divisions);
        }
    }
    constexpr Color masonry[]{{71,72,65},{62,64,59},{80,78,66},{65,66,55},{53,58,54}};
    for (double z : {3.6,7.3,11.,14.7,18.4})
        box(scene,{0,5.25,z},{7.72,.18,.19},iron,false,false);
    for (const double side : {-1.,1.}) {
        box(scene,{side*8,2.75,9},{.25,2.75,11},{35,39,36});
        for (int course = 0; course < 9; ++course) {
            for (int segment = 0; segment < 14; ++segment) {
                const double z = -.82+1.46*segment+.62*(course%2);
                stone_face(scene,{side*7.678,.32+.60*course,z},{0,0,side*.714},{0,.284,0},
                           masonry[(course*13+segment*7)%5],course*14+segment+(side > 0 ? 150 : 0),.027,divisions);
            }
        }
        for (int streak = 0; streak < 48; ++streak) {
            const double z = -.43+.426*streak;
            const double y = .6+.39*((streak*13)%11);
            const double x = side*7.648;
            const double width = .05+.031*(streak%5);
            const double drop = .08+.065*(streak%9);
            scene.surfaces.push_back({{{{x,y,z-width},{x,y,z+width},{x,y-drop,z+width*.26}}},
                                      {-side,0,0},{38,40,33},false});
        }
        for (double z : {3.6,7.3,11.,14.7,18.4}) {
            box(scene,{side*7.44,2.72,z},{.31,2.72,.195},iron);
            box(scene,{side*7.40,.29,z},{.40,.29,.29},iron);
        }
        for (int pipe = 0; pipe < 3; ++pipe) {
            const double x = side*(3.7+.33*pipe);
            const double y = 5.02-.16*(pipe%2);
            pipe_shell(scene,{x,y,9},.086,10.8,pipe%2 ? iron : Color{110,76,48});
            for (int clamp = 0; clamp < 12; ++clamp)
                pipe_shell(scene,{x,y,-.7+clamp*1.67},.121,.068,iron);
        }
        for (int i = 0; i < 48; ++i) {
            const double z = 2.9+.185*i;
            box(scene,{side*2.1,.008,z},{.32,.008,.031},{71,74,67},false,false);
        }
        for (int i = 0; i < 8; ++i) {
            const double z = 3.3+1.05*i;
            box(scene,{side*1.30,.013,z},{.041,.013,.27},i%3 ? Color{167,101,38} : amber,true,false);
        }
    }
    equipment(scene,2.77,8.65,cyan);
    equipment(scene,-4.62,9.1,violet);
    instrument(scene,3.90,10.5);
    instrument(scene,-4.2,11.4);
    for (const int i : {0,1,2,7,8,9}) {
        const double x = -6.7+1.48*i;
        box(scene,{x,2.58,14.15},{.72,2.58,.19},{54,58,51});
        box(scene,{x,2.58,13.93},{.045,2.58,.035},iron,false,false);
        for (int vent = 0; vent < 8; ++vent)
            box(scene,{x+.18,3.05+.21*vent,13.923},{.35,.037,.039},{30,32,29},false,false);
    }
    for (double z : {4.8,9.6,13.3}) {
        box(scene,{0,5.05,z},{.81,.11,.22},iron,false,false);
        box(scene,{0,4.92,z},{.63,.035,.11},{215,192,137},true,false);
        for (int rib = 0; rib < 7; ++rib)
            box(scene,{-.66+.22*rib,4.878,z},{.023,.02,.15},iron,false,false);
        scene.lights.push_back({{{0,4.79,z},{225,192,136},.92},5.7});
    }

    build_console(scene);
    build_presets(scene);
    scene.lights.push_back({{{-4.10,2.88,2.85},{194,220,233},.64},3.2});

    const auto display = scene.surfaces.size();
    if (display_start) *display_start = display;
    const LabGraphicSteps defaults{0,1,3};
    set_lab_display(scene,display,{},portal_open,graphics_readout ? &defaults : nullptr);
    return scene;
}

std::span<const LabPreset> lab_presets() { return presets; }

std::span<const LabGraphicControl> lab_graphic_controls() { return graphic_controls; }

void set_lab_display(Scene& scene, std::size_t static_surfaces, const LabSelections& selections, bool portal_open,
                     const LabGraphicSteps* graphics) {
    scene.surfaces.resize(static_surfaces);
    constexpr std::string_view empty[]{"SELECT A ROOM","DEFAULT","OPTIONAL"};
    for (unsigned row=0;row<selections.size();++row) {
        const auto text=selections[row].empty() ? empty[row] : selections[row];
        const auto pixel=std::min(.021,1.48/(6*text.size()-1));
        panel_label(scene,{-1.634,button_center(row,0).y-.052,.063},text,pixel,ink);
    }
    const auto status=portal_open ? cyan : amber;
    panel_box(scene,{-2.49,.505,.063},{.044,.030,.003},status,true);
    panel_label(scene,{-1.618,.505,.067},portal_open ? "FAR WALL OPEN" : "SELECT DESTINATION",.014,status);
    if (graphics) {
        draw_graphics_readout(scene,*graphics);
        for (unsigned row=0;row<std::size(presets);++row) {
            if (!std::equal(presets[row].steps.begin(),presets[row].steps.end(),
                            graphics->begin()+unsigned(LabGraphic::shading))) continue;
            const auto key=preset_button(row);
            panel_box(scene,{.99,key.y,.059},{.047,.039,.005},amber,true,preset_face);
        }
    }
}

namespace {
bool near_panel(Vec3 position, Vec3 face) {
    const auto delta=position-face;
    return delta.x*delta.x+delta.z*delta.z<=5.6*5.6 &&
        delta.z<.20 && position.y>=.60 && position.y<=3.0;
}

std::optional<Vec3> aim_console(const Camera& camera, Vec3 face = console_face) {
    if (!near_panel(camera.position,face)) return {};
    const auto origin=camera.position-face;
    const auto ray=ViewGeometry(camera,1,1).forward;
    const auto approach=dot(ray,console_normal);
    if (approach>=-.01) return {};
    const double distance=(key_face-dot(origin,console_normal))/approach;
    if (distance<=0 || distance>7.4) return {};
    const auto hit=origin+ray*distance;
    return Vec3{hit.x,dot(hit,console_up),key_face};
}
bool hits(Vec3 at, Vec3 center,double width,double height) {
    return std::abs(at.x-center.x)<=width && std::abs(at.y-center.y)<=height;
}
} // namespace

std::optional<LabGraphicHit> aim_lab_graphic(const Camera& camera) {
    const auto hit=aim_console(camera);
    if (!hit) return {};
    if (hits(*hit,hyper_button,.32,.093)) return LabGraphicHit{LabGraphic::four_d,0};
    for (unsigned i=0;i<static_cast<unsigned>(LabGraphic::four_d);++i) {
        const auto center=track_center(i);
        if (!hits(*hit,center,track_half,track_button_height)) continue;
        const auto count=static_cast<unsigned>(graphic_controls[i].values.size());
        const auto step=static_cast<unsigned>((hit->x-center.x+track_half)*count/(2*track_half));
        return LabGraphicHit{static_cast<LabGraphic>(i),std::min(step,count-1)};
    }
    return {};
}

bool near_lab_console(Vec3 position) {
    return near_panel(position,console_face);
}

std::optional<LabButton> aim_lab_button(const Camera& camera) {
    const auto hit=aim_console(camera);
    if (!hit) return {};
    if (hits(*hit,setup_button,.64,.088)) return LabButton::graphics;
    if (hits(*hit,cmr_button,cmr_width,shortcut_height)) return LabButton::cmr;
    for (unsigned row=0;row<3;++row) for (unsigned column=0;column<2;++column)
        if (hits(*hit,button_center(row,column),key_width,key_height))
            return static_cast<LabButton>(row*2+column);
    return {};
}

std::optional<unsigned> aim_lab_preset(const Camera& camera) {
    const auto hit=aim_console(camera,preset_face);
    if (!hit) return {};
    for (unsigned row=0;row<std::size(presets);++row)
        if (hits(*hit,preset_button(row),preset_key_width,preset_key_height)) return row;
    return {};
}

bool crosses_lab_portal(Vec3 before, Vec3 after) {
    if (before.z >= portal_z || after.z < portal_z) return false;
    const double t = (portal_z-before.z)/(after.z-before.z);
    const auto hit = before+(after-before)*t;
    return std::abs(hit.x) < opening-.22 && hit.y > .15 && hit.y < 5.40;
}

Camera cross_lab_wall(Camera lab_pose, const Camera& destination) {
    lab_pose.position = destination.position+(lab_pose.position-Vec3{0,1.68,portal_z});
    lab_pose.near_z = destination.near_z;
    lab_pose.far_z = destination.far_z;
    lab_pose.vertical_fov = destination.vertical_fov;
    return lab_pose;
}

void append_lab_portal_display(Scene& lab, std::string_view name, std::span<const std::uint32_t> pixels,
                               unsigned width, unsigned height) {
    if (!name.empty()) stencil(lab,{0,4.6,portal_z-.025},name,.029,cyan);
    if (!width || !height || pixels.size() != std::size_t(width)*height) return;
    constexpr double left = -3.7, top = 4.12, z = portal_z+.012;
    const double step_x = 7.4/width, step_y = 3.9/height;
    for (unsigned y = 0; y < height; ++y) for (unsigned x = 0; x < width; ++x) {
        const auto color = pixels[std::size_t(y)*width+x];
        const Color ink{std::uint8_t(color>>16),std::uint8_t(color>>8),std::uint8_t(color)};
        const Vec3 a{left+x*step_x,top-y*step_y,z};
        const auto b = a+Vec3{step_x,0,0};
        quad(lab,a,b,b-Vec3{0,step_y,0},a-Vec3{0,step_y,0},{0,0,-1},ink,true);
    }
}

void append_lab_destination(Scene& lab, const Scene& destination, const State& arrival) {
    const auto start = arrival.camera.position;
    const Vec3 shift{-start.x,1.68-start.y,portal_z-start.z};
    const auto visible = [](Vec3 p, Vec3 h) {
        return std::abs(p.x) <= 18+h.x && p.z+h.z > portal_z && p.z-h.z < portal_z+30;
    };
    for (auto object : destination.boxes) {
        object.center = box_center(object,arrival)+shift;
        if (!visible(object.center,object.half_extent)) continue;
        if (const auto near = object.center.z-object.half_extent.z; near < portal_z) {
            const auto cut = (portal_z-near)*.5;
            object.center.z += cut;
            object.half_extent.z -= cut;
        }
        object.solid = object.animated = false;
        object.lift = 0;
        lab.boxes.push_back(object);
    }
    for (auto tile : destination.tiles) {
        tile.center = tile.center+shift;
        if (!visible(tile.center,{.5,0,.5})) continue;
        const auto p = tile.center;
        const auto near = std::max(portal_z,p.z-.5);
        const Vec3 a{p.x-.5,p.y,near}, b{p.x-.5,p.y,p.z+.5};
        const Vec3 c{p.x+.5,p.y,p.z+.5}, d{p.x+.5,p.y,near};
        lab.surfaces.push_back({{a,b,c},{0,1,0},tile.color,false,false,tile.pattern});
        lab.surfaces.push_back({{a,c,d},{0,1,0},tile.color,false,false,tile.pattern});
    }
    for (auto surface : destination.surfaces) {
        for (auto& vertex : surface.vertices) vertex = vertex+shift;
        const auto& p = surface.vertices;
        const Vec3 center = (p[0]+p[1]+p[2])*(1.0/3);
        const Vec3 bounds{std::max({std::abs(p[0].x-center.x),std::abs(p[1].x-center.x),std::abs(p[2].x-center.x)}),
                          0,std::max({std::abs(p[0].z-center.z),std::abs(p[1].z-center.z),std::abs(p[2].z-center.z)})};
        if (!visible(center,bounds)) continue;
        std::array<Vec3,4> polygon;
        unsigned count = 0;
        auto prev = p.back();
        for (const auto point : p) {
            if ((prev.z < portal_z) != (point.z < portal_z))
                polygon[count++] = prev+(point-prev)*((portal_z-prev.z)/(point.z-prev.z));
            if (point.z >= portal_z) polygon[count++] = point;
            prev = point;
        }
        surface.walkable = false;
        for (unsigned i = 2; i < count; ++i) {
            surface.vertices = {polygon[0],polygon[i-1],polygon[i]};
            lab.surfaces.push_back(surface);
        }
    }
    if (destination.stationary.power > 0)
        lab.lights.push_back({{destination.stationary.position+shift,destination.stationary.color,
                              destination.stationary.power},24});
}

} // namespace dre::chamber
