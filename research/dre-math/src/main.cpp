#include "dre/experiment.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
using namespace dre::experiment;
int main(int argc,char**argv){unsigned w=320,h=240;if(argc==3){w=std::stoul(argv[1]);h=std::stoul(argv[2]);}Scene scene;scene.rebuild(0);Renderer r(w,h);std::cout<<"engine,width,height,median_ms,p95_ms,p99_ms,queries,frame_bytes,checksum\n";for(auto e:{Engine::Pythagorean,Engine::Euclidean}){std::string name=e==Engine::Pythagorean?"pythagorean":"euclidean";std::vector<double> times;for(int i=-3;i<15;++i){auto a=std::chrono::steady_clock::now();r.render(scene,e,0,false);auto b=std::chrono::steady_clock::now();if(i>=0)times.push_back(std::chrono::duration<double,std::milli>(b-a).count());}std::sort(times.begin(),times.end());std::uint64_t sum=0;for(auto p:r.frame.pixels)sum=sum*31+p;std::cout<<name<<','<<w<<','<<h<<','<<times[7]<<','<<times[14]<<','<<times[14]<<','<<r.queries<<','<<r.frame.pixels.size()*4<<','<<sum<<'\n';std::ofstream f(name+".ppm",std::ios::binary);f<<"P6\n"<<w<<' '<<h<<"\n255\n";for(auto p:r.frame.pixels){char rgb[]={char(p>>16),char(p>>8),char(p)};f.write(rgb,3);}if(!f)return 1;} }
