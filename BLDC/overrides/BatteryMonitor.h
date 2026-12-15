#pragma once
#include <Wire.h>
#include <atomic>
#include <algorithm>
#include "Hardware.h"

namespace bk370 {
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
  bool setOverCurrentLimit(float amps) {
    if (!isfinite(amps) || amps < MinMotorOverCurrentTripA || amps > MaxMotorOverCurrentTripA ||
        locked || overCurrent) return false;
    const uint16_t milliamps = uint16_t(lroundf(amps * 1000.0f));
    limitMilliamp_.store(milliamps, std::memory_order_release);
    log("POWER", "Matek current limit set to %.2f A (until reboot)", milliamps / 1000.0f);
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
  uint8_t lowSamples() const { return lowSamples_; }
  uint32_t sampleAge(uint32_t now) const { return now - freshAt_; }
  InaFailure failure(uint32_t now) const {
    if (overCurrent || currentTrip_.load(std::memory_order_acquire)) return InaFailure::OverCurrent;
    if (voltageLocked_ || voltageSag_) return InaFailure::LowVoltage;
    if (!valid) return InaFailure::BusInvalid;
    if (!currentValid) return InaFailure::CurrentInvalid;
    if (sampleAge(now)>750) return InaFailure::Stale;
    if (locked) return InaFailure::Locked;
    return InaFailure::None;
  }
  bool allowed(uint32_t now) const {
    return valid && currentValid && !locked && !voltageSag_ && !currentTrip_.load(std::memory_order_acquire) && now - freshAt_ <= 750;
  }
  void tick(uint32_t now) {
    if (currentTrip_.load(std::memory_order_acquire) && !overCurrent) {
      overCurrent = locked = true;
      trippedAt_ = now;
      tripAmps = tripMilliamp_.load(std::memory_order_relaxed) / 1000.0f;
      log("POWER", "Matek trip %.3f A (limit %.1f A); motors and servo disabled; manual reset required",
          tripAmps, overCurrentLimit());
    }
    if (now - readAt_ < 100) return;
    readAt_ = now;
    portENTER_CRITICAL(&sampleLock_);
    const auto batch = batch_;
    batch_ = {};
    peaks.startup = startPeak_;
    const bool startValid = startValid_;
    const bool startClipped = startClipped_;
    portEXIT_CRITICAL(&sampleLock_);

    valid = batch.busValid;
    currentValid = batch.count > 0;
    const bool hasPeak = currentValid || batch.clipped;
    peaks.interval = batch.peak;
    peaks.flags = (hasPeak ? InaInterval : 0) | (batch.clipped ? InaClipped : 0) |
        (startValid ? InaStartup : 0) | (startClipped ? InaStartupClipped : 0) |
        (InaMeasuresBatteryFeed ? InaBatteryFeed : 0);
    ++peaks.sequence;
    if (currentValid) amps = batch.sum / batch.count;
    minimumBatchMv_ = valid ? uint32_t(min(batch.busRaw,batch.minBusRaw)) * 5 / 4 : 0;
    if (valid) {
      millivolts = uint32_t(batch.busRaw) * 5 / 4;
      if (now - freshAt_ > 250) clearVoltageTimers();
      freshAt_ = now;
      if constexpr (InaMeasuresBatteryFeed) {
        const uint16_t maxMv = uint32_t(batch.maxBusRaw) * 5 / 4;
        updateBatteryVoltage(now, minimumBatchMv_, maxMv);
      }
    } else {
      clearVoltageTimers();
      lowSamples_ = 0;
    }
    if (batteryLow_) peaks.flags |= InaBatteryLow;
    if (voltageLocked_) peaks.flags |= InaBatteryCritical;
  }
  bool reset(uint32_t now) {
    if (!valid || now - freshAt_ > 750 || !currentValid ||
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
  void updateBatteryVoltage(uint32_t now, uint16_t minMv, uint16_t maxMv) {
    // Stop immediately on a severe dip, but do not latch sleep from one sample.
    if (minMv <= ShutdownMv && !voltageLocked_ && !voltageSag_) {
      voltageSag_ = true;
      voltageTripMv_ = minMv;
      log("POWER", "Battery sag at %u mV; outputs disabled until stable recovery", unsigned(minMv));
    }
    const bool shutdown = confirmed(maxMv <= ShutdownMv, now, BatteryShutdownConfirmMs,
                                    shutdownTiming_, shutdownSince_);
    const bool cutoff = confirmed(maxMv <= CutoffMv, now, BatteryCutoffConfirmMs,
                                  cutoffTiming_, cutoffSince_);
    if (shutdown && !shutdownRequested_) {
      shutdownRequested_ = true;
      log("POWER", "Battery shutdown confirmed at %u mV", unsigned(minMv));
    }
    if ((cutoff || shutdown) && !voltageLocked_) {
      voltageTripMv_ = minMv;
      voltageLocked_ = locked = batteryLow_ = true;
      log("POWER", "Battery critical confirmed at %u mV; outputs disabled", unsigned(minMv));
    }
    if (voltageLocked_) return;
    if (minMv <= LowBatteryMv) batteryLow_ = true;
    if (maxMv <= CutoffMv) {
      if (lowSamples_ < UINT8_MAX) ++lowSamples_;
    } else lowSamples_ = 0;
    if (minMv < RecoveryMv || !currentValid) {
      voltageRecoveryActive_ = false;
      return;
    }
    if (!batteryLow_ && !voltageSag_) return;
    if (!voltageRecoveryActive_) {
      voltageRecoveryActive_ = true;
      voltageRecoveryAt_ = now;
    }
    if (now - voltageRecoveryAt_ < BatteryRecoveryMs) return;
    batteryLow_ = voltageSag_ = voltageRecoveryActive_ = false;
    voltageTripMv_ = 0;
    log("POWER", "Battery voltage stable; new command required");
  }
  struct Batch {
    float sum = 0, peak = 0;
    uint32_t count = 0;
    uint16_t busRaw = 0, minBusRaw = UINT16_MAX, maxBusRaw = 0;
    bool busValid = false, clipped = false;
  };

  static void runSampling(void *context) {
    static_cast<BatteryMonitor *>(context)->sampleLoop();
  }

  void sampleLoop() {
    while (!initMatek()) vTaskDelay(pdMS_TO_TICKS(500));
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
      const TickType_t period = reducedSampling_.load(std::memory_order_acquire) ? pdMS_TO_TICKS(50) : (pdMS_TO_TICKS(5) ? pdMS_TO_TICKS(5) : 1);
      if (xTaskDelayUntil(&wake, period) == pdFALSE) wake = xTaskGetTickCount();
      if (!matekAddr_) { initMatek(); vTaskDelay(pdMS_TO_TICKS(100)); continue; }
      uint32_t sh=0, vb=0, cfg=0, adc=0;
      const uint8_t len=matekChip_==0x228?3:2;
      const bool ok=readMatek(matekAddr_,0,2,cfg) && cfg==0x0010 &&
        readMatek(matekAddr_,1,2,adc) && adc==0xBB40 &&
        readMatek(matekAddr_,4,len,sh) && readMatek(matekAddr_,5,len,vb);
      if (!ok) { matekAddr_=0; continue; }
      const uint32_t u=(sh>>4)&0xfffff;
      const int32_t raw=matekChip_==0x228?(u&0x80000?int32_t(u)-1048576:int32_t(u)):int32_t(int16_t(sh));
      const float current=raw*(matekChip_==0x228?0.000000078125f:0.00000125f)/ShuntOhms;
      const float voltage=matekChip_==0x228?float(vb>>4)*0.0001953125f:float(vb)*0.003125f;
      const bool busValid=isfinite(voltage)&&voltage>=0&&voltage<=32;
      const bool shuntValid=busValid&&isfinite(current);
      const bool clipped=shuntValid&&fabsf(current)>=204.7f;
      const uint16_t bus=busValid?uint16_t(lroundf(voltage*800.f)):0;
      const uint32_t now = millis();
      portENTER_CRITICAL(&sampleLock_);
      updateCurrentProtection(now, shuntValid, clipped, current);
      if (busValid) {
        batch_.busRaw = bus;
        batch_.minBusRaw = min(batch_.minBusRaw, bus);
        batch_.maxBusRaw = max(batch_.maxBusRaw, bus);
        batch_.busValid = true;
      }
      if (shuntValid) {
        if ((!batch_.count && !batch_.clipped) || current > batch_.peak) batch_.peak = current;
        batch_.clipped |= clipped;
        if (!clipped) {
          batch_.sum += current;
          ++batch_.count;
        }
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
    const uint32_t limitUa = uint32_t(limitMilliamp_.load(std::memory_order_acquire)) * 1000U;
    const uint32_t measuredUa = sampleValid ? uint32_t(lroundf(fabsf(current) * 1000000.f)) : 0U;
    const bool above = sampleValid && (clipped || measuredUa >= limitUa);
    currentOverLimit_.store(!sampleValid || above, std::memory_order_release);
    if (above) {
      recoveryStarted_ = false;
      if (!currentTrip_.load(std::memory_order_relaxed)) {
        tripMilliamp_.store(uint16_t(std::min<uint32_t>(65535U,(measuredUa+500U)/1000U)), std::memory_order_relaxed);
        currentTrip_.store(true, std::memory_order_release);
      }
    } else if (sampleValid && currentTrip_.load(std::memory_order_relaxed)) {
      if (!recoveryStarted_) { belowSince_ = now; recoveryStarted_ = true; }
    } else {
      recoveryStarted_ = false;
    }
  }

  bool writeMatek(uint8_t addr,uint8_t reg,uint16_t v) {
    Wire.beginTransmission(addr); Wire.write(reg); Wire.write(uint8_t(v>>8)); Wire.write(uint8_t(v));
    return Wire.endTransmission()==0;
  }
  bool readMatek(uint8_t addr,uint8_t reg,uint8_t len,uint32_t& v) {
    Wire.beginTransmission(addr); Wire.write(reg);
    if(Wire.endTransmission(false)!=0 || Wire.requestFrom(addr,len)!=len) return false;
    v=0; for(uint8_t i=0;i<len;++i) {int b=Wire.read();if(b<0)return false;v=(v<<8)|uint8_t(b);}
    return true;
  }
  bool initMatek() {
    for(uint8_t addr:{0x45,0x44,0x41}) {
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
  portMUX_TYPE sampleLock_ = portMUX_INITIALIZER_UNLOCKED;
  Batch batch_;
  float startPeak_ = 0;
  uint32_t startAt_ = 0, lastPwmAt_ = 0;
  bool seenPwm_ = false, capturingStart_ = false, startValid_ = false, startClipped_ = false;
  uint32_t readAt_ = 0, freshAt_ = 0, trippedAt_ = 0;
  uint32_t belowSince_ = 0;
  bool recoveryStarted_ = false;
  uint8_t lowSamples_ = 0;
  bool voltageLocked_ = false, batteryLow_ = false, voltageRecoveryActive_ = false;
  bool shutdownRequested_ = false, voltageSag_ = false;
  bool cutoffTiming_ = false, shutdownTiming_ = false;
  uint32_t cutoffSince_ = 0, shutdownSince_ = 0;
  std::atomic<bool> reducedSampling_{false};
  uint32_t voltageRecoveryAt_ = 0;
  uint16_t voltageTripMv_=0, minimumBatchMv_=0;
  std::atomic<bool> currentTrip_{false};
  std::atomic<bool> currentOverLimit_{true};
  std::atomic<uint16_t> tripMilliamp_{0};
  std::atomic<uint16_t> limitMilliamp_{uint16_t(MotorOverCurrentTripA * 1000.0f + 0.5f)};
};
}
