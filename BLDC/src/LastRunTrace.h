#pragma once
#include "DshotScale.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "MotionTypes.h"

namespace bldc {
// Values are sampled, not a reconstruction of missed measurements.
struct DriveTracePoint {
  uint32_t at=0, speedAgeMs=0;
  int64_t raw=0;
  float position=0,target=0,speedKmh=0,pi=0;
  float requestedKmh=0, profileKmh=0, amps=0, peakA=0, tripA=0, currentLimit=0;
  int16_t pwm[2]{};
  uint16_t mv=0, voltageTrip=0, voltageMin=0;
  uint32_t powerAgeMs=0;
  uint8_t mode=0, program=0, phase=0, segmentPhase=0, fault=0, faultMotor=0, powerReason=0, powerFlags=0;
  const char* outputCause="idle";
  int8_t direction=0;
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
  uint32_t brakeAt=0;
  float brakePosition=0,brakeKmh=0;
  bool boundaryBrake=false;
  bool valid=false;
  uint32_t at=0;
  float position=0,target=0,remaining=0,speedKmh=0;
  int64_t ticks=0;
  uint8_t fault=0,motor=0;
};
// One accepted motion command; programs retain their individual segments.
class LastRunTrace {
 public:
  static constexpr uint32_t SampleMs=20, StartupMs=2000, BodyMs=500, SettleTimeoutMs=2000;
  static constexpr size_t StartupCapacity=101, BodyCapacity=120, TailCapacity=101;
  uint32_t id=0, startedAt=0, stoppedAt=0, finishedAt=0, samples=0, maxSampleGapMs=0;
  bool collecting=false, stopping=false, complete=false, settled=false;
  Command command{};
  float trackLength=0,startPosition=0,minVoltage=0,peakCurrent=0;
  int64_t startRaw=0;
  uint32_t firstTickMs=UINT32_MAX,lastAt=0;
  uint8_t finalFault=0, finalFaultMotor=0;
  char reason[120]{};
  DriveTracePoint beforeStop{}, afterStop{};
  EndpointReport endpoint{};
  bool haveBeforeStop=false, haveAfterStop=false;

  void begin(uint32_t now,const Command &cmd,const DriveTracePoint &p,float length) {
    if(++id==0)++id;
    startedAt=lastAt=lastBodyAt_=now; stoppedAt=finishedAt=0;
    samples=maxSampleGapMs=0; collecting=true; stopping=complete=settled=false;
    command=cmd; trackLength=length; startPosition=p.position;
    minVoltage=peakCurrent=0;
    startRaw=p.raw;firstTickMs=UINT32_MAX;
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
    if(p.voltageValid && p.mv){const float v=(p.voltageMin?p.voltageMin:p.mv)/1000.f; minVoltage=minVoltage>0?std::min(minVoltage,v):v;}
    if(p.currentValid)peakCurrent=std::max(peakCurrent,std::fabs(p.amps));
    if(p.powerFlags&1)peakCurrent=std::max(peakCurrent,std::fabs(p.peakA));
    peakCurrent=std::max(peakCurrent,std::fabs(p.tripA));
    if(p.raw!=startRaw&&firstTickMs==UINT32_MAX)firstTickMs=age;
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
  static constexpr const char *CsvHeader="section,ms,mode,program,phase,segmentPhase,outputCause,dir,centreRawTicks,positionValid,positionM,targetM,encoderValid,actualKmh,dshotEsc1,dshotEsc2,requestedKmh,profileKmh,pi,voltageValid,V,minBatchV,currentValid,A,peakA,tripA,currentLimitA,powerReason,powerFlags,voltageTripV,powerAgeMs,speedAgeMs,fault,linkOk,servo\n";
  int csvRow(char *buf,size_t capacity,size_t i) const {
    const char *section; const auto &p=row(i,section);
    return snprintf(buf,capacity,"%s,%lu,%u,%u,%u,%u,%s,%d,%lld,%d,%.4f,%.4f,%d,%.3f,%u,%u,%.2f,%.2f,%.5f,%d,%.3f,%.3f,%d,%.3f,%.3f,%.3f,%.3f,%u,%u,%.3f,%lu,%lu,%u,%d,%d\n",
      section,(unsigned long)(p.at-startedAt),unsigned(p.mode),unsigned(p.program),unsigned(p.phase),unsigned(p.segmentPhase),p.outputCause,int(p.direction),
      (long long)p.raw,int(p.positionValid),double(p.position),double(p.target),int(p.encoderValid),
      double(p.speedKmh),unsigned(bldcDshotValue(unsigned(abs(p.pwm[0])))),unsigned(bldcDshotValue(unsigned(abs(p.pwm[1])))),
      double(p.requestedKmh),double(p.profileKmh),double(p.pi),int(p.voltageValid),p.mv/1000.,p.voltageMin/1000.,
      int(p.currentValid),double(p.amps),double(p.peakA),double(p.tripA),double(p.currentLimit),unsigned(p.powerReason),
      unsigned(p.powerFlags),p.voltageTrip/1000.,(unsigned long)p.powerAgeMs,(unsigned long)p.speedAgeMs,unsigned(p.fault),int(p.linkOk),int(p.servo));
  }
 private:
  TraceRing<StartupCapacity> startup_;
  TraceRing<BodyCapacity> body_;
  TraceRing<TailCapacity> tail_;
  uint32_t lastBodyAt_=0;
};
}
