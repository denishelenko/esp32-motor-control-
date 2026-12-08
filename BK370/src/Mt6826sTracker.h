#pragma once
#include <stdint.h>

namespace bk370 {
struct Mt6826sTracker {
  static constexpr int32_t CountsPerTurn=32768;
  static constexpr uint32_t MaxGapMs=50;
  int64_t ticks=0;
  uint32_t epoch=0,lastAt=0,samples=0,gaps=0;
  uint16_t raw=0;
  int16_t delta=0;
  bool valid=false;
  void invalidate() {
    if(valid){++epoch;++gaps;ticks=0;}
    valid=false;delta=0;
  }
  void observe(uint16_t angle,uint32_t now,bool ok) {
    if(!ok||angle>=CountsPerTurn){invalidate();return;}
    int32_t d=int32_t(angle)-int32_t(raw);
    if(d>16384)d-=32768;
    if(d< -16384)d+=32768;
    if(valid&&(now-lastAt>MaxGapMs||d==16384||d==-16384))invalidate();
    if(valid){delta=int16_t(d);ticks+=d;}
    else {delta=0;ticks=0;}
    raw=angle;lastAt=now;valid=true;++samples;
  }
};
}
