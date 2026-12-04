#include "../src/SharedPairSequence.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main(){
 for(float l:{15.f,16.f,20.f}){
  PairGeometry g{l,.283161f}; assert(g.valid());
  assert(std::fabs(g.leftStart()-g.leadTarget()-1)<1e-5);
  assert(g.startGap()-g.wheelbase>pairMinAxleGap());
  PairObservation o[2]={{-g.inner(),true,false,false,true},{g.inner(),true,false,false,true}};
  assert(std::fabs(g.alignPosition()-.5215805f)<1e-5);
  assert(pairGapSafe(2*(g.alignPosition()-PairSettleM)-g.wheelbase,0,0));
  assert(pairStep(PairPhase::AlignRight,g).target[1]==g.alignPosition());
  assert(pairStep(PairPhase::AlignLeft,g).target[0]==-g.alignPosition());
  auto p=PairPhase::Arm;unsigned phases=0;
  while(pairActive(p)){
    auto s=pairStep(p,g);
    for(int i=0;i<2;++i){switch(s.action[i]){
      case PairAction::Move:o[i].x=s.target[i];break;
      case PairAction::Arm:o[i].corridor=true;break;
      case PairAction::Disarm:o[i].corridor=false;break;
      case PairAction::Open:o[i].servoOpen=true;o[i].servoClosed=false;break;
      case PairAction::Close:o[i].servoOpen=false;o[i].servoClosed=true;break;
      default:break;
    }}
    assert(o[0].x<o[1].x);
    assert(pairGapSafe(o[1].x-o[0].x-g.wheelbase,0,0));
    o[0].quiet=false;assert(!pairStepComplete(s,o));o[0].quiet=true;assert(pairStepComplete(s,o));
    p=s.next;assert(++phases<30);
  }
  assert(p==PairPhase::Done);assert(phases==9);
  assert(std::fabs(o[0].x+g.rightStart())<1e-5&&std::fabs(o[1].x-g.rightStart())<1e-5);
  assert(!o[0].corridor&&!o[1].corridor);
  assert(!pairFollowerStart(5,4.1f,2.1f));
  assert(pairFollowerStart(5,4,2.1f));
  assert(!pairFollowerStart(5,4,1.8f));
  p=PairPhase::RestoreArm;phases=0;
  while(pairActive(p)){
    auto s=pairStep(p,g);
    for(int i=0;i<2;++i){if(s.action[i]==PairAction::Move)o[i].x=s.target[i];if(s.action[i]==PairAction::Arm)o[i].corridor=true;if(s.action[i]==PairAction::Disarm)o[i].corridor=false;}
    assert(pairGapSafe(o[1].x-o[0].x-g.wheelbase,0,0));assert(pairStepComplete(s,o));p=s.next;assert(++phases<10);
  }
  assert(p==PairPhase::Idle&&!o[0].corridor&&!o[1].corridor);
 }
 assert(!pairGapSafe(.3f,0,0));assert(!pairGapSafe(1.f,.7f,-.7f));assert(!pairGapSafe(NAN,0,0));
 assert(pairGapSafe(1.7f,0,-.5f));assert(pairFollowCap(0,3)<pairFollowCap(1,3));assert(pairFollowCap(1,1.5f)<pairFollowCap(0,1.5f));
 assert(!(PairGeometry{4,.283161f}).valid());
 const PairGeometry g{16,.283161f};PairObservation arm[2]={{-1,true,true,false,false},{1,true,true,false,true}};
 assert(!pairStepComplete(pairStep(PairPhase::Arm,g),arm));
 std::cout<<"Pair sequence: 3 lengths, restoration and safety checks passed\n";
}
