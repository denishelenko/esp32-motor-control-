#pragma once
#include <stdint.h>

namespace bldc {
constexpr uint8_t LightModeMask=7, LightMuted=128, LightSuppressed=64, LightAuto=32, LightServoAuto=16, LightServoCycle=8;
constexpr uint8_t LightRed=1, LightGreen=2, LightStrobe=4, DefaultLight=LightGreen;
constexpr uint8_t LightPreferenceMask=LightModeMask|LightMuted|LightServoAuto|LightServoCycle;

// Keep the existing radio value 3 for strobe alone.
constexpr uint8_t encodeLightMask(uint8_t mask) {return mask==3?4:mask==4?3:mask;}
constexpr uint8_t lightMask(uint8_t state) {return encodeLightMask(state&LightModeMask);}
constexpr bool validLight(uint8_t v) {return (v&~LightPreferenceMask)==0;}
constexpr uint8_t lightPreference(uint8_t v) {return v&LightPreferenceMask;}
constexpr uint8_t toggleLight(uint8_t old,uint8_t output) {
  const uint8_t keep=output==LightStrobe?LightServoCycle:LightServoAuto|LightServoCycle;
  const uint8_t mask=(old&LightMuted)?0:lightMask(old);
  uint8_t next=mask^output;
  if(output==LightRed && (mask&LightRed))next=LightGreen;
  else if(output==LightGreen && (next&LightGreen))next=LightGreen;
  return (old&keep)|encodeLightMask(next);
}
constexpr bool newerLightRevision(uint32_t next,uint32_t old) {return next!=0&&int32_t(next-old)>0;}
constexpr bool validServoAngles(int close,int open) {return close>=0&&close<open&&open<=180;}
struct LightOutputs {bool red,green,strobe;};
constexpr LightOutputs lightOutputs(uint8_t state,bool blocked,bool pairAuto,uint32_t elapsed) {
  const bool on=validLight(state)&&!(state&LightMuted)&&!blocked;
  const uint8_t mask=lightMask(state)|(pairAuto?LightStrobe:0);
  const bool red=(mask&(LightRed|LightStrobe))!=0;
  return {on&&red,on&&!red,
    on&&(mask&LightStrobe)&&((elapsed/125U)%2U==0)};
}
}
