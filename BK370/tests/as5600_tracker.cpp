#include "As5600Tracker.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main(){
 As5600Tracker t;t.observe(4090,10,true);t.observe(4,20,true);assert(t.ticks==10);
 t.observe(4090,30,true);assert(t.ticks==0&&t.delta==-10);
 for(int i=1;i<=16;i++)t.observe(uint16_t((4090+i*256)%4096),30+i*10,true);
 assert(t.ticks==4096);
 for(int i=1;i<=32;i++)t.observe(uint16_t((4090-i*256+8192)%4096),190+i*10,true);
 assert(t.ticks==-4096);
 t.observe(0,520,false);assert(!t.valid&&t.epoch==1);
 t.observe(100,530,true);assert(t.valid&&t.ticks==0);
 t.observe(200,600,true);assert(t.epoch==2&&t.ticks==0);
 t.observe(2248,610,true);assert(t.epoch==3&&t.ticks==0);
 t.observe(4096,620,true);assert(!t.valid&&t.epoch==4);
 As5600Tracker w;w.observe(10,UINT32_MAX-5,true);w.observe(20,4,true);assert(w.valid&&w.ticks==10);
 std::cout<<"PASS AS5600 forward/reverse wrap, turns, invalid data, gaps, ambiguous half-turn, timer wrap\n";
}
