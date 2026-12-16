#pragma once
#include <Wire.h>
#include <atomic>
#include <algorithm>
#include "Hardware.h"
#include "InaFreshness.h"
#include "CurrentTripWindow.h"

namespace bldc {
enum class InaFailure : uint8_t { None, OverCurrent, LowVoltage, BusInvalid, CurrentInvalid, Stale, Locked };
inline const char *inaFailureName(InaFailure reason) {
  switch(reason) {
    case InaFailure::OverCurrent: return "overcurrent";
    case InaFailure::LowVoltage: return "low_voltage";
    case InaFailure::BusInvalid: return "bus_invalid";
    case InaFailure::CurrentInvalid: return "current_invalid";
    case InaFailure::Stale: return "stale";
    case InaFailure::Locked: return "locked";
    default: return "none";
  }
}
enum InaPeakFlags : uint8_t { InaInterval = 1, InaClipped = 2, InaStartup = 4, InaStartupClipped = 8, InaBatteryFeed = 16, InaBatteryLow = 32, InaBatteryCritical = 64 };
inline float batteryChargePercent(uint16_t mv) {
  return constrain(100.0f * (int(mv) - EmptyMv) / (FullMv - EmptyMv), 0.0f, 100.0f);
}
struct InaPeaks {
  float interval = 0, startup = 0;
  uint16_t sequence = 0;
  uint8_t flags = 0;
};

class BatteryMonitor {
 public:
  uint16_t cutoffMv() const { return CutoffMv; }
  uint16_t recoveryMv() const { return RecoveryMv; }
  bool batteryLow() const { return batteryLow_; }
  bool batteryCritical() const { return voltageLocked_; }
  bool batteryShutdown() const { return shutdownRequested_; }
  void reduceSampling() { reducedSampling_.store(true, std::memory_order_release); }
  uint16_t millivolts = 0;
  bool valid = false, locked = false, currentValid = false, overCurrent = false;
  float amps = 0, tripAmps = 0;
  InaPeaks peaks;
  float overCurrentLimit() const { return limitMilliamp_.load(std::memory_order_acquire) / 1000.0f; }
  uint16_t overCurrentConfirmMs() const { return confirmMs_.load(std::memory_order_acquire); }
  bool setOverCurrentLimit(float amps, uint32_t confirmMs=UINT32_MAX) {
    if (confirmMs==UINT32_MAX) confirmMs=overCurrentConfirmMs();
    if (!isfinite(amps) || amps < MinMotorOverCurrentTripA || amps > MaxMotorOverCurrentTripA ||
        confirmMs<MinOverCurrentConfirmMs || confirmMs>MaxOverCurrentConfirmMs || locked || overCurrent) return false;
    const uint16_t milliamps = uint16_t(lroundf(amps * 1000.0f));
    portENTER_CRITICAL(&sampleLock_);
    const bool safe=!currentTrip_.load(std::memory_order_relaxed)&&
        !currentOverLimit_.load(std::memory_order_relaxed);
    if(safe){
      limitMilliamp_.store(milliamps,std::memory_order_release);
      confirmMs_.store(uint16_t(confirmMs),std::memory_order_release);
      tripWindow_=CurrentTripWindow{};
    }
    portEXIT_CRITICAL(&sampleLock_);
    if(!safe)return false;
    log("POWER","INA set %.3fA %lums (RAM)",milliamps/1000.0f,(unsigned long)confirmMs);
    return true;
  }
  void begin() {
    if (!Wire.begin(SdaPin, SclPin, 100000)) return;
    Wire.setTimeOut(4);
    xTaskCreate(runSampling, "matek", 4096, this, 2, nullptr);
  }

  void motorPwm(uint32_t now, bool active) {
    if (!active) return;
    if (!seenPwm_ || now - lastPwmAt_ >= 250) {
      seenPwm_ = true;
      portENTER_CRITICAL(&sampleLock_);
      startAt_ = now;
      capturingStart_ = true;
      startValid_ = startClipped_ = false;
      portEXIT_CRITICAL(&sampleLock_);
    }
    lastPwmAt_ = now;
  }

  uint16_t voltageTripMv() const { return voltageTripMv_; }
  uint16_t minBatchMv() const { return minimumBatchMv_; }
  uint16_t maxBatchMv() const { return maximumBatchMv_; }
  bool voltageSag() const { return voltageSag_; }
  bool restartReady(uint32_t now) const {
    return voltageLocked_ && !shutdownRequested_ && valid && currentValid &&
      now-freshAt_<=150 && millivolts>=RecoveryMv && voltageRecoveryActive_ &&
      now-voltageRecoveryAt_>=BatteryRecoveryMs && !overCurrent &&
      !currentTrip_.load(std::memory_order_acquire);
  }
  uint8_t lowSamples() const { return lowSamples_; }
  uint32_t sampleAge(uint32_t now) const { return now - freshAt_; }
  InaFailure failure(uint32_t now) const {
    if (overCurrent || currentTrip_.load(std::memory_order_acquire)) return InaFailure::OverCurrent;
    if (voltageLocked_ || voltageSag_) return InaFailure::LowVoltage;
    if (!valid) return InaFailure::BusInvalid;
    if (!currentValid || !freshness_.currentFresh(now)) return InaFailure::CurrentInvalid;
    if (sampleAge(now)>750 || !freshness_.busFresh(now,false)) return InaFailure::Stale;
    if (locked) return InaFailure::Locked;
    return InaFailure::None;
  }
  bool runningAllowed(uint32_t now,bool voltageGrace) const {
    const bool clear=!locked&&!voltageSag_&&!overCurrent&&!shutdownRequested_&&
        !currentTrip_.load(std::memory_order_acquire);
    return freshness_.permits(now,valid&&currentValid,voltageGrace,clear);
  }
  bool allowed(uint32_t now) const {return runningAllowed(now,false);}
  uint32_t currentAge(uint32_t now) const {return freshness_.currentAge(now);}
  uint32_t busAge(uint32_t now) const {return freshness_.busAge(now);}
  void tick(uint32_t now) {
    if (currentTrip_.load(std::memory_order_acquire) && !overCurrent) {
      overCurrent = locked = true;
      trippedAt_ = now;
      tripAmps = tripMilliamp_.load(std::memory_order_relaxed) / 1000.0f;
      const auto elapsed=tripDurationMs_.load(std::memory_order_relaxed);
      const auto at=tripSampleAt_.load(std::memory_order_relaxed);
      // Keep duration and sample timestamp within the remote log payload.
      log("POWER","INA trip %.3fA dt=%lums t=%lu",
          tripAmps,(unsigned long)elapsed,(unsigned long)at);
    }
    if (now - readAt_ < 100) return;
    if (now-readAt_>250) clearVoltageTimers();
    readAt_ = now;
    portENTER_CRITICAL(&sampleLock_);
    const auto batch = batch_;
    batch_ = {};
    peaks.startup = startPeak_;
    const bool startValid = startValid_;
    const bool startClipped = startClipped_;
    portEXIT_CRITICAL(&sampleLock_);
    if(batch.shortPeakCount) {
      const auto& p=batch.longestShortPeak;
      log("POWER","INA peak %.3fA %lums n=%lu t=%lu",
          p.peakUa/1000000.0,(unsigned long)p.durationMs,
          (unsigned long)batch.shortPeakCount,(unsigned long)p.lastAt);
    }

    // The sampling task may publish just after the caller captured now.
    const uint32_t sampleAt = int32_t(batch.lastBusAt-now)>0 ? now : batch.lastBusAt;
    valid = batch.busValid && batch.busCount>=3 && now-sampleAt<=150;
    currentValid = batch.count > 0;
    const bool invalid=!valid||!currentValid;
    if(invalid&&(!invalidBatch_||now-lastInvalidLog_>=1000)) {
      lastInvalidLog_=now;
      log("Matek","invalid batch bus=%lu current=%lu attempts=%lu busIO=%lu busRange=%lu shuntIO=%lu age=%lu ms",
          (unsigned long)batch.busCount,(unsigned long)batch.count,(unsigned long)batch.attempts,
          (unsigned long)batch.busIoErrors,(unsigned long)batch.busRangeErrors,
          (unsigned long)batch.shuntIoErrors,(unsigned long)(now-freshAt_));
      if(batch.busRangeErrors)log("Matek","last rejected bus raw=%u",unsigned(batch.badBusRaw));
    }
    if(!invalid&&invalidBatch_)log("Matek","valid batch recovered");
    invalidBatch_=invalid;
    const bool hasPeak = currentValid || batch.clipped;
    peaks.interval = batch.peak;
    peaks.flags = (hasPeak ? InaInterval : 0) | (batch.clipped ? InaClipped : 0) |
        (startValid ? InaStartup : 0) | (startClipped ? InaStartupClipped : 0) |
        (InaMeasuresBatteryFeed ? InaBatteryFeed : 0);
    ++peaks.sequence;
    if (currentValid) amps = batch.sum / batch.count;
    minimumBatchMv_ = valid ? uint32_t(min(batch.busRaw,batch.minBusRaw)) * 5 / 4 : 0;
    if (valid) {
      // Mean of valid bus conversions in the 100 ms batch.
      millivolts = uint16_t((uint64_t(batch.busSum)*5 + uint64_t(batch.busCount)*2)/(uint64_t(batch.busCount)*4));
      if (now - freshAt_ > 250) clearVoltageTimers();
      freshAt_ = sampleAt;
      if constexpr (InaMeasuresBatteryFeed) {
        maximumBatchMv_ = uint32_t(batch.maxBusRaw) * 5 / 4;
        if constexpr (EnableBatteryVoltageProtection)
          updateBatteryVoltage(now, millivolts, minimumBatchMv_, maximumBatchMv_);
      }
    } else {
      clearVoltageTimers();
      maximumBatchMv_ = 0;
      lowSamples_ = 0;
    }
    if (batteryLow_) peaks.flags |= InaBatteryLow;
    if (voltageLocked_) peaks.flags |= InaBatteryCritical;
  }
  bool resetReady(uint32_t now) const {
    if (!valid || now-freshAt_>750 || !currentValid || !freshness_.currentFresh(now) || !freshness_.busFresh(now,false) ||
        (overCurrent && now-trippedAt_<OverCurrentHoldMs) || voltageLocked_) return false;
    portENTER_CRITICAL(&sampleLock_);
    const bool tripped=currentTrip_.load(std::memory_order_relaxed);
    const bool safe=!currentOverLimit_.load(std::memory_order_relaxed)&&
      (!tripped||(overCurrent&&recoveryStarted_&&int32_t(now-belowSince_)>=int32_t(OverCurrentRecoveryMs)));
    portEXIT_CRITICAL(&sampleLock_);
    return safe;
  }
  bool reset(uint32_t now) {
    if (!valid || now - freshAt_ > 750 || !currentValid || !freshness_.currentFresh(now) || !freshness_.busFresh(now,false) ||
        (overCurrent && now - trippedAt_ < OverCurrentHoldMs) ||
        voltageLocked_) return false;
    portENTER_CRITICAL(&sampleLock_);
    const bool tripped = currentTrip_.load(std::memory_order_relaxed);
    const bool safe = !currentOverLimit_.load(std::memory_order_relaxed) &&
        (!tripped || (overCurrent && recoveryStarted_ && int32_t(now - belowSince_) >= int32_t(OverCurrentRecoveryMs)));
    if (safe) {
      currentTrip_.store(false, std::memory_order_release);
      recoveryStarted_ = false;
      tripMilliamp_.store(0, std::memory_order_relaxed);
      tripCause_.store(CurrentTripCause::None,std::memory_order_relaxed);
      tripDurationMs_.store(0,std::memory_order_relaxed);
      tripSampleAt_.store(0,std::memory_order_relaxed);
    }
    portEXIT_CRITICAL(&sampleLock_);
    if (!safe) return false;
    locked = overCurrent = false;
    tripAmps = 0;
    lowSamples_ = 0;
    log("POWER", "Matek protection reset; new command required");
    return true;
  }
  bool ready(uint32_t now) const { return allowed(now) && lowSamples_ == 0; }
 private:
  void clearVoltageTimers() {
    cutoffTiming_ = shutdownTiming_ = voltageRecoveryActive_ = false;
  }
  static bool confirmed(bool below, uint32_t now, uint32_t duration, bool &timing, uint32_t &since) {
    if (!below) { timing = false; return false; }
    if (!timing) { timing = true; since = now; }
    return now - since >= duration;
  }
  void updateBatteryVoltage(uint32_t now, uint16_t meanMv, uint16_t minMv, uint16_t maxMv) {
    // Voltage decisions use the batch mean; extrema are diagnostic only.
    if (meanMv <= CutoffMv && !voltageLocked_ && !voltageSag_) {
      voltageSag_ = true;
      voltageTripMv_ = meanMv;
      log("POWER", "Battery sag mean=%u min=%u max=%u mV; awaiting recovery", unsigned(meanMv),unsigned(minMv),unsigned(maxMv));
    }
    const bool shutdown = confirmed(meanMv <= ShutdownMv, now, BatteryShutdownConfirmMs,
                                    shutdownTiming_, shutdownSince_);
    const bool cutoff = confirmed(meanMv <= CutoffMv, now, BatteryCutoffConfirmMs,
                                  cutoffTiming_, cutoffSince_);
    if (shutdown && !shutdownRequested_) {
      shutdownRequested_ = true;
      log("POWER", "Battery shutdown confirmed mean=%u min=%u max=%u mV", unsigned(meanMv),unsigned(minMv),unsigned(maxMv));
    }
    if ((cutoff || shutdown) && !voltageLocked_) {
      voltageTripMv_ = meanMv;
      voltageLocked_ = locked = batteryLow_ = true;
      log("POWER", "Battery critical mean=%u min=%u max=%u mV cutoff=%u shutdown=%u", unsigned(meanMv),unsigned(minMv),unsigned(maxMv),unsigned(cutoff),unsigned(shutdown));
    }
    if (meanMv <= LowBatteryMv) batteryLow_ = true;
    if (meanMv <= CutoffMv) {
      if (lowSamples_ < UINT8_MAX) ++lowSamples_;
    } else lowSamples_ = 0;
    if (meanMv < RecoveryMv || !currentValid || shutdownRequested_) {
      voltageRecoveryActive_ = false;
      return;
    }
    if (!batteryLow_ && !voltageSag_ && !voltageLocked_) return;
    if (!voltageRecoveryActive_) {
      voltageRecoveryActive_ = true;
      voltageRecoveryAt_ = now;
    }
    if (now - voltageRecoveryAt_ < BatteryRecoveryMs) return;
    const bool wasLocked=voltageLocked_;
    voltageLocked_=false;
    // Never clear a current trip as part of voltage recovery.
    locked=overCurrent || currentTrip_.load(std::memory_order_acquire);
    batteryLow_ = voltageSag_ = voltageRecoveryActive_ = false;
    lowSamples_=0;
    log("POWER", "Battery recovered mean=%u mV; voltageLock=%u->0; new command required",
        unsigned(meanMv),unsigned(wasLocked));
  }
  struct Batch {
    float sum = 0, peak = 0;
    uint32_t count = 0;
    uint16_t busRaw = 0, minBusRaw = UINT16_MAX, maxBusRaw = 0;
    uint32_t lastBusAt = 0, busSum=0, busCount=0;
    uint32_t attempts=0,busIoErrors=0,busRangeErrors=0,shuntIoErrors=0;
    uint16_t badBusRaw=0;
    bool busValid = false, clipped = false;
    uint32_t shortPeakCount=0;
    CurrentPeak longestShortPeak{};
  };

  static void runSampling(void *context) {
    static_cast<BatteryMonitor *>(context)->sampleLoop();
  }

  void sampleLoop() {
    while(!initMatek())vTaskDelay(pdMS_TO_TICKS(500));
    TickType_t wake=xTaskGetTickCount();
    for(;;){
      const TickType_t period=reducedSampling_.load(std::memory_order_acquire)?pdMS_TO_TICKS(20):std::max<TickType_t>(1,pdMS_TO_TICKS(5));
      if(xTaskDelayUntil(&wake,period)==pdFALSE)wake=xTaskGetTickCount();
      if(!matekAddr_)initMatek();
      uint32_t sh=0,vb=0,cfg=0,adc=0;
      const uint8_t len=matekChip_==0x228?3:2;
      const bool configOk=matekAddr_&&readMatek(matekAddr_,0,2,cfg)&&cfg==0x0010&&
        readMatek(matekAddr_,1,2,adc)&&adc==0xBB40;
      const bool busRead=configOk&&readMatek(matekAddr_,5,len,vb);
      const bool shuntRead=configOk&&readMatek(matekAddr_,4,len,sh);
      if(!configOk)matekAddr_=0;
      const uint32_t u=(sh>>4)&0xfffff;
      const int32_t raw=matekChip_==0x228?(u&0x80000?int32_t(u)-1048576:int32_t(u)):int32_t(int16_t(sh));
      const float voltage=matekChip_==0x228?float(vb>>4)*0.0001953125f:float(vb)*0.003125f;
      const bool busValid=busRead&&voltage>=5.f&&voltage<=32.f;
      const bool shuntValid=shuntRead;
      const bool clipped=shuntValid&&(matekChip_==0x228?(raw==524287||raw==-524288):(raw==32767||raw==-32768));
      const float current=shuntValid?raw*(matekChip_==0x228?0.000000078125f:0.00000125f)/ShuntOhms:0.f;
      const uint16_t bus=busValid?uint16_t(std::lround(voltage*800.f)):0;
      const uint32_t now = millis();
      portENTER_CRITICAL(&sampleLock_);
      freshness_.observeBus(now,busRead,busValid);
      updateCurrentProtection(now, shuntValid, clipped, current);
      ++batch_.attempts;
      if(!busRead)++batch_.busIoErrors;
      else if(!busValid){++batch_.busRangeErrors;batch_.badBusRaw=uint16_t(vb);}
      if(ShuntOhms>0&&!shuntValid)++batch_.shuntIoErrors;
      if (busValid) {
        batch_.busRaw = bus;
        batch_.busSum+=bus;
        ++batch_.busCount;
        batch_.minBusRaw = min(batch_.minBusRaw, bus);
        batch_.maxBusRaw = max(batch_.maxBusRaw, bus);
        batch_.busValid = true;
        batch_.lastBusAt = now;
      }
      if (shuntValid) {
        if ((!batch_.count && !batch_.clipped) || current > batch_.peak) batch_.peak = current;
        batch_.clipped |= clipped;
        batch_.sum += current;
        ++batch_.count;
        if (capturingStart_ && now - startAt_ < 500) {
          if (!startValid_ || current > startPeak_) startPeak_ = current;
          startValid_ = true;
          startClipped_ |= clipped;
        }
      }
      if (capturingStart_ && now - startAt_ >= 500) capturingStart_ = false;
      portEXIT_CRITICAL(&sampleLock_);
    }
  }

  // Called under sampleLock_; the first trip stays latched until reset.
  void updateCurrentProtection(uint32_t now, bool sampleValid, bool clipped, float current) {
    freshness_.observeCurrent(now,sampleValid);
    const uint32_t limitUa = uint32_t(limitMilliamp_.load(std::memory_order_acquire)) * 1000U;
    const uint32_t measuredUa = sampleValid ? uint32_t(lroundf(fabsf(current)*1000000.f)) : 0U;
    const bool above = sampleValid && (measuredUa >= limitUa);
    auto cause=tripWindow_.observe(now,sampleValid,clipped,measuredUa,limitUa,
        overCurrentConfirmMs(),InaFreshness::CurrentMaxAgeMs);
    const uint32_t duration=tripWindow_.durationMs();
    const auto& peak=tripWindow_.completedPeak();
    if(peak.valid&&!currentTrip_.load(std::memory_order_relaxed)){
      ++batch_.shortPeakCount;
      auto& longest=batch_.longestShortPeak;
      if(!longest.valid||peak.durationMs>longest.durationMs||
          (peak.durationMs==longest.durationMs&&peak.peakUa>longest.peakUa)) longest=peak;
    }
    currentOverLimit_.store(!sampleValid || above, std::memory_order_release);
    if (above) {
      recoveryStarted_ = false;
      if (cause!=CurrentTripCause::None&&!currentTrip_.load(std::memory_order_relaxed)) {
        tripMilliamp_.store(uint16_t(std::min<uint32_t>(65535U,(measuredUa+500U)/1000U)), std::memory_order_relaxed);
        tripCause_.store(cause,std::memory_order_relaxed);
        tripDurationMs_.store(duration,std::memory_order_relaxed);
        tripSampleAt_.store(now,std::memory_order_relaxed);
        currentTrip_.store(true, std::memory_order_release);
      }
    } else if (sampleValid && currentTrip_.load(std::memory_order_relaxed)) {
      if (!recoveryStarted_) { belowSince_ = now; recoveryStarted_ = true; }
    } else {
      recoveryStarted_ = false;
    }
  }

  bool writeMatek(uint8_t addr,uint8_t reg,uint16_t v){
    Wire.beginTransmission(addr);Wire.write(reg);Wire.write(uint8_t(v>>8));Wire.write(uint8_t(v));
    return Wire.endTransmission()==0;
  }
  bool readMatek(uint8_t addr,uint8_t reg,uint8_t len,uint32_t& v){
    Wire.beginTransmission(addr);Wire.write(reg);
    if(Wire.endTransmission(false)!=0||Wire.requestFrom(addr,len)!=len)return false;
    v=0;for(uint8_t i=0;i<len;++i){int b=Wire.read();if(b<0)return false;v=(v<<8)|uint8_t(b);}
    return true;
  }
  bool initMatek(){
    for(uint8_t addr:{uint8_t(0x45),uint8_t(0x44),uint8_t(0x41),uint8_t(0x40),uint8_t(0x42),uint8_t(0x43),uint8_t(0x46),uint8_t(0x47),uint8_t(0x48),uint8_t(0x49),uint8_t(0x4A),uint8_t(0x4B),uint8_t(0x4C),uint8_t(0x4D),uint8_t(0x4E),uint8_t(0x4F)}){
      uint32_t vendor,id,cfg,adc;
      if(!readMatek(addr,0x3e,2,vendor)||vendor!=0x5449||!readMatek(addr,0x3f,2,id))continue;
      if((id>>4)!=0x228&&(id>>4)!=0x238)continue;
      if(!writeMatek(addr,0,0x0010)||!writeMatek(addr,1,0xBB40)||
         !readMatek(addr,0,2,cfg)||cfg!=0x0010||!readMatek(addr,1,2,adc)||adc!=0xBB40)continue;
      matekAddr_=addr;matekChip_=id>>4;
      log("POWER","Matek INA%03X at 0x%02X",unsigned(matekChip_),unsigned(addr));return true;
    }
    return false;
  }
  uint8_t matekAddr_=0;
  uint16_t matekChip_=0;
  mutable portMUX_TYPE sampleLock_ = portMUX_INITIALIZER_UNLOCKED;
  Batch batch_;
  InaFreshness freshness_;
  float startPeak_ = 0;
  uint32_t startAt_ = 0, lastPwmAt_ = 0;
  bool seenPwm_ = false, capturingStart_ = false, startValid_ = false, startClipped_ = false;
  uint32_t readAt_ = 0, freshAt_ = 0, trippedAt_ = 0;
  bool invalidBatch_=false;
  uint32_t lastInvalidLog_=0;
  uint32_t belowSince_ = 0;
  bool recoveryStarted_ = false;
  uint8_t lowSamples_ = 0;
  bool voltageLocked_ = false, batteryLow_ = false, voltageRecoveryActive_ = false;
  bool shutdownRequested_ = false, voltageSag_ = false;
  bool cutoffTiming_ = false, shutdownTiming_ = false;
  uint32_t cutoffSince_ = 0, shutdownSince_ = 0;
  std::atomic<bool> reducedSampling_{false};
  uint32_t voltageRecoveryAt_ = 0;
  uint16_t voltageTripMv_=0, minimumBatchMv_=0, maximumBatchMv_=0;
  CurrentTripWindow tripWindow_;
  std::atomic<CurrentTripCause> tripCause_{CurrentTripCause::None};
  std::atomic<uint32_t> tripDurationMs_{0},tripSampleAt_{0};
  std::atomic<bool> currentTrip_{false};
  std::atomic<bool> currentOverLimit_{true};
  std::atomic<uint16_t> tripMilliamp_{0};
  std::atomic<uint16_t> limitMilliamp_{uint16_t(MotorOverCurrentTripA * 1000.0f + 0.5f)};
  std::atomic<uint16_t> confirmMs_{uint16_t(OverCurrentConfirmMs)};
};
}
