#include <cstdint>
#include <iostream>
#include <vector>
int main(){int errors=0;for(int64_t x=-20;x<=20;++x){int64_t a=0,b=0,p=1;for(int k=0;k<6;++k){a+=(k+1)*p;p*=x;}for(int k=5;k>=0;--k)b=b*x+k+1;errors+=a!=b;}std::vector<int> tile(256),dense(65536),x(4096),y(4096);for(int i=0;i<256;++i)tile[i]=i*17%31;for(int i=0;i<65536;++i)dense[i]=tile[i%256];for(int t=0;t<32;++t){for(int i=0;i<4096;++i)y[i]=(x[i]+x[(i+1)%4096]+i+t)%65536;x.swap(y);for(int i:x)errors+=dense[i]!=tile[i%256];}std::cout<<"{\"polynomial_cases\":41,\"terrain_queries\":131072,\"mismatches\":"<<errors<<"}\n";return errors!=0;}
