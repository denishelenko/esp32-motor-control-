#include "../src/RuntimeSharedGeometry.h"
#include <cassert>
#include <cmath>
int main() {
  using namespace bk370;
  const RuntimeSharedGeometry g{16.f,.283161f};
  assert(g.valid());
  assert(std::fabs(g.inner()-.4415805f)<.00001f);
  assert(std::fabs(g.outer()-7.3584195f)<.00001f);
  assert(g.contains(-1,-1) && !g.contains(-1,1));
  assert(g.contains(1,1) && !g.contains(1,0));
  float x=g.inner()-.0002f;
  assert(normalizeSharedTarget(g,1,x)&&x==g.inner());
  x=-g.outer()-.0002f;
  assert(normalizeSharedTarget(g,-1,x)&&x==-g.outer());
  x=0;assert(!normalizeSharedTarget(g,1,x));
  x=-2;assert(!normalizeSharedTarget(g,1,x));
  x=NAN;assert(!normalizeSharedTarget(g,1,x));
  const float h=g.wheelbase*.5f;
  assert(!sharedJogRoom(g,1,-1,g.inner()-h,g.inner()+h,.015f));
  assert(sharedJogRoom(g,1,1,g.inner()-h,g.inner()+h,.015f));
  assert(!sharedJogRoom(g,-1,1,-g.inner()-h,-g.inner()+h,.015f));
  assert(sharedJogRoom(g,-1,-1,-g.inner()-h,-g.inner()+h,.015f));
  assert(!allowedSharedPreset(20) && allowedSharedPreset(75) && allowedSharedPreset(15));
  assert(sharedOdometryGapOk(1,0,0));
  assert(!sharedOdometryGapOk(.29f,0,0));
  assert(!sharedOdometryGapOk(1,2,2));
  assert(!sharedOdometryGapOk(NAN,0,0));
  assert(!(RuntimeSharedGeometry{2,.283161f}).valid());
}
