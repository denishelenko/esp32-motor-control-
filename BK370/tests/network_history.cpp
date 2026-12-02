#include "../src/NetworkHistory.h"
#include <cassert>
#include <cstdio>
int main(){bk370::NetworkHistory<3> h;assert(h.begin()==0&&h.end()==0);for(unsigned i=0;i<7;i++){bk370::NetworkPoint p{};p.at=i*1000;p.wifiRssi=-60;p.wifiDrops=i;h.push(p);}assert(h.begin()==4&&h.end()==7);assert(h.at(4).at==4000&&h.at(6).wifiDrops==6);std::printf("PASS ring wrap, timestamps and counters; 600 records: %zu bytes\n",sizeof(bk370::NetworkHistory<600>));}
