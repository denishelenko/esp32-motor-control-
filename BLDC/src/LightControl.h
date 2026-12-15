#pragma once
#include <stdint.h>

namespace bldc {
// Low two bits: preference. High bits: mute, protection and pair override.
constexpr uint8_t LightModeMask=3, LightMuted=128, LightSuppressed=64, LightAuto=32, LightServoAuto=16, LightServoCycle=8;
constexpr uint8_t LightRed=1, LightGreen=2, LightStrobe=3, DefaultLight=LightGreen;
constexpr bool validLight(uint8_t v) {
  return (v&LightModeMask)!=0 && (v&~(LightModeMask|LightMuted|LightServoAuto|LightServoCycle))==0;
}
constexpr uint8_t lightPreference(uint8_t v) {return v&(LightModeMask|LightMuted|LightServoAuto|LightServoCycle);}
constexpr uint8_t selectLight(uint8_t old,uint8_t mode) {return (old&(LightMuted|LightServoAuto|LightServoCycle))|mode;}
// Manual selection restores light and takes priority over servo strobe.
constexpr uint8_t selectManualLight(uint8_t old,uint8_t mode) {return (old&LightServoCycle)|mode;}
constexpr uint8_t muteLight(uint8_t old,bool mute) {return (old&(LightModeMask|LightServoAuto|LightServoCycle))|(mute?LightMuted:0);}
constexpr bool newerLightRevision(uint32_t next,uint32_t old) {return next!=0&&int32_t(next-old)>0;}
constexpr bool validServoAngles(int close,int open) {return close>=0&&close<open&&open<=180;}
struct LightOutputs {bool red,green,strobe;};
constexpr LightOutputs lightOutputs(uint8_t state,bool blocked,bool pairAuto,uint32_t elapsed) {
  const bool on=validLight(state)&&!(state&LightMuted)&&!blocked;
  const uint8_t mode=pairAuto?LightStrobe:state&LightModeMask;
  return {on&&mode==LightRed,on&&mode==LightGreen,
    on&&mode==LightStrobe&&((elapsed/125U)%2U==0)};
}
}
