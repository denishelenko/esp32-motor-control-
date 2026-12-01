#pragma once
#include <Wire.h>
#include <atomic>
#include "Hardware.h"

namespace bk370 {
enum InaPeakFlags : uint8_t { InaInterval = 1, InaClipped = 2, InaStartup = 4, InaStartupClipped = 8, InaBatteryFeed = 16 };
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
    log("POWER", "INA226 current limit set to %.2f A (until reboot)", milliamps / 1000.0f);
    return true;
  }
  void begin() {
    if (!Wire.begin(SdaPin, SclPin, 100000)) return;
    Wire.setTimeOut(4);
    xTaskCreate(runSampling, "ina226", 3072, this, 2, nullptr);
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

  bool allowed(uint32_t now) const {
    return valid && !locked && !currentTrip_.load(std::memory_order_acquire) && now - freshAt_ <= 750;
  }
  void tick(uint32_t now) {
    if (currentTrip_.load(std::memory_order_acquire) && !overCurrent) {
      overCurrent = locked = true;
      trippedAt_ = alertAt_ = now;
      tripAmps = tripMilliamp_.load(std::memory_order_relaxed) / 1000.0f;
      log("POWER", "INA226 overcurrent %.3f A > %.1f A for 500 ms; motors and servo stopped",
          tripAmps, overCurrentLimit());
    }
    if (overCurrent && now - trippedAt_ >= OverCurrentHoldMs &&
        !currentTrip_.load(std::memory_order_acquire) &&
        !currentOverLimit_.load(std::memory_order_acquire) && valid && currentValid &&
        now - freshAt_ <= 750) {
      overCurrent = false;
      locked = voltageLocked_;
      log("POWER", "INA226 current below %.2f A; one-second hold ended, ready for a new command", overCurrentLimit());
    }
    if (tripAmps > 0 && !overCurrent && now - alertAt_ >= OverCurrentAlertMs) tripAmps = 0;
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
    if (valid) {
      millivolts = uint32_t(batch.busRaw) * 5 / 4;
      freshAt_ = now;
      if (InaMeasuresBatteryFeed && millivolts <= CutoffMv) {
        if (++lowSamples_ >= 3) { voltageLocked_ = locked = true; lowSamples_ = 3; }
      } else {
        lowSamples_ = 0;
      }
    } else {
      lowSamples_ = 0;
    }
  }
  bool reset(uint32_t now) {
    if (!valid || now - freshAt_ > 750 || !currentValid ||
        currentTrip_.load(std::memory_order_acquire) ||
        currentOverLimit_.load(std::memory_order_acquire) ||
        (overCurrent && now - trippedAt_ < OverCurrentHoldMs) ||
        (voltageLocked_ && (!InaMeasuresBatteryFeed || millivolts < RecoveryMv))) return false;
    voltageLocked_ = false;
    locked = false;
    overCurrent = false;
    if (!tripAmps || now - alertAt_ >= OverCurrentAlertMs) {
      tripAmps = 0;
      alertAt_ = 0;
    }
    currentTrip_.store(false, std::memory_order_release);
    lowSamples_ = 0;
    log("POWER", "INA226 protection reset");
    return true;
  }
  bool ready(uint32_t now) const { return allowed(now) && lowSamples_ == 0; }
 private:
  struct Batch {
    float sum = 0, peak = 0;
    uint32_t count = 0;
    uint16_t busRaw = 0;
    bool busValid = false, clipped = false;
  };

  static void runSampling(void *context) {
    static_cast<BatteryMonitor *>(context)->sampleLoop();
  }

  void sampleLoop() {
    // INA226 CONFIG: one sample, 588 us bus + 588 us shunt, continuous.
    constexpr uint16_t config = 0x40DF;
    while (!writeRegister(0, config)) vTaskDelay(pdMS_TO_TICKS(500));
    constexpr TickType_t period = pdMS_TO_TICKS(2) ? pdMS_TO_TICKS(2) : 1;
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
      if (xTaskDelayUntil(&wake, period) == pdFALSE) wake = xTaskGetTickCount();
      uint16_t shunt = 0, bus = 0;
      const bool busValid = readRegister(2, bus) && bus >= 4000 && bus <= 12000;
      const bool shuntValid = busValid && ShuntOhms > 0 && readRegister(1, shunt);
      const bool clipped = shuntValid && (shunt == 0x7fff || shunt == 0x8000);
      const float current = shuntValid ? int16_t(shunt) * 0.0000025f / ShuntOhms : 0;
      const uint32_t now = millis();
      const uint16_t limit = limitMilliamp_.load(std::memory_order_acquire);
      const bool above = shuntValid && (clipped || fabsf(current) * 1000.0f > limit);
      currentOverLimit_.store(!shuntValid || above, std::memory_order_release);
      if (above) {
        belowSince_ = 0;
        if (!aboveSince_) aboveSince_ = now;
        if (now - aboveSince_ >= 500 && !currentTrip_.load(std::memory_order_relaxed)) {
          tripMilliamp_.store(uint16_t(fabsf(current) * 1000.0f + 0.5f), std::memory_order_relaxed);
          currentTrip_.store(true, std::memory_order_release);
        }
      } else {
        aboveSince_ = 0;
        if (shuntValid && !clipped && currentTrip_.load(std::memory_order_relaxed)) {
          if (!belowSince_) belowSince_ = now;
          if (now - belowSince_ >= 500) currentTrip_.store(false, std::memory_order_release);
        } else belowSince_ = 0;
      }
      portENTER_CRITICAL(&sampleLock_);
      if (busValid) {
        batch_.busRaw = bus;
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

  bool writeRegister(uint8_t address, uint16_t value) {
    Wire.beginTransmission(InaAddress);
    Wire.write(address);
    Wire.write(uint8_t(value >> 8));
    Wire.write(uint8_t(value));
    return Wire.endTransmission() == 0;
  }

  bool readRegister(uint8_t address, uint16_t &value) {
    Wire.beginTransmission(InaAddress);
    Wire.write(address);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(InaAddress, uint8_t(2)) != 2) return false;
    const int high = Wire.read();
    const int low = Wire.read();
    if (high < 0 || low < 0) return false;
    value = (uint16_t(high) << 8) | uint8_t(low);
    return true;
  }
  portMUX_TYPE sampleLock_ = portMUX_INITIALIZER_UNLOCKED;
  Batch batch_;
  float startPeak_ = 0;
  uint32_t startAt_ = 0, lastPwmAt_ = 0;
  bool seenPwm_ = false, capturingStart_ = false, startValid_ = false, startClipped_ = false;
  uint32_t readAt_ = 0, freshAt_ = 0, trippedAt_ = 0, alertAt_ = 0;
  uint32_t aboveSince_ = 0, belowSince_ = 0;
  uint8_t lowSamples_ = 0;
  bool voltageLocked_ = false;
  std::atomic<bool> currentTrip_{false};
  std::atomic<bool> currentOverLimit_{true};
  std::atomic<uint16_t> tripMilliamp_{0};
  std::atomic<uint16_t> limitMilliamp_{uint16_t(MotorOverCurrentTripA * 1000.0f + 0.5f)};
};
}
