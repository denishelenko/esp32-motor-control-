#pragma once
#include <stdint.h>
#include <algorithm>
namespace bk370 {
constexpr uint32_t CalibrationMaxRunMs=120000, CalibrationReportIntervalMs=500;
struct CalibrationSample {
  uint32_t ms; bool valid;
  float amps,volts;
  int64_t ticks[2];
  float rpm[2],kmh[2],pwm[2],target[2],trim[2],integral[2];
  float minBatchV=0;
  uint32_t powerAgeMs=0;
  uint8_t powerFlags=0;
  int8_t saturationRef=-1;
};
class CalibrationReport {
 public:
  static constexpr unsigned Capacity=CalibrationMaxRunMs/CalibrationReportIntervalMs+52;
  void reset(){size_=dropped_=valid_=0;sum_=minV_=0;}
  void add(const CalibrationSample &v,bool final=false){
    if(v.valid){sum_+=v.amps;minV_=valid_?std::min(minV_,v.volts):v.volts;++valid_;}
    if(size_<Capacity) samples_[size_++]=v;
    else {++dropped_; if(final)samples_[Capacity-1]=v;}
  }
  unsigned size()const{return size_;} unsigned dropped()const{return dropped_;}
  unsigned validCount()const{return valid_;}
  float meanAmps()const{return valid_?sum_/valid_:0.f;}
  float minVolts()const{return minV_;}
  const CalibrationSample &at(unsigned i)const{return samples_[i];}
 private:
  CalibrationSample samples_[Capacity]{};
  unsigned size_=0,dropped_=0,valid_=0; float sum_=0,minV_=0;
};
}
