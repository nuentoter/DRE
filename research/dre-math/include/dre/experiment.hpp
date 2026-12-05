#pragma once
#include "math_geometry.hpp"
#include <array>
#include <vector>
#include <cstdint>
#include <stdexcept>
namespace dre::experiment {
using namespace math_geometry;
using math_geometry::intersect;
enum class Engine { Pythagorean, Euclidean };
struct Object { Radial radial; std::array<Plane,6> planes; std::uint32_t color; };
inline Vec unit(Vec v){return v*(1/std::sqrt(dot(v,v)));}
inline Object construct(Vec c,double base,unsigned n,unsigned d,std::uint32_t color){
 if(!(base>0)||!n||!d)throw std::invalid_argument("ratio");
 double r=base*n/d; Object o{{c,base,n,d},{},color};
 o.planes={Plane{{1,0,0},c.x+r},Plane{{-1,0,0},-c.x+r},Plane{{0,1,0},c.y+r},Plane{{0,-1,0},-c.y+r},Plane{{0,0,1},c.z+r},Plane{{0,0,-1},-c.z+r}};return o;
}
class Scene { std::vector<Object> objects; unsigned revision=0; public: const auto& items() const{return objects;} unsigned version() const{return revision;} void rebuild(unsigned phase){objects.clear(); for(int y=-2;y<=2;++y)for(int x=-3;x<=3;++x){double z=9+0.35*((x*x+y*y)%4); objects.push_back(construct({x*1.7,y*1.7,z},0.65, unsigned(3+(x*x+y*y)%3),4,0x80b0d0));} objects.push_back(construct({std::sin(phase*.1)*2,0,5},1,3,4,0xe5a050));++revision;} };
struct Frame {unsigned w,h; std::vector<std::uint32_t> pixels;};
struct Renderer { Frame frame; bool valid=false; unsigned revision=0; Engine last{}; double last_camera=0; const Scene* last_scene=nullptr; std::uint64_t queries=0;
 Renderer(unsigned w,unsigned h):frame{w,h,{}}{if(!w||!h||w>8192||h>8192)throw std::invalid_argument("dimensions");frame.pixels.resize(std::size_t(w)*h);}
 const Frame& render(const Scene& scene,Engine engine,double camera=0,bool reuse=true){queries=0;if(reuse&&valid&&last_scene==&scene&&revision==scene.version()&&last==engine&&last_camera==camera)return frame;
 Vec light=unit({-1,2,-3});for(unsigned y=0;y<frame.h;++y)for(unsigned x=0;x<frame.w;++x){Ray ray{{camera,0,0},{(2.0*x+1-frame.w)/frame.h,(frame.h-2.0*y-1)/frame.h,1}}; Hit best;std::uint32_t color=0;for(auto& o:scene.items()){++queries;Hit h=engine==Engine::Pythagorean?intersect(ray,o.radial):intersect(ray,std::span<const Plane>(o.planes));if(h.found&&h.t<best.t){best=h;color=o.color;}}std::uint32_t p=0xff101820;if(best.found){double s=.18+.82*std::max(0.0,dot(best.normal,light));p=0xff000000;for(unsigned shift:{0u,8u,16u})p|=std::uint32_t(((color>>shift)&255)*s)<<shift;}frame.pixels[std::size_t(y)*frame.w+x]=p;}
 valid=true;last_scene=&scene;revision=scene.version();last=engine;last_camera=camera;return frame;}
};
}
