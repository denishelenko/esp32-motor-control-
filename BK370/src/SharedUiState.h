#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include "Settings.h"

namespace bk370 {
// Drafts are shared by browsers but never drive hardware until Apply.
struct SharedUiState {
  enum Field : uint8_t { Start, Finish, RampCm, OpenMs, ClosedMs, TrackM, CurrentA, HoldM, AccelM, FinalM, StartTime, AccelRate, DecelRate, StopMm, AccelShare, BrakeShare, CurrentConfirmMs, BrakeEstimate, ReactionMs, BoundaryFactor, ApproachGain, FieldCount };
  static constexpr const char *keys[FieldCount] = {"startKmh", "finishKmh", "decelM", "openMs", "closedMs", "metres", "amps", "holdM", "accelM", "finalM", "startTime", "accelRate", "decelRate", "stopM", "accelShare", "brakeShare", "confirmMs", "brakeEstimate", "reactionMs", "boundaryFactor", "approachGain"};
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
      case CurrentConfirmMs: return v>=MinOverCurrentConfirmMs&&v<=MaxOverCurrentConfirmMs&&std::floor(v)==v;
      case HoldM: return v>=0 && v<=10 && std::fabs(v*10-std::round(v*10))<.001f;
      case AccelM: return v>=.1f && v<=10 && std::fabs(v*10-std::round(v*10))<.001f;
      case FinalM: return v>=.05f && v<=1 && std::fabs(v*100-std::round(v*100))<.001f;
      case StartTime: return v>=.1f && v<=3 && std::fabs(v*10-std::round(v*10))<.001f;
      case AccelRate: case DecelRate: return v>=.5f && v<=10 && std::fabs(v*10-std::round(v*10))<.001f;
      case AccelShare: return v>=10 && v<=70 && std::floor(v)==v;
      case BrakeShare: return v>=5 && v<=70 && std::floor(v)==v;
      case BrakeEstimate: case ApproachGain: return v>=.5f&&v<=2.f&&std::fabs(v*10-std::round(v*10))<.001f;
      case ReactionMs: return v>=160&&v<=460&&std::fmod(v-160,20)==0;
      case BoundaryFactor: return v>=.5f&&v<=.95f&&std::fabs(v*20-std::round(v*20))<.001f;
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

// Autonomous run presence and exclusive command ownership are separate.
struct MotionLease {
  static constexpr uint8_t None = 255;
  static constexpr uint32_t TimeoutMs = 1500, AutonomousTimeoutMs = 120000;
  uint8_t owner = None;
  uint32_t at = 0, ownerAt = 0;
  bool active = false, autonomous = false;
  bool allowed(uint8_t client) const { return owner == None || owner == client; }
  bool acquire(uint8_t client, uint32_t now, bool autoRun = false) {
    if (!allowed(client)) return false;
    owner = client; at = ownerAt = now; active = true; autonomous = autoRun; return true;
  }
  uint32_t age(uint32_t now) const { return active ? now - at : 0; }
  uint32_t remaining(uint32_t now) const {
    const uint32_t limit = autonomous ? AutonomousTimeoutMs : TimeoutMs;
    return active && age(now) < limit ? limit - age(now) : 0;
  }
  bool expired(uint32_t now) const { return active && !remaining(now); }
  bool heartbeat(uint8_t client, uint32_t now) {
    if (!active || expired(now) || (!autonomous && owner != client)) return false;
    const bool recovered = autonomous && age(now) >= TimeoutMs;
    at = now;
    if (owner == client) ownerAt = now;
    return recovered;
  }
  bool expireOwner(uint32_t now) {
    if (!active || !autonomous || owner == None || now - ownerAt < TimeoutMs) return false;
    owner = None; return true;
  }
  bool disconnected(uint8_t client) const { return owner == client; }
  bool drop(uint8_t client) {
    if (!active || !disconnected(client)) return false;
    if (!autonomous) return true;
    owner = None; return false;
  }
  void release() { owner = None; active = autonomous = false; at = ownerAt = 0; }
};

struct CalibrationUiState {
  enum Field : uint8_t { Motors, Units, Turns, Metres, Speed, TicksM1, TicksM2, SettingsOpen, EncoderOpen, Bench, BenchBalance, BenchMismatch, BenchOpenLoop, Count };
  static constexpr const char *keys[Count] = {"motors", "units", "turns", "metres", "speed", "ticksM1", "ticksM2", "settings", "encoderDetails", "bench", "benchBalance", "benchMismatch", "benchOpenLoop"};
  double values[Count] = {1, 0, 1, 1, 2, 409.2, 409.2, 0, 0, 0, 1, 1, 0};
  uint32_t revision = 1;
  static int field(const char *key) {
    for (unsigned i = 0; i < Count; ++i) if (!strcmp(key, keys[i])) return i;
    return -1;
  }
  static bool valid(unsigned i, double v) {
    if (!std::isfinite(v)) return false;
    if (i == Metres) return v >= 1 && v <= 100;
    if (i == Turns) {
      const double thousandths = v * 1000;
      return v >= 0.01 && v <= 1000000 &&
          std::abs(thousandths - std::round(thousandths)) <= 1e-6;
    }
    if (i == Speed) return v == 1 || v == 2 || v == 5 || v == 7.5 || v == 10 || v == 15 || v == 20 || v == 25;
    if (i == TicksM1 || i == TicksM2) return v >= 1 && v <= 1000000;
    if (std::floor(v) != v) return false;
    switch (i) {
      case Motors: return v >= 1 && v <= 3;
      case Units: return v >= 0 && v <= 2;
      case SettingsOpen: case EncoderOpen: case Bench: case BenchBalance: case BenchMismatch: case BenchOpenLoop: return v == 0 || v == 1;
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
