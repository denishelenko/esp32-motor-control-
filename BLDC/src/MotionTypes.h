#pragma once
#include "MotionTuning.h"

namespace bldc {
enum class Direction : int8_t { Left = -1, Right = 1 };
// Retired wire IDs: mode 4/7 and operation 6/13/17/22.
enum class Mode : uint8_t { Idle, Target, Program, Jog, Survey=5, Park };
enum class Op : uint8_t { Stop, Speed, Target, Program, Servo, Jog, Zero=7, Reset, Start, Idle, Abort, MotorStop, Survey=14, ClearReference, Park, SpeedProfile=18, ServoTiming, TrackLength, CurrentLimit, SharedSetup=23, PairArm, PairMove, PairServo, PairDisarm, PairRecover, ServoAngles };
static_assert(uint8_t(Op::ServoAngles)==29 && uint8_t(Mode::Park)==6);
struct Command {
  Op op = Op::Idle;
  int8_t direction = 0;
  uint8_t speed = DefaultSpeedPreset, value = 0;
  uint8_t servoClosed = 0, servoOpen = 90;
  uint8_t servoOpenTicks = ServoOpenDwellMs / 100, servoClosedTicks = ServoClosedDwellMs / 100;
  uint32_t duration = 0;
  float metres = 0;
  MotionTuning tuning{};
};

inline float nextProgramTarget(uint8_t program, float position, float low, float high, float distanceScale) {
  if (program == 1) return position >= high - 0.1f ? low : high;
  const float distance = (program == 3 ? random(60, 141) / 10.0f : random(40, 71) / 10.0f) * distanceScale;
  float step = random(2) ? distance : -distance;
  if (position + step < low || position + step > high) step = -step;
  // A 14 m manoeuvre may not fit from the centre; use the available rail on that side.
  if (program == 3 && (position + step < low || position + step > high))
    step = high - position >= position - low ? min(distance, high - position) : -min(distance, position - low);
  return constrain(position + step, low, high);
}

struct Status {
#ifdef BLDC_MIXED_GAN
  float estimatedTravelLimit = 0;
#endif
  float position = 0, target = 0;
  // Preserve offsets of the existing radio packet.
  float reservedDistance = 0, leftAxle = 0, rightAxle = 0;
  int32_t centreCount = 0, reservedCount = 0;
  int16_t pwm[2]{}; // Both ESC slots are checked on incoming frames.
  float centreCps = 0, reservedCps = 0, centreMps = 0, reservedMps = 0, maxMps = 0;
  int16_t targetCentiKmh = 0;
  uint16_t mv = 0;
  float amps = 0;
  InaPeaks inaPeaks;
  bool currentValid = false, hasIna226 = false, overCurrent = false;
  float tripAmps = 0, currentLimitA = MotorOverCurrentTripA;
  uint32_t remainingMs = 0;
  Mode mode = Mode::Idle;
  uint8_t lightState = 0;
  uint8_t speed = DefaultSpeedPreset, program = 1, servoTarget = 0, servoSelected = 90, servoClosed = 0;
  uint8_t servoOpenTicks = ServoOpenDwellMs / 100, servoClosedTicks = ServoClosedDwellMs / 100;
  MotorFault fault = MotorFault::None;
  uint8_t reservedMotor = 0, maxPwm = DefaultMaxPwmPercent;
  uint8_t startSpeedDkmh = DefaultStartSpeedDkmh, finishSpeedDkmh = DefaultFinishSpeedDkmh;
  uint8_t decelDm = DefaultDecelDm;
  MotionTuning tuning{};
  bool ready = false, powered = false, locked = false, centered = false, calibrated = false, servo = false, surveyed = false, atOuterMark = false, parked = false, canZero = false;
};

}
