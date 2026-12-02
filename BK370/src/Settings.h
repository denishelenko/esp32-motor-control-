#pragma once
#include <stdint.h>
#include <initializer_list>
#include "MainOtaSettings.h"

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
constexpr float MotorOverCurrentTripA = 8.0f; // Total current through this INA226, not per motor.
constexpr float MinMotorOverCurrentTripA = 0.5f, MaxMotorOverCurrentTripA = 8.0f;
constexpr uint32_t OverCurrentHoldMs = 1000, OverCurrentAlertMs = 50000;
// True when the motor supply is wired directly to the 3S battery through the shunt.
constexpr bool InaMeasuresBatteryFeed = true;  // Set false if a regulator holds the motor rail at 12 V.
constexpr uint16_t EmptyMv = 10000, FullMv = 12400;
constexpr uint16_t CutoffMv = EmptyMv + (FullMv - EmptyMv + 9) / 10;
constexpr uint16_t RecoveryMv = CutoffMv + 260;
constexpr uint8_t Channel = 6;
#ifndef MC_OTA_PASSWORD
#define MC_OTA_PASSWORD ""
#endif
constexpr char OtaPassword[] = MC_OTA_PASSWORD;
constexpr char SSID[] = MC_AP_SSID;
constexpr char RemoteSSID[] = MC_AP_SSID "-Remote";
constexpr char Password[] = MC_WIFI_PASSWORD;
static_assert(sizeof(Password) >= 9 && sizeof(Password) <= 64, "Set MC_WIFI_PASSWORD (8–63 chars) in secrets.local.h");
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
constexpr uint8_t DefaultSpeedPreset = uint8_t(DefaultSpeedKmh);
constexpr bool speedPreset(int code) { return code == 1 || code == 2 || code == 5 || code == 75 || code == 10 || code == 15 || code == 20 || code == 25; }
constexpr float presetKmh(uint8_t code) { return code == 75 ? 7.5f : float(code); }
inline int presetCode(float kmh) {
  for (uint8_t code : {uint8_t(1), uint8_t(2), uint8_t(5), uint8_t(75), uint8_t(10), uint8_t(15), uint8_t(20), uint8_t(25)})
    if (kmh == presetKmh(code)) return code;
  return -1;
}
// Initial estimate of the duty needed to overcome drivetrain friction.
constexpr uint8_t CalibratedStartPwmPercent[2] = {35, 35};
constexpr uint8_t CalibratedApproachPwmPercent[2] = {25, 25};
// Hardware output ceiling; independent of the requested speed. Validate on a bench first.
#ifndef BK370_DRIVER_PWM_CEILING_PERCENT
#define BK370_DRIVER_PWM_CEILING_PERCENT 35
#endif
constexpr uint8_t DriverPwmCeilingPercent = BK370_DRIVER_PWM_CEILING_PERCENT;
static_assert(DriverPwmCeilingPercent>=5 && DriverPwmCeilingPercent<=100, "Invalid driver ceiling");
constexpr uint8_t DefaultMaxPwmPercent = DriverPwmCeilingPercent;
constexpr float DriverDutyRisePerSecond = .50f;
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
constexpr uint32_t RampDownMs = 450;
constexpr uint8_t DefaultStartSpeedDkmh = 20, DefaultFinishSpeedDkmh = 10;
constexpr uint8_t MinProfileSpeedDkmh = 5, MaxProfileSpeedDkmh = 50;
constexpr uint8_t DefaultDecelDm = 15, MinDecelDm = 5, MaxDecelDm = 100;
constexpr float FinalBrakeM = 0.015f;
constexpr float TargetToleranceM = 0.01f;
constexpr float ProgramOvershootToleranceM = 0.05f;
constexpr float FinalCreepMps = 0.10f;
constexpr float FinalApproachMaxMps = 0.30f;
constexpr uint32_t BrakeQuietMs = 200, FinalApproachTimeoutMs = 5000;
static_assert(MinDecelDm <= DefaultDecelDm && DefaultDecelDm <= MaxDecelDm);
static_assert(MinDecelDm / 10.0f > FinalBrakeM &&
              FinalBrakeM > TargetToleranceM && TargetToleranceM > 0);
}
