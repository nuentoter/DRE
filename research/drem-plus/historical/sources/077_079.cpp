#include <iostream>
#include <vector>
#include <chrono>
#include <algorithm>
#include <cstdint>
using namespace std; using C=chrono::steady_clock;
int main(){vector<double>a,b,c,d; long long s1=0,s2=0,w1=0,w2=0;for(int rep=0;rep<11;rep++){for(int mode=0;mode<2;mode++){auto t=C::now();long long s=0;for(int i=0;i<200000;i++){long long x=i%41-20,y=0;if(mode){for(int k=5;k>=0;k--)y=y*x+k+1;}else{long long p=1;for(int k=0;k<6;k++){y+=(k+1)*p;p*=x;}}s+=y;}double ms=chrono::duration<double,milli>(C::now()-t).count();(mode?b:a).push_back(ms);(mode?s2:s1)=s;}
for(int mode=0;mode<2;mode++){auto t=C::now();vector<int> tile(256),terrain(mode?0:65536),x(4096),y(4096);for(int i=0;i<256;i++)tile[i]=(i*17)%31;for(int i=0;i<(int)terrain.size();i++)terrain[i]=tile[i%256];long long s=0;for(int tick=0;tick<32;tick++){for(int i=0;i<4096;i++)y[i]=(x[i]+x[(i+1)%4096]+i+tick)%65536;x.swap(y);for(int i=0;i<4096;i++)s+=mode?tile[x[i]%256]:terrain[x[i]];} (mode?d:c).push_back(chrono::duration<double,milli>(C::now()-t).count());(mode?w2:w1)=s;}}
for(auto*p:{&a,&b,&c,&d})sort(p->begin(),p->end());cout<<"{\"077\":{\"direct_ms\":"<<a[5]<<",\"horner_ms\":"<<b[5]<<",\"checksum_equal\":"<<(s1==s2?"true":"false")<<"},\"079\":{\"dense_ms\":"<<c[5]<<",\"tile_ms\":"<<d[5]<<",\"checksum_equal\":"<<(w1==w2?"true":"false")<<"}}\n";}
