#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include "DshotScale.h"

namespace bldc {
struct SharedPowerTrace {
  uint32_t age=0;
  uint16_t minimumMv=0, tripMv=0;
  uint8_t reason=0, lowSamples=0;
};
struct SharedNodeTrace {
  int32_t centreCount=0;
  float centreCps=0,centreVelocity=0,position=0,target=0,left=0,right=0;
  float amps=0,peakA=0,startPeakA=0,tripA=0,limitA=0;
  int16_t pwm[2]{}, targetCentiKmh=0;
  uint16_t mv=0,flags=0;
  uint8_t mode=0,fault=0,faultMotor=0,servoAngle=0,powerFlags=0;
  SharedPowerTrace power{};
};
struct SharedTraceRow {
  uint32_t at=0,radioAge=0,radioPackets=0,remoteBoot=0,sequence=0;
  uint8_t phase=0,pending=0,jog=0,flags=0;
  int8_t rssi=0;
  float cap1=0,cap2=0;
  const char* block="OK";
  const char* event="";
  SharedNodeTrace node[2]{};
};
// Main samples every 20 ms; K2 values retain their actual radio age.
class SharedRunTrace {
 public:
  static constexpr uint32_t SampleMs=20, Capacity=12000, TailMs=1000;
  uint32_t id=0,startedAt=0,lastAt=0,finishedAt=0,total=0,maxGap=0,quietAt=0;
  bool collecting=false,quiet=false,complete=false;
  char reason[100]{};
  void begin(uint32_t now) {
    if(++id==0)++id;
    startedAt=lastAt=now;finishedAt=total=maxGap=quietAt=0;
    collecting=true;quiet=complete=false;reason[0]=0;
  }
  size_t size() const {return total<Capacity?total:Capacity;}
  uint32_t dropped() const {return total-size();}
  const SharedTraceRow& at(size_t i) const {return rows_[(total-size()+i)%Capacity];}
  bool due(uint32_t now) const {return collecting&&(!total||now-lastAt>=SampleMs);}
  void add(const SharedTraceRow& row,bool force=false) {
    if(!collecting||(!force&&!due(row.at)))return;
    if(total&&row.at-lastAt>maxGap)maxGap=row.at-lastAt;
    rows_[total%Capacity]=row;++total;lastAt=row.at;
  }
  void stopReason(const char* why) {
    if(collecting && !reason[0])snprintf(reason,sizeof(reason),"%s",why?why:"");
  }
  void service(uint32_t now,bool active) {
    if(!collecting)return;
    if(active){quiet=false;return;}
    if(!quiet){quiet=true;quietAt=now;return;}
    if(now-quietAt>=TailMs){finishedAt=now;collecting=false;complete=true;}
  }
  static const char* NodeHeader() {
    return "mode,fault,faultMotor,flags,positionM,targetM,derivedLeftAxleM,derivedRightAxleM,centreRelativeTicks,centreCountsPerSecond,actualKmh,profileKmh,dshotEsc1,dshotEsc2,volts,amps,peakA,startPeakA,tripA,limitA,powerFlags,powerReason,powerAgeMs,minMv,tripMv,lowSamples,servoAngle";
  }
  int csvRow(char* out,size_t cap,size_t i) const {
    if(i>=size())return -1;
    const auto& r=at(i);
    int n=snprintf(out,cap,"%lu,%lu,%lu,%lu,%lu,%lu,%u,%u,%u,%u,%d,%.3f,%.3f,%s,%s",
      (unsigned long)(r.at-startedAt),(unsigned long)r.at,(unsigned long)r.radioAge,
      (unsigned long)r.radioPackets,(unsigned long)r.remoteBoot,(unsigned long)r.sequence,
      unsigned(r.phase),unsigned(r.pending),unsigned(r.jog),unsigned(r.flags),int(r.rssi),
      double(r.cap1*3.6f),double(r.cap2*3.6f),r.block,r.event);
    if(n<0||size_t(n)>=cap)return -1;
    for(const auto& s:r.node) {
      const int k=snprintf(out+n,cap-n,",%u,%u,%u,%u,%.4f,%.4f,%.4f,%.4f,%ld,%.2f,%.3f,%.3f,%u,%u,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%u,%u,%lu,%u,%u,%u,%u",
        unsigned(s.mode),unsigned(s.fault),unsigned(s.faultMotor),unsigned(s.flags),
        double(s.position),double(s.target),double(s.left),double(s.right),
        (long)s.centreCount,double(s.centreCps),double(s.centreVelocity*3.6f),double(s.targetCentiKmh/100.f),
        unsigned(bldcDshotValue(unsigned(abs(s.pwm[0])))),unsigned(bldcDshotValue(unsigned(abs(s.pwm[1])))),
        double(s.mv/1000.f),double(s.amps),double(s.peakA),
        double(s.startPeakA),double(s.tripA),double(s.limitA),unsigned(s.powerFlags),
        unsigned(s.power.reason),(unsigned long)s.power.age,unsigned(s.power.minimumMv),
        unsigned(s.power.tripMv),unsigned(s.power.lowSamples),unsigned(s.servoAngle));
      if(k<0||size_t(k)>=cap-size_t(n))return -1;
      n+=k;
    }
    const int k=snprintf(out+n,cap-n,",%.4f,%.4f\n",double(r.node[1].left-r.node[0].right),
        double(r.node[1].position-r.node[0].position));
    if(k<0||size_t(k)>=cap-size_t(n))return -1;
    return n+k;
  }
 private:
  SharedTraceRow rows_[Capacity];
};
}
