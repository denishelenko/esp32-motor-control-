#pragma once
#include "MotionTuning.h"

namespace bldc {
enum class Direction : int8_t { Left = -1, Right = 1 };
enum class Mode : uint8_t { Idle, Target, Program, Jog, Timed, Survey, Park, WheelTest };
enum class Op : uint8_t { Stop, Speed, Target, Program, Servo, Jog, Timed, Zero, Reset, Start, Idle, Abort, MotorStop, LightTest, Survey, ClearReference, Park, PwmLimit, SpeedProfile, ServoTiming, TrackLength, CurrentLimit, WheelTest, SharedSetup, PairArm, PairMove, PairServo, PairDisarm, PairRecover, ServoAngles };
enum class LightTest : uint8_t { Off, Red, Green, Strobe };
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
  float position = 0, target = 0, fromReference = 0, wheelPosition[2]{};
  int32_t count[2]{};
  int16_t pwm[2]{};
  float countsPerSecond[2]{}, wheelMps[2]{}, maxMps = 0;
  int16_t targetCentiKmh = 0;
  uint16_t mv = 0;
  float amps = 0;
  InaPeaks inaPeaks;
  bool currentValid = false, hasIna226 = false, overCurrent = false;
  float tripAmps = 0, currentLimitA = MotorOverCurrentTripA;
  uint32_t remainingMs = 0;
  Mode mode = Mode::Idle;
  LightTest lightTest = LightTest::Off;
  uint8_t speed = DefaultSpeedPreset, program = 1, servoTarget = 0, servoSelected = 90, servoClosed = 0;
  uint8_t servoOpenTicks = ServoOpenDwellMs / 100, servoClosedTicks = ServoClosedDwellMs / 100;
  MotorFault fault = MotorFault::None;
  uint8_t faultMotor = 0, maxPwm = DefaultMaxPwmPercent;
  uint8_t startSpeedDkmh = DefaultStartSpeedDkmh, finishSpeedDkmh = DefaultFinishSpeedDkmh;
  uint8_t decelDm = DefaultDecelDm;
  MotionTuning tuning{};
  bool ready = false, powered = false, locked = false, centered = false, calibrated = false, servo = false, surveyed = false, atOuterMark = false, parked = false, canZero = false;
};

}
