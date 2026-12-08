#include "dre/core.hpp"
#include <limits>
#include <stdexcept>
int main(){
 dre::Framebuffer fb(4,3);
 fb.pattern(0);
 if(fb.pixels().size()!=12 || fb.pixels()[0]!=0xff000000u || fb.pixels()[1]!=0xff010001u) return 1;
 if(dre::percentile({3,1,2},.5)!=2) return 2;
 try {dre::Framebuffer bad(0,1);return 3;} catch(const std::invalid_argument&){}
 fb.pattern(255);
 if(fb.pixels()[1]!=0xff000001u || fb.pixels()[9]!=0xff000203u) return 4;
 if(dre::percentile({1,2,3,4},.5)!=2.5 || dre::percentile({1,2,3,4},.99)!=4) return 5;
 try {dre::percentile({},.5);return 6;} catch(const std::invalid_argument&){}
 try {dre::percentile({1,std::numeric_limits<double>::quiet_NaN(),2},.5);return 7;}
 catch(const std::invalid_argument&){}
 try {dre::percentile({-std::numeric_limits<double>::infinity(),
                       std::numeric_limits<double>::infinity()},.5);return 8;}
 catch(const std::invalid_argument&){}
 return 0;
}
