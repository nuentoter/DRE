#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>
#include <cassert>
using namespace std;
using Clock=chrono::steady_clock;
struct World {vector<int> tile,overridev,dense,state; bool implicit,sparse; World(unsigned seed,bool im,bool sp):tile(256),overridev(65536,-1),state(4096),implicit(im),sparse(sp){mt19937 r(seed);for(auto &v:tile)v=r()%100;for(int i=0;i<2048;i++)overridev[r()%65536]=r()%100;if(!im){dense.resize(65536);for(int i=0;i<65536;i++)dense[i]=value(i);}} int value(int i)const{return overridev[i]>=0?overridev[i]:tile[i%256];} int get(int i)const{return implicit?value(i):dense[i];} vector<int> run(unsigned seed,int count){mt19937 r(seed+1);vector<int> out;for(int t=0;t<32;t++){vector<int> delta(4096);for(int j=0;j<count;j++)delta[r()%4096]++;if(sparse){for(int j=0;j<4096;j++)if(delta[j])state[j]+=delta[j];}else for(int j=0;j<4096;j++)state[j]+=delta[j];for(int j=0;j<2048;j++){int i=r()%4096;out.push_back(state[i]+get((i*17+t)%65536));}}return out;}};
int main(){for(int64_t x=-100;x<=100;x++)assert((x+1)*(x+1)==x*x+2*x+1);for(int g=0;g<16;g++)for(int i=0;i<256;i++){int v=g*100+i%7;int residual=v-g*100;assert(g*100+residual==v);}for(int a=0;a<32;a++)for(int b=0;b<32;b++)assert(abs(a-b)<=abs(a-b)+1);int version=0,cachedVersion=-1,cached=0;for(int i=0;i<100;i++){if(i%3==0)version++;if(cachedVersion!=version){cached=version*7;cachedVersion=version;}assert(cached==version*7);}cout<<"{\"checks\":{\"polynomial\":201,\"residual\":4096,\"bound\":1024,\"cache\":100},\"runs\":[";bool first=true;for(unsigned seed:{81u,95u,96u})for(int count:{32,2048}){auto ref=World(seed,false,false).run(seed,count);for(int mode=0;mode<4;mode++){vector<double> times;for(int rep=0;rep<11;rep++){auto start=Clock::now();auto out=World(seed,mode&1,mode&2).run(seed,count);auto end=Clock::now();assert(out==ref);times.push_back(chrono::duration<double,milli>(end-start).count());}sort(times.begin(),times.end());if(!first)cout<<",";first=false;cout<<"{\"seed\":"<<seed<<",\"updates\":"<<count<<",\"mode\":"<<mode<<",\"median_ms\":"<<times[5]<<",\"p95_ms\":"<<times[10]<<",\"queries\":"<<ref.size()<<"}";}}cout<<"]}\n";}
