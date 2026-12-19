#pragma once
#include <stdint.h>
namespace bldc {
// Internal control uses 0..1023; nonzero commands use DShot 80..1000.
constexpr uint16_t bldcDshotValue(unsigned duty) {
  return duty==0?0:duty<=10?80:duty>=1023?1000:
    uint16_t(80+((duty-10)*920+506)/1013);
}
constexpr uint16_t bldcScaledDshot(unsigned duty,uint16_t cap) {
  return duty==0?0:duty<=10?80:duty>=1023?cap:
    uint16_t(80+((duty-10)*(unsigned(cap)-80)+506)/1013);
}
static_assert(bldcScaledDshot(0,2047)==0 && bldcScaledDshot(1023,2047)==2047);
constexpr unsigned bldcDutyCeiling(unsigned percent) {
  return percent>=100?1023:percent*1023/100;
}
// Largest internal duty not exceeding a raw DShot ceiling.
constexpr unsigned bldcDutyForDshotCap(uint16_t cap) {
  if(cap<80)return 0;
  if(cap>=1000)return 1023;
  // Invert the rounded raw value without scanning the full range in the ESC task.
  return 10+((unsigned(cap)-79)*1013-507)/920;
}
constexpr bool bldcDshotInverseValid() {
  for(unsigned raw=0;raw<=1000;++raw) {
    const unsigned duty=bldcDutyForDshotCap(raw);
    if(bldcDshotValue(duty)>raw || (duty<1023&&bldcDshotValue(duty+1)<=raw))return false;
  }
  return true;
}
static_assert(bldcDshotInverseValid());
constexpr uint32_t DshotCommandTimeoutMs=120;
constexpr bool dshotTaskLate(uint32_t now,uint32_t lastFrame) {
  return int32_t(now-lastFrame)>int32_t(DshotCommandTimeoutMs);
}
constexpr bool dshotOutputPermitted(bool enabled,bool armed,bool failed,bool shutdown,uint8_t limits,bool trackStop) {
  return enabled&&armed&&!failed&&!shutdown&&!limits&&!trackStop;
}
// Local calibration: raw DShot, not a velocity setpoint.
constexpr uint16_t LocalJogStartRaw=100, LocalJogMaxRaw=150;
constexpr uint32_t LocalJogHoldMs=1000, LocalJogRiseMs=1000;
constexpr uint16_t localJogRaw(uint32_t poweredMs) {
  if(poweredMs<=LocalJogHoldMs)return LocalJogStartRaw;
  const uint32_t t=poweredMs-LocalJogHoldMs;
  if(t>=LocalJogRiseMs)return LocalJogMaxRaw;
  return LocalJogStartRaw+(LocalJogMaxRaw-LocalJogStartRaw)*t/LocalJogRiseMs;
}
constexpr uint32_t ManualJogRampMs=1000;
constexpr uint16_t ManualJogStartRaw=120, ManualJogHighRaw=250;
constexpr unsigned ManualJogStartDuty=bldcDutyForDshotCap(ManualJogStartRaw);
constexpr unsigned ManualJogHighDuty=bldcDutyForDshotCap(ManualJogHighRaw);
// Fractional step schedule: 7/8 ms, exactly 1000 ms nominal.
constexpr uint32_t manualJogStepDelay(uint16_t raw) {
  constexpr uint32_t steps=ManualJogHighRaw-ManualJogStartRaw;
  if(raw<ManualJogStartRaw || raw>=ManualJogHighRaw)return 8;
  const uint32_t k=raw-ManualJogStartRaw;
  return ((k+1)*ManualJogRampMs+steps-1)/steps -
         (k*ManualJogRampMs+steps-1)/steps;
}
static_assert(manualJogStepDelay(120)==8 && manualJogStepDelay(121)==8 &&
              manualJogStepDelay(122)==8 && manualJogStepDelay(123)==7);
// Continuous ramp from the first applied output.
constexpr unsigned manualJogDuty(uint32_t elapsedMs) {
  const uint32_t t=elapsedMs<ManualJogRampMs?elapsedMs:ManualJogRampMs;
  return ManualJogStartDuty+(ManualJogHighDuty-ManualJogStartDuty)*t/ManualJogRampMs;
}
static_assert(bldcDshotValue(manualJogDuty(0))==120 &&
              bldcDshotValue(manualJogDuty(ManualJogRampMs))==250 &&
              manualJogDuty(499)<=manualJogDuty(500));
constexpr bool bldcDshotScaleValid() {
  for(unsigned i=1;i<=1023;++i)
    if(bldcDshotValue(i)<80||bldcDshotValue(i)>1000||
       bldcDshotValue(i)<bldcDshotValue(i-1))return false;
  return true;
}
static_assert(bldcDshotValue(0)==0 && bldcDshotValue(bldcDutyCeiling(1))==80 &&
              bldcDshotValue(bldcDutyCeiling(100))==1000 && bldcDshotScaleValid());
}
