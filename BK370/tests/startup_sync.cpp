#include "SyncMetrics.h"
#include "WheelBalance.h"
#include "SpeedController.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace bk370;
// Counterfactual synthetic plant: compare speed-only vs position+speed feedback.
// Safety interlocks intentionally not modelled here; separate tests exercise them.
float repeatedStarts(bool pos){
 float lead=0,maxLead=0;
 for(int run=0;run<50;run++){
  WheelBalance b;float v[2]={},u[2]={},integ[2]={};
  for(int n=0;n<250;n++){
   const float t=n<50?2.f*n/50:n<200?2.f:2.f*(250-n)/50;
   b.updateLinear(v[0],v[1],.02f,.5f,pos?lead:0.f);
   for(int i=0;i<2;i++)u[i]=wheelDuty(t,v[i],.219911f,t/(19.158f/3.6f),1,b.trim(i),.02f,u[i],.02f,integ[i]);
   for(int i=0;i<2;i++)v[i]+=.02f/(i==0?.45f:.3f)*(std::max(0.f,(i==0?5.2f:6.3f)*u[i]-.1f)-v[i]);
   lead+=(v[0]-v[1])*.02f;maxLead=std::max(maxLead,std::fabs(lead));
  }
  for(int n=0;n<50;n++){
   for(int i=0;i<2;i++)v[i]+=.02f/(i==0?.45f:.3f)*(0-v[i]);
   lead+=(v[0]-v[1])*.02f;maxLead=std::max(maxLead,std::fabs(lead));
  }
 }
 std::cout<<"50 synthetic starts; position feedback="<<pos<<"; final="<<lead*100<<" cm; max="<<maxLead*100<<" cm\n";
 return maxLead;
}
int main(){
 SyncMetrics s;
 s.sample(20,0,.2f,-.004f,0,.01f);
 s.sample(40,.2f,.4f,-.008f,0,.02f);
 assert(s.firstMotion[0]==40&&s.firstMotion[1]==20);
 for(unsigned ms=60;ms<=1200;ms+=20)s.sample(ms,1,1,-.005f,0,.01f);
 assert(s.firstSync==260 && s.oneSecondSeen && s.peakStartupLead>=.008f);
 assert(s.peakSignedLead<0 && s.correctionMs==1200);
 s.reset(); assert(s.firstSync==SyncMetrics::Unseen && s.samples==0);
 for(unsigned ms=20;ms<=1000;ms+=20)s.sample(ms,0,0,0,0,0);
 assert(s.firstSync==SyncMetrics::Unseen);
 s.reset();s.sample(20,1,1,0,0,0);s.sample(1000,1,1,0,0,0);
 assert(s.firstSync==SyncMetrics::Unseen);
 WheelBalance b;
 for(int i=0;i<50;++i)b.updateLinear(2,2,.02f,.5f,.05f);
 assert(b.trim(0)>.08f&&b.trim(1)==0);
 for(int i=0;i<50;++i)b.updateLinear(2,2,.02f,.5f,-.05f);
 assert(b.trim(1)>.08f&&b.trim(0)==0);
 // Synthetic plant: fixed 15 km/h command, identical mechanics and initial lead.
 float v[2]={2,2},u[2]={.4f,.4f},integral[2]={};float lead=.10f;
 b.reset();
 for(int n=0;n<1000;++n){
  b.updateLinear(v[0],v[1],.02f,.5f,lead);
  for(int i=0;i<2;++i){u[i]=wheelDuty(15.f/3.6f,v[i],.219911f,15.f/19.158f,1,b.trim(i),.02f,u[i],.02f,integral[i]);v[i]+=.02f/.3f*(5.2f*u[i]-v[i]);}
  lead+=(v[0]-v[1])*.02f;
 }
 assert(std::fabs(lead)<.02f);
 assert(std::fabs(v[0]-15.f/3.6f)<.1f&&std::fabs(v[1]-15.f/3.6f)<.1f);
 const float speedOnly=repeatedStarts(false), withPosition=repeatedStarts(true);
 assert(withPosition<.5f&&withPosition<speedOnly);
 std::cout<<"PASS startup metrics, no stationary false sync, gap reset, signed correction, synthetic 10cm lead -> "<<lead*100<<" cm\n";
}
