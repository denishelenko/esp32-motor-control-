#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "MotionTypes.h"

namespace bk370 {
// Values are sampled, not a reconstruction of missed measurements.
struct DriveTracePoint {
  uint32_t at=0, speedAgeMs=0;
  int64_t raw[2]{}, relative[2]{};
  float position=0, target=0, wheel[2]{}, speedKmh[2]{}, rpm[2]{}, effectiveKmh[2]{}, trimKmh[2]{}, pi[2]{};
  float requestedKmh=0, profileKmh=0, amps=0, peakA=0, tripA=0, currentLimit=0;
  int16_t pwm[2]{};
  uint16_t mv=0, voltageTrip=0, voltageMin=0;
  uint32_t powerAgeMs=0;
  uint8_t mode=0, program=0, phase=0, fault=0, faultMotor=0, powerReason=0, powerFlags=0;
  int8_t direction=0, saturationRef=-1;
  bool positionValid=false, encoderValid=false, currentValid=false, voltageValid=false, servo=false, linkOk=false;
};

template<size_t N> class TraceRing {
 public:
  void clear(){count_=0; total_=0;}
  void add(const DriveTracePoint &p){rows_[total_%N]=p; ++total_; if(count_<N)++count_;}
  size_t size() const {return count_;}
  uint32_t dropped() const {return total_-count_;}
  const DriveTracePoint &at(size_t index) const{return rows_[(total_-count_+index)%N];}
 private:
  DriveTracePoint rows_[N]{};
  size_t count_=0;
  uint32_t total_=0;
};

struct EndpointReport {
  bool valid=false;
  uint32_t at=0;
  float position=0,target=0,remaining=0,travel[2]{},speed[2]{};
  int64_t ticks[2]{};
  int16_t pwm[2]{};
  uint32_t noProgress[2]{},powered[2]{},strong[2]{};
  float peakSpeedGapKmh=0;
  uint8_t fault=0,motor=0,frontMotor=0,fasterMask=0;
};
// One accepted motion command; programs retain their individual segments.
class LastRunTrace {
 public:
  static constexpr uint32_t SampleMs=20, StartupMs=2000, BodyMs=500, SettleTimeoutMs=2000;
  static constexpr size_t StartupCapacity=101, BodyCapacity=120, TailCapacity=101;
  uint32_t id=0, startedAt=0, stoppedAt=0, finishedAt=0, samples=0, maxSampleGapMs=0;
  bool collecting=false, stopping=false, complete=false, settled=false;
  Command command{};
  float trackLength=0, countsPerM[2]{}, ticksPerTurn[2]{}, referenceCps[2]{};
  float startPosition=0, startRelativeGapM=0, peakGapM=0, peakSpeedGapKmh=0, minVoltage=0, peakCurrent=0;
  float peakRpm[2]{}, peakPwm[2]{};
  int64_t startRaw[2]{};
  uint32_t firstTickMs[2]{UINT32_MAX,UINT32_MAX}, saturatedMs[2]{}, lastAt=0;
  int16_t firstTickPwm[2]{};
  uint8_t finalFault=0, finalFaultMotor=0;
  char reason[120]{};
  DriveTracePoint beforeStop{}, afterStop{};
  EndpointReport endpoint{};
  bool haveBeforeStop=false, haveAfterStop=false;

  void begin(uint32_t now,const Command &cmd,const DriveTracePoint &p,float length,
             const float *cpm,const float *cpt,const float *refCps) {
    if(++id==0)++id;
    startedAt=lastAt=lastBodyAt_=now; stoppedAt=finishedAt=0;
    samples=maxSampleGapMs=0; collecting=true; stopping=complete=settled=false;
    command=cmd; trackLength=length; startPosition=p.position;
    startRelativeGapM=peakGapM=peakSpeedGapKmh=minVoltage=peakCurrent=0;
    for(unsigned i=0;i<2;++i){countsPerM[i]=cpm[i]; ticksPerTurn[i]=cpt[i]; referenceCps[i]=refCps[i];
      startRaw[i]=p.raw[i]; firstTickMs[i]=UINT32_MAX; firstTickPwm[i]=0; saturatedMs[i]=0; peakRpm[i]=peakPwm[i]=0;}
    if(cpm[0]>0 && cpm[1]>0)startRelativeGapM=float(p.relative[0])/cpm[0]-float(p.relative[1])/cpm[1];
    finalFault=finalFaultMotor=0; reason[0]=0; haveBeforeStop=haveAfterStop=false;
    endpoint=EndpointReport{};
    startup_.clear(); body_.clear(); tail_.clear();
    sample(p,true);
  }
  bool due(uint32_t now) const {return collecting && (!samples || now-lastAt>=SampleMs);}
  void sample(const DriveTracePoint &p,bool force=false) {
    if(!collecting || (!force && !due(p.at))) return;
    const uint32_t age=p.at-startedAt;
    const uint32_t dt=samples ? p.at-lastAt : 0;
    ++samples; lastAt=p.at; maxSampleGapMs=std::max(maxSampleGapMs,dt);
    if(countsPerM[0]>0 && countsPerM[1]>0){
      const float gap=float(p.raw[0]-startRaw[0])/countsPerM[0]-float(p.raw[1]-startRaw[1])/countsPerM[1];
      peakGapM=std::max(peakGapM,std::fabs(gap));
    }
    peakSpeedGapKmh=std::max(peakSpeedGapKmh,std::fabs(p.speedKmh[0]-p.speedKmh[1]));
    if(p.voltageValid && p.mv){const float v=(p.voltageMin?p.voltageMin:p.mv)/1000.f; minVoltage=minVoltage>0?std::min(minVoltage,v):v;}
    if(p.currentValid)peakCurrent=std::max(peakCurrent,std::fabs(p.amps));
    if(p.powerFlags&1)peakCurrent=std::max(peakCurrent,std::fabs(p.peakA));
    peakCurrent=std::max(peakCurrent,std::fabs(p.tripA));
    for(unsigned i=0;i<2;++i){
      peakRpm[i]=std::max(peakRpm[i],std::fabs(p.rpm[i]));
      peakPwm[i]=std::max(peakPwm[i],std::fabs(float(p.pwm[i]))*100.f/1023.f);
      if(p.raw[i]!=startRaw[i] && firstTickMs[i]==UINT32_MAX){firstTickMs[i]=age;firstTickPwm[i]=p.pwm[i];}
      if(std::abs(p.pwm[i])>=1013 && dt<=100) saturatedMs[i]+=dt;
    }
    if(age<=StartupMs)startup_.add(p);
    else if(p.at-lastBodyAt_>=BodyMs){body_.add(p);lastBodyAt_=p.at;}
    tail_.add(p);
    if(p.fault){finalFault=p.fault;finalFaultMotor=p.faultMotor;}
  }
  void markStop(const DriveTracePoint &pre,const DriveTracePoint &post,const char *why){
    if(!collecting || stopping)return;
    beforeStop=pre; haveBeforeStop=true; afterStop=post; haveAfterStop=true;
    stoppedAt=post.at; stopping=true;
    snprintf(reason,sizeof(reason),"%s",why?why:"");
    sample(post,true);
  }
  void finish(const DriveTracePoint &p,bool quiet){
    if(!collecting)return;
    sample(p,true); finishedAt=p.at; settled=quiet; collecting=false; complete=true;
  }
  uint32_t duration() const{return complete?finishedAt-startedAt:lastAt-startedAt;}
  size_t rowCount() const {return startup_.size()+body_.size()+tail_.size()+unsigned(haveBeforeStop)+unsigned(haveAfterStop);}
  uint32_t droppedBody() const{return body_.dropped();}
  uint32_t droppedStartup() const{return startup_.dropped();}
  const DriveTracePoint &row(size_t i,const char *&section) const {
    if(i<startup_.size()){section="startup";return startup_.at(i);} i-=startup_.size();
    if(i<body_.size()){section="body";return body_.at(i);} i-=body_.size();
    if(i<tail_.size()){section="tail";return tail_.at(i);}i-=tail_.size();
    if(haveBeforeStop && i==0){section="pre_stop";return beforeStop;}
    section="post_stop";return afterStop;
  }
  static constexpr const char *CsvHeader="section,ms,mode,program,phase,dir,rawM1,rawM2,refTicksM1,refTicksM2,positionValid,positionM,targetM,wheelLeftM,wheelRightM,encoderValid,kmhM1,kmhM2,rpmM1,rpmM2,pwmM1,pwmM2,requestedKmh,profileKmh,effectiveKmhM1,effectiveKmhM2,trimKmhM1,trimKmhM2,piM1,piM2,saturationRef,voltageValid,V,minBatchV,currentValid,A,peakA,tripA,currentLimitA,powerReason,powerFlags,voltageTripV,powerAgeMs,speedAgeMs,fault,faultMotor,linkOk,servo\n";
  int csvRow(char *buf,size_t capacity,size_t i) const {
    const char *section; const auto &p=row(i,section);
    return snprintf(buf,capacity,"%s,%lu,%u,%u,%u,%d,%lld,%lld,%lld,%lld,%d,%.4f,%.4f,%.4f,%.4f,%d,%.3f,%.3f,%.1f,%.1f,%.2f,%.2f,%.2f,%.2f,%.3f,%.3f,%.3f,%.3f,%.5f,%.5f,%d,%d,%.3f,%.3f,%d,%.3f,%.3f,%.3f,%.3f,%u,%u,%.3f,%lu,%lu,%u,%u,%d,%d\n",
      section,(unsigned long)(p.at-startedAt),unsigned(p.mode),unsigned(p.program),unsigned(p.phase),int(p.direction),
      (long long)p.raw[0],(long long)p.raw[1],(long long)p.relative[0],(long long)p.relative[1],int(p.positionValid),double(p.position),double(p.target),double(p.wheel[0]),double(p.wheel[1]),int(p.encoderValid),
      double(p.speedKmh[0]),double(p.speedKmh[1]),double(p.rpm[0]),double(p.rpm[1]),double(p.pwm[0])*100/1023,double(p.pwm[1])*100/1023,
      double(p.requestedKmh),double(p.profileKmh),double(p.effectiveKmh[0]),double(p.effectiveKmh[1]),double(p.trimKmh[0]),double(p.trimKmh[1]),double(p.pi[0]),double(p.pi[1]),int(p.saturationRef),int(p.voltageValid),p.mv/1000.,p.voltageMin/1000.,int(p.currentValid),double(p.amps),double(p.peakA),double(p.tripA),double(p.currentLimit),unsigned(p.powerReason),unsigned(p.powerFlags),p.voltageTrip/1000.,(unsigned long)p.powerAgeMs,(unsigned long)p.speedAgeMs,unsigned(p.fault),unsigned(p.faultMotor),int(p.linkOk),int(p.servo));
  }
 private:
  TraceRing<StartupCapacity> startup_;
  TraceRing<BodyCapacity> body_;
  TraceRing<TailCapacity> tail_;
  uint32_t lastBodyAt_=0;
};
}
