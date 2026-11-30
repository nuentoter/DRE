#include "dre/hyper/chamber.hpp"

namespace dre::hyper {
chamber::Scene make_chamber() {
    chamber::Scene result;
    result.stationary = {{-3,4.5,3},{207,226,255},2};
    result.boxes = {
        {{0,-.25,6},{6,.25,7},{43,53,62}},
        {{0,5.4,6},{6,.20,7},{47,56,66}},
        {{-6,2.6,6},{.2,2.6,7},{55,73,90}},
        {{6,2.6,6},{.2,2.6,7},{55,73,90}},
        {{0,2.6,13},{6,2.6,.2},{73,63,88}},
        {{0,2.6,-1},{6,2.6,.2},{55,73,90}},
        {{0,.38,7},{1.30,.38,1.30},{122,130,146}},
        {{0,.79,7},{1.45,.045,1.45},{56,151,166},0,false,true},
        {{-3,.50,7},{.5,.50,.5},{212,131,65}},
        {{3,.50,7},{.5,.50,.5},{100,169,116}},
    };
    for (int z=1;z<13;++z)
        for (int side : {-1,1})
            result.boxes.push_back({{side*2.0,.01,double(z)},{.025,.01,.35},{68,137,160},0,false,true,false});
    return result;
}
chamber::State chamber_state() {
    chamber::State result;
    result.camera.position = {0,1.68,1};
    result.camera.pitch = 0;
    result.camera.far_z = 40;
    return result;
}
void append_mesh(chamber::Scene& scene,const Mesh& mesh,Point origin) {
    const auto position=[&](Point p) {
        return chamber::Vec3{p[0]+origin[0],p[1]+origin[1],p[2]+origin[2]};
    };
    for (const auto& triangle : mesh.triangles) {
        const auto a=position(triangle.a), b=position(triangle.b), c=position(triangle.c);
        const auto u=b-a,v=c-a;
        const auto n=normalize(Point{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x});
        if (!n) continue;
        scene.surfaces.push_back({{a,b,c},{(*n)[0],(*n)[1],(*n)[2]},{96,205,233},false,false});
    }
}
} // namespace dre::hyper
