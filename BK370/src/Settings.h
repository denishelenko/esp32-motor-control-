#pragma once
#include <stdint.h>

namespace bk370 {
struct MotorSettings {
  uint8_t pwmA, pwmB, encoderA, encoderB;
  bool reverseMotor, reverseEncoder;
  float countsPerMeter;
  float dutyMultiplier;
  float maxCountsPerSecond;
  float wheelCircumferenceMm;
  double countsPerWheelTurn;

  constexpr float effectiveCountsPerMeter() const {
    if (countsPerMeter > 0) return countsPerMeter;
    if (wheelCircumferenceMm <= 0 || countsPerWheelTurn <= 0) return 0;
    return countsPerWheelTurn * 1000.0f / wheelCircumferenceMm;
  }
};
constexpr float WheelDiameterMm = 70.0f;
constexpr float WheelCircumferenceMm = WheelDiameterMm * 3.14159265358979323846f;
// Calibrated carriage 1. The single-carriage firmware also uses this table.
constexpr MotorSettings Motors[2] = {
    {1, 2, 5, 4, false, false, 0, 1.0f, 0, WheelCircumferenceMm, 0},  // M1A, M1B, encoder A, B
    {42, 41, 7, 6, false, true, 0, 1.0f, 0, WheelCircumferenceMm, 0}  // M2A, M2B, encoder A, B
};
// Initial values for carriage 2. Verify its wiring and encoder signs separately.
constexpr MotorSettings Carriage2Motors[2] = {
    {1, 2, 5, 4, false, true, 0, 1.0f, 0, WheelCircumferenceMm, 0},
    {42, 41, 7, 6, true, false, 0, 1.0f, 0, WheelCircumferenceMm, 0},
};
constexpr const MotorSettings (&motorSettingsFor(bool carriage2))[2] {
  return carriage2 ? Carriage2Motors : Motors;
}
constexpr double NominalCountsPerWheel = 11.0 * 9.3 * 4.0;
constexpr float NominalWheelRpm = 1452.0f;
constexpr uint8_t ServoPin = 21, StrobePin = 16, GreenPin = 17, RedPin = 18;
constexpr uint16_t ServoTravel90Ms = 350;
constexpr uint16_t ServoOpenDwellMs = 1200;
constexpr uint16_t ServoClosedDwellMs = 2000;
constexpr uint16_t MinServoDwellMs = 100, MaxServoDwellMs = 10000;
constexpr uint8_t SdaPin = 8, SclPin = 9, InaAddress = 0x40;
constexpr float ShuntOhms = 0.010f; // R010. Verify the installed shunt.
constexpr float MotorOverCurrentTripA = 5.4f; // Total current through this INA226, not per motor.
constexpr float MinMotorOverCurrentTripA = 0.5f, MaxMotorOverCurrentTripA = 8.0f;
constexpr uint32_t OverCurrentHoldMs = 1000, OverCurrentAlertMs = 50000;
// True when the motor supply is wired directly to the 3S battery through the shunt.
constexpr bool InaMeasuresBatteryFeed = true;  // Set false if a regulator holds the motor rail at 12 V.
constexpr uint16_t EmptyMv = 10000, FullMv = 12400;
constexpr uint16_t CutoffMv = EmptyMv + (FullMv - EmptyMv + 9) / 10;
constexpr uint16_t RecoveryMv = CutoffMv + 260;
constexpr uint8_t Channel = 6;
constexpr char HOME_WIFI_SSID[] = "";
constexpr char HOME_WIFI_PASSWORD[] = "";
#if __has_include("ota_settings.local.h")
#include "ota_settings.local.h"
#else
constexpr char OtaPassword[] = ""; // OTA stays disabled until the local password is set.
#endif
constexpr char SSID[] = "Motor-Control";
constexpr char Password[] = "motor8266";
// Enter the station MAC (printed on boot) of each board. Single ignores these.
constexpr uint8_t MainMac[6] = {};
constexpr uint8_t RemoteMac[6] = {};
constexpr float TrackHalfLengthM = 9.5f;
constexpr float MinTrackLengthM = 1.0f, MaxTrackLengthM = 100.0f;
constexpr float OuterWheelLimitM = 9.5f;
constexpr float SharedCableM = 2 * TrackHalfLengthM;
constexpr float SharedEdgeReserveM = 0.5f;
constexpr float SharedCenterGapM = 1.0f;
// Distance along the cable between the centres of the left and right wheels.
constexpr float WheelbaseMm = 283.161f;
constexpr bool Motor1OnRight = true;
constexpr float HalfWheelbaseM = WheelbaseMm / 2000.0f;
constexpr float LimitM = OuterWheelLimitM - HalfWheelbaseM;  // Carriage centre at the outer wheel limit.
constexpr float RailCommandToleranceM = 0.001f;  // JSON round trip of slider endpoints.
constexpr float RequestedSharedTravelM = 9.0f;
constexpr float SharedInnerM = SharedCenterGapM / 2 + HalfWheelbaseM;
constexpr float MaxSharedOuterM = SharedCableM / 2 - SharedEdgeReserveM - HalfWheelbaseM;
constexpr float SharedOuterM = SharedInnerM + RequestedSharedTravelM < MaxSharedOuterM ?
    SharedInnerM + RequestedSharedTravelM : MaxSharedOuterM;
static_assert(WheelbaseMm >= 0 && SharedOuterM > SharedInnerM &&
              OuterWheelLimitM <= TrackHalfLengthM, "Wheel limits must fit within the track");
constexpr float SharedOverrunM = 0.08f;
constexpr float SharedSurveyMps = 0.30f;
constexpr uint32_t ParkIdleDelayMs = 5 * 60 * 1000;
constexpr float ParkToleranceM = 0.005f;
constexpr uint8_t ParkCorrectionLimit = 3;
constexpr float DefaultSpeedKmh = 5.0f;
constexpr uint8_t SpeedByPercent = 0;
constexpr bool speedPreset(int kmh) { return kmh == 5 || kmh == 10 || kmh == 15 || kmh == 20; }
constexpr float DutyRisePerSec = 0.50f;
// Initial estimate of the duty needed to overcome drivetrain friction.
constexpr uint8_t CalibratedStartPwmPercent[2] = {35, 35};
constexpr uint8_t CalibratedApproachPwmPercent[2] = {25, 25};
constexpr uint8_t DefaultMaxPwmPercent = 35;
constexpr uint8_t MinDrivePercent = 5;
constexpr float drivePwmFraction(uint8_t percent) {
  return percent == 0 ? 0.0f : (MinDrivePercent + (100.0f - MinDrivePercent) * (percent - 1) / 99.0f) / 100.0f;
}
constexpr uint32_t StartBoostMs = 250;
constexpr float ApproachTurnsPerSecond = 1.0f;
constexpr float ApproachTurns = 0.25f;
constexpr float AccelTurnsPerSecondSquared = 8.0f;
constexpr float DecelTurnsPerSecondSquared = 5.0f;
constexpr float SpeedKp = 0.045f;
constexpr float SpeedKi = 0.12f;
constexpr uint32_t RampUpMs = 500, RampDownMs = 450;
constexpr uint8_t DefaultFinalPwmRampCm = 15;
constexpr uint8_t MinFinalPwmRampCm = 2, MaxFinalPwmRampCm = 100;
constexpr float FinalBrakeM = 0.015f;
constexpr float TargetToleranceM = 0.01f;
constexpr float ProgramOvershootToleranceM = 0.05f;
constexpr float ApproachMinScale = 0.12f;
constexpr float FinalCreepMps = 0.10f;
constexpr float FinalApproachMaxMps = 0.30f;
constexpr uint32_t BrakeQuietMs = 200, FinalApproachTimeoutMs = 5000;
static_assert(MinFinalPwmRampCm <= DefaultFinalPwmRampCm && DefaultFinalPwmRampCm <= MaxFinalPwmRampCm);
static_assert(MinFinalPwmRampCm / 100.0f > FinalBrakeM &&
              FinalBrakeM > TargetToleranceM && TargetToleranceM > 0);
static_assert(ApproachMinScale > 0 && ApproachMinScale < 1);
}
