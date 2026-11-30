#include "dre/cmr/renderer.hpp"

#include <algorithm>
#include <stdexcept>

namespace dre::cmr {
namespace {
constexpr SceneInfo registry[]{
    {"K-001","Compact Sphere"},{"K-002","Harmonic Cube"},{"K-003","Throne Chamber"},
    {"K-004","Invariant Corridor"},{"K-005","Living Material"},{"K-006","Infinite City"},
    {"K-007","Metric Chamber"},{"K-008","Dimensional LOD Gallery"},
    {"K-009","Material Coupling Gallery"},{"K-010","Comparative Benchmark"},
};
}

std::span<const SceneInfo> scenes() { return registry; }

chamber::Camera camera(unsigned scene) {
    if (scene>=std::size(registry)) throw std::invalid_argument("invalid CMR scene");
    chamber::Camera pose;
    pose.position={0,1.65,-3.5};
    pose.pitch=-.07;
    pose.far_z=90;
    if (scene==3 || scene==5 || scene==7) {
        pose.position={-1.9,1.8,-3.5};
        pose.yaw=.19;
    }
    return pose;
}

std::vector<Primitive> make_scene(unsigned scene,unsigned repetitions) {
    if (scene>=std::size(registry) || repetitions<1 || repetitions>32)
        throw std::invalid_argument("invalid CMR scene or repetition count");
    std::vector<Primitive> p;
    const auto box=[&](Vec3 center,Vec3 half,Color color,double harmonics=0,Vec3 direction={1,.25,.5},double yaw=0) {
        p.push_back({center,half,direction,color,Shape::box,harmonics,yaw});
    };
    const auto sphere=[&](Vec3 center,double r,Color color,Vec3 direction={1,.25,.5}) {
        p.push_back({center,{r,r,r},direction,color,Shape::sphere,1,0});
    };
    constexpr Color steel{65,84,100}, bronze{174,118,73}, pale{178,175,149}, turquoise{76,192,173};
    if (scene==9) {
        // Axis-aligned geometry shared by the raster comparison fixture.
        box({0,0,5},{8,.1,11},steel);
        box({0,1.1,2},{1,1,1},turquoise);
        box({-2.1,.6,4.8},{.6,.5,.6},bronze);
        box({1.8,1.4,5.4},{.52,1.3,.52},pale);
        return p;
    }
    box({0,-.08,25},{14,.1,32},steel);
    if (scene==0 || scene==1 || scene==4) {
        box({0,.15,2},{1.45,.15,1.25},steel);
        box({0,.40,2},{1.20,.10,1.06},bronze);
        if (scene==1) box({0,1.45,2},{.91,.91,.91},turquoise,1,{1,-.4,.6},.32);
        else sphere({0,1.56,2},1,scene==4 ? Color{210,103,115} : turquoise,
                    scene==4 ? Vec3{-.63,1,.65} : Vec3{1,.38,.53});
    } else if (scene==2) {
        for (int row=0;row<9;++row) for (int column=-5;column<=5;++column) {
            box({column*1.03+(.12*(row%2)),.21+row*.42,8},{.502,.197,.21},
                {std::uint8_t(121+(row+column+10)%4*9),116,103});
        }
        for (double x:{-4.,4.}) for (double z:{2.,5.4,7.3}) {
            box({x,.25,z},{.55,.25,.55},pale);
            box({x,1.98,z},{.35,1.51,.35},pale,.14,{.9,.03,.8});
            box({x,3.7,z},{.62,.21,.62},bronze);
        }
        for (int row=0;row<5;++row) for (int col=-5;col<=5;++col)
            box({col*.93,.03,row*.94},{.453,.016,.453},pale);
        box({0,.26,5.7},{1.4,.24,.95},pale);
        box({0,.72,5.9},{.94,.22,.63},pale);
        box({0,1.65,6.39},{.91,.92,.2},bronze,.25);
        for (const auto x:{-.83,.83}) box({x,1.06,5.91},{.13,.14,.55},pale);
        box({0,2.93,4.9},{.43,.43,.43},turquoise,1,{1,.6,.2},.54);
        p.back().spins=true;
    } else if (scene==3 || scene==5) {
        const unsigned cells=std::min(repetitions,32u);
        for (unsigned i=0;i<cells;++i) {
            const double z=.9+3.4*i;
            for (double side:{-1.,1.}) {
                if (scene==3) {
                    box({3*side,1.5,z},{.32,1.5,.34},pale);
                    box({3*side,.23,z},{.52,.23,.49},bronze);
                } else {
                    const double height=1.5+double((i*7+unsigned(side>0)*3)%9)*.4;
                    box({4.6*side,height*.5,z},{1.35,height*.5,1.37},pale,.1,{.1,1,.1});
                    for (double y=.55;y<height-.25;y+=.55)
                        box({3.23*side,y,z},{.045,.11,1.09},bronze);
                }
            }
            if (scene==3) box({0,3.2,z},{3.42,.2,.33},steel);
            else {
                box({0,-.1,z},{8,.105,1.70},steel);
                box({0,.028,z},{.07,.015,.74},pale);
            }
        }
    } else if (scene==6) {
        sphere({0,1.48,3},1.23,turquoise);
        for (int i=-5;i<=5;++i) {
            box({i*.77,2.2,6.4},{.022,2.15,.03},pale);
            box({0,.13+.41*(i+5),6.4},{3.87,.022,.03},i%2==0 ? bronze : pale);
        }
    } else if (scene==7) {
        for (unsigned i=0;i<8;++i) {
            const Vec3 point{(i%2==0 ? .85 : -.85),1.2,1.4+2.7*i};
            sphere(point,.67,turquoise);
            box({point.x,.18,point.z},{.79,.17,.79},bronze);
        }
    } else if (scene==8) {
        constexpr Color colors[]{{155,150,136},{178,104,60},{169,88,70},
                                 {133,182,202},{117,138,184},{193,100,119}};
        constexpr Vec3 directions[]{{1,.7,.4},{.12,1,.2},{.25,.9,.6},
                                    {.02,1,.07},{1,.9,.03},{.5,.6,.9}};
        for (unsigned i=0;i<6;++i) {
            const double x=(int(i%3)-1)*1.5, y=i<3 ? .80 : 2.1;
            if (i==5) sphere({x,y,3},.56,colors[i],directions[i]);
            else box({x,y,3},{.56,.52,.46},colors[i],.48,directions[i],.16);
        }
    }
    return p;
}
} // namespace dre::cmr
