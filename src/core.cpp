#include "dre/core.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <thread>
#include <numeric>
#include <stdexcept>
#include <unistd.h>
namespace dre {
Hardware hardware() {
 Hardware h{std::thread::hardware_concurrency(),{}, {},0,{}};
 std::ifstream f("/proc/cpuinfo"); std::string s;
 while(std::getline(f,s)) {
  auto p=s.find(':'); if(p==std::string::npos) continue;
  if(h.cpu.empty() && s.starts_with("model name")) h.cpu=s.substr(p+1);
  if(h.flags.empty() && s.starts_with("flags")) h.flags=s.substr(p+1);
 }
 auto pages=sysconf(_SC_PHYS_PAGES), size=sysconf(_SC_PAGESIZE);
 if(pages>0 && size>0) h.ram_bytes=std::uint64_t(pages)*std::uint64_t(size);
 std::error_code ec;
 std::vector<std::filesystem::path> paths;
 for(auto it = std::filesystem::directory_iterator("/sys/devices/system/cpu/cpu0/cache",ec);
     !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) paths.push_back(it->path());
 std::sort(paths.begin(), paths.end());
 for(const auto& path:paths) {
  std::string level,type,capacity;
  std::ifstream(path/"level")>>level;
  std::ifstream(path/"type")>>type;
  std::ifstream(path/"size")>>capacity;
  if(!level.empty()) h.caches+="L"+level+" "+type+" "+capacity+"; ";
 }
 return h;
}
double percentile(std::vector<double> s,double p) {
 if(s.empty() || !std::isfinite(p) || p<0 || p>1) throw std::invalid_argument("percentile");
 if(std::any_of(s.begin(),s.end(),[](double sample){return !std::isfinite(sample);}))
  throw std::invalid_argument("non-finite percentile sample");
 std::sort(s.begin(),s.end());
 if(p == .5) return std::midpoint(s[(s.size()-1)/2], s[s.size()/2]);
 const auto rank = static_cast<std::size_t>(std::ceil(p*s.size()));
 return s[rank ? rank-1 : 0];
}
Framebuffer::Framebuffer(unsigned w,unsigned h):width(w),height(h) {
 if(!w || !h || w>8192 || h>8192) throw std::invalid_argument("framebuffer dimensions");
 storage.resize(std::size_t(w)*h);
}
void Framebuffer::pattern(unsigned phase) {
 for(unsigned y=0;y<height;++y) for(unsigned x=0;x<width;++x)
 storage[std::size_t(y)*width+x]=0xff000000u|(((x+phase)&255u)<<16)|((y&255u)<<8)|((x^y)&255u);
}
}
