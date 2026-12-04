#include "SpeedController.h"
#include "WheelBalance.h"
#include <array>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <cmath>
#include <algorithm>
using namespace bk370;
constexpr double C=.21991148575, T=409.2, K=C/T;
struct Result {double first[2]{-1,-1},startPeak=0,peak=0,final=0,steadySpeedGap=0,steadyV[2]{},duty[2]{},endV[2]{},firstTrim=-1; long long ticks=0;};
// Independent first-order wheels; no physical rope, no electrical model.
Result simulate(double requested,int period,int mode, bool asym, double deadband, int control, bool swapped, std::ostream* csv=nullptr){
  WheelBalance b; b.reset();
  double x[2]{},v[2]{},measured[2]{},duty[2]{},target[2]{},oldTicks[2]{};
  float integ[2]{}; Result r; int prevSample=0;
  const double maxSpeed[2]={ (swapped?22.44:22.15)/3.6,(swapped?22.15:22.44)/3.6};
  const double tau[2]={asym?.27:.12,asym?.13:.12};
  const double dead[2]={asym?.065:0,asym?.045:0};

  double sum[2]{},sumDuty[2]{}; int ns=0; double g=0;
  for(int n=0;n<=32000;++n){
    const double t=n*.001;
    // Generic 1 m/s² ramp and 0.7 m/s² ramp down, not the main path planner.
    const double goal=std::max(0.,std::min({requested/3.6,.15+t,(30.-t)*.7}));
    long long ticks[2]={llround(x[0]/K),llround(x[1]/K)};
    g=(ticks[0]-ticks[1])*K;
    for(int i=0;i<2;++i)if(r.first[i]<0&&ticks[i]>0)r.first[i]=t;
    r.peak=std::max(r.peak,std::abs(g)); if(t<=2)r.startPeak=std::max(r.startPeak,std::abs(g));
    float sample=0;
    if(n-prevSample>=period){
      sample=(n-prevSample)*.001f; prevSample=n;
      for(int i=0;i<2;++i){measured[i]=(ticks[i]-oldTicks[i])*K/sample;oldTicks[i]=ticks[i];}
      if(mode){b.updateLinear(measured[0],measured[1],sample,.5f,g,deadband);if(mode==2)b.updateSaturation(measured[0],measured[1],duty[0],duty[1],1,1,sample);}
      if(r.firstTrim<0&&(b.trim(0)>0||b.trim(1)>0))r.firstTrim=t;
    }
    if(n%control==0){
      // Main loop samples at 50ms and writes at 10ms; calibration both 20ms.
      for(int i=0;i<2;++i){
        float q=b.reachableTarget(i,goal);float trim=b.controlTrim(i);
        target[i]=balancedTargetMps(q,trim);
        duty[i]=wheelDuty(q,measured[i],C,q/(19.158f/3.6f),1,trim,sample,duty[i],control*.001f,integ[i]);
      }
    }
    if(n>=12000&&n<18000){for(int i=0;i<2;++i){sum[i]+=v[i];sumDuty[i]+=duty[i];}ns++;}
    if(csv&&n%100==0)*csv<<t<<','<<goal*3.6<<','<<v[0]*3.6<<','<<v[1]*3.6<<','<<duty[0]*100<<','<<duty[1]*100<<','<<g*100<<','<<target[0]*3.6<<','<<target[1]*3.6<<'\n';
    for(int i=0;i<2;++i){double effective=std::max(0.,(duty[i]-dead[i])/(1-dead[i]));v[i]+=.001/tau[i]*(maxSpeed[i]*effective-v[i]);x[i]+=v[i]*.001;}
  }
  r.final=g;r.ticks=llround(g/K);for(int i=0;i<2;++i){r.steadyV[i]=sum[i]/ns*3.6;r.duty[i]=sumDuty[i]/ns*100;r.endV[i]=v[i]*3.6;}r.steadySpeedGap=std::abs(r.steadyV[0]-r.steadyV[1]);return r;
}
int main(int argc,char**argv){
 std::cout<<std::fixed<<std::setprecision(3)<<"period,control,deadband_mm,kmh,swapped,first1_ms,first2_ms,firstTrim_ms,startPeak_cm,peak_cm,final_cm,final_ticks,v1,v2,duty1,duty2,steadyGap_kmh\n";
 for(int period:{20,50}) for(double speed:{1.,2.,5.,7.5,10.,15.,20.,25.}) for(double deadband:{.005,.002,.001}) for(bool swapped:{false,true}) {
 const int control=10;
 auto r=simulate(speed,period,2,true,deadband,control,swapped);
 std::cout<<period<<','<<control<<','<<deadband*1000<<','<<speed<<','<<swapped<<','<<r.first[0]*1000<<','<<r.first[1]*1000<<','<<r.firstTrim*1000<<','<<r.startPeak*100<<','<<r.peak*100<<','<<r.final*100<<','<<r.ticks<<','<<r.steadyV[0]<<','<<r.steadyV[1]<<','<<r.duty[0]<<','<<r.duty[1]<<','<<r.steadySpeedGap<<'\n';
 }
 if(argc>1){std::ofstream f(argv[1]);f<<"time_s,request_kmh,m1_kmh,m2_kmh,m1_pwm,m2_pwm,gap_cm,target1_kmh,target2_kmh\n";simulate(25,20,2,true,.002,10,false,&f);}
}
