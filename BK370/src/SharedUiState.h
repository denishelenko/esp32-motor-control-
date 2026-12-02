#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include "Settings.h"

namespace bk370 {
// Drafts are shared by browsers but never drive hardware until Apply.
struct SharedUiState {
  enum Field : uint8_t { Start, Finish, RampCm, OpenMs, ClosedMs, TrackM, CurrentA, HoldM, AccelM, FinalM, StartPwm, RisePct, StartTime, AccelRate, DecelRate, BalancePct, StopMm, AccelShare, BrakeShare, FieldCount };
  static constexpr const char *keys[FieldCount] = {"startKmh", "finishKmh", "decelM", "openMs", "closedMs", "metres", "amps", "holdM", "accelM", "finalM", "startPwm", "risePct", "startTime", "accelRate", "decelRate", "balancePct", "stopM", "accelShare", "brakeShare"};
  struct Draft {
    float values[FieldCount]{};
    uint32_t mask = 0;
    bool has(unsigned i) const { return (mask & (1U << i)) != 0; }
    void clear(unsigned i) { mask &= ~(1U << i); }
    void clearGroup(unsigned first, unsigned last) { for (unsigned i = first; i <= last; ++i) clear(i); }
  } drafts[2];
  uint8_t selected = 1;
  bool calibrationOpen = false, telemetryOpen = false;
  uint8_t metricPreset[2] = {5, 5};
  static int field(const char *key) {
    for (unsigned i = 0; i < FieldCount; ++i) if (!strcmp(key, keys[i])) return i;
    return -1;
  }
  static bool valid(unsigned i, float v) {
    if (!std::isfinite(v)) return false;
    switch (i) {
      case Start: case Finish: return v >= MinProfileSpeedDkmh / 10.0f && v <= MaxProfileSpeedDkmh / 10.0f && std::fabs(v * 10 - std::round(v * 10)) < .001f;
      case RampCm: return v >= MinDecelDm / 10.0f && v <= MaxDecelDm / 10.0f && std::fabs(v * 10 - std::round(v * 10)) < .001f;
      case OpenMs: case ClosedMs: return v >= 100 && v <= 10000 && std::fmod(v, 100) == 0;
      case TrackM: return v >= 1 && v <= 100;
      case CurrentA: return v >= MinMotorOverCurrentTripA && v <= MaxMotorOverCurrentTripA;
      case HoldM: return v>=0 && v<=10 && std::fabs(v*10-std::round(v*10))<.001f;
      case AccelM: return v>=.1f && v<=10 && std::fabs(v*10-std::round(v*10))<.001f;
      case FinalM: return v>=.05f && v<=1 && std::fabs(v*100-std::round(v*100))<.001f;
      case StartPwm: return v>=0 && v<=100 && std::floor(v)==v;
      case RisePct: return v>=5 && v<=100 && std::floor(v)==v;
      case StartTime: return v>=.1f && v<=3 && std::fabs(v*10-std::round(v*10))<.001f;
      case AccelRate: case DecelRate: return v>=.5f && v<=10 && std::fabs(v*10-std::round(v*10))<.001f;
      case BalancePct: return v>=5 && v<=50 && std::floor(v)==v;
      case AccelShare: case BrakeShare: return v>=10 && v<=70 && std::floor(v)==v;
      case StopMm: return v>=.011f && v<=.100f && std::fabs(v*1000-std::round(v*1000))<.001f;
      default: return false;
    }
  }
  bool set(unsigned carriage, int i, float v) {
    if (carriage < 1 || carriage > 2 || i < 0 || i >= FieldCount || !valid(i, v)) return false;
    auto &d = drafts[carriage - 1];
    d.values[i] = v;
    d.mask |= 1U << i;
    return true;
  }
  void reconcile(unsigned carriage, unsigned i, float actual) {
    auto &d = drafts[carriage - 1];
    if (d.has(i) && std::fabs(d.values[i] - actual) < .001f) d.clear(i);
  }
};

// One motion lease; a viewer heartbeat never acquires it.
struct MotionLease {
  static constexpr uint8_t None = 255;
  static constexpr uint32_t TimeoutMs = 1500;
  uint8_t owner = None;
  uint32_t at = 0;
  bool allowed(uint8_t client) const { return owner == None || owner == client; }
  bool acquire(uint8_t client, uint32_t now) {
    if (!allowed(client)) return false;
    owner = client; at = now; return true;
  }
  void heartbeat(uint8_t client, uint32_t now) { if (owner == client) at = now; }
  bool expired(uint32_t now) const { return owner != None && now - at >= TimeoutMs; }
  bool disconnected(uint8_t client) const { return owner == client; }
  void release() { owner = None; }
};

struct CalibrationUiState {
  enum Field : uint8_t { Motors, Units, Turns, Metres, Speed, Smooth, Balance, StartM1, StartM2,
                         ApproachM1, ApproachM2, TicksM1, TicksM2, SettingsOpen, EncoderOpen, Count };
  static constexpr const char *keys[Count] = {"motors", "units", "turns", "metres", "speed", "smooth", "balance",
      "startM1", "startM2", "approachM1", "approachM2", "ticksM1", "ticksM2", "settings", "encoderDetails"};
  double values[Count] = {1, 0, 1, 1, 35, 1, 1, 35, 35, 25, 25, 409.2, 409.2, 0, 0};
  uint32_t revision = 1;
  static int field(const char *key) {
    for (unsigned i = 0; i < Count; ++i) if (!strcmp(key, keys[i])) return i;
    return -1;
  }
  static bool valid(unsigned i, double v) {
    if (!std::isfinite(v)) return false;
    if (i == Metres) return v >= .01 && v <= 100000;
    if (i == TicksM1 || i == TicksM2) return v >= 1 && v <= 1000000;
    if (std::floor(v) != v) return false;
    switch (i) {
      case Motors: return v >= 1 && v <= 3;
      case Units: case Smooth: case Balance: case SettingsOpen: case EncoderOpen: return v == 0 || v == 1;
      case Turns: return v >= 1 && v <= 1000000;
      case Speed: return v >= 0 && v <= 100;
      case StartM1: case StartM2: case ApproachM1: case ApproachM2: return v >= 5 && v <= 100;
      default: return false;
    }
  }
  bool set(int i, double v, bool running) {
    if (i < 0 || i >= Count || !valid(i, v) || (running && i != SettingsOpen && i != EncoderOpen)) return false;
    if (values[i] != v) { values[i] = v; ++revision; }
    return true;
  }
};

}
