#include "../src/LightControl.h"
#include <cassert>
#include <initializer_list>
using namespace bk370;
int main(){
  for(uint8_t mode:{LightRed,LightGreen,LightStrobe}) {
    for(uint32_t t=0;t<1000;t++)for(bool pair:{false,true}) {
      auto x=lightOutputs(mode,false,pair,t);
      assert(int(x.red)+int(x.green)+int(x.strobe)<=1);
      assert(x.red==(!pair&&mode==LightRed));assert(x.green==(!pair&&mode==LightGreen));
      assert(x.strobe==((pair||mode==LightStrobe)&&t/125%2==0));
      for(auto off:{lightOutputs(mode,true,pair,t),lightOutputs(muteLight(mode,true),false,pair,t)})
        assert(!off.red&&!off.green&&!off.strobe);
    }
    assert(lightPreference(muteLight(mode,true)|LightSuppressed|LightAuto)==muteLight(mode,true));
    assert(selectLight(muteLight(mode,true),LightRed)==(LightRed|LightMuted));
    assert(muteLight(muteLight(mode,true),false)==mode);
  }
  assert(!validLight(0));assert(!validLight(255));assert(!validLight(LightGreen|LightSuppressed));
  assert(newerLightRevision(1,0));assert(!newerLightRevision(1,1));assert(!newerLightRevision(1,2));
  assert(validServoAngles(0,35));assert(validServoAngles(15,75));assert(validServoAngles(20,135));
  assert(!validServoAngles(-1,90));assert(!validServoAngles(0,181));assert(!validServoAngles(90,90));
}
