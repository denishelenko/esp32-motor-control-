#pragma once
#include <stdint.h>
#include <initializer_list>
#include "MainOtaSettings.h"
#include "RuntimeSharedGeometry.h"
#include "RoleMapping.h"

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
    {1, 2, 5, 4, false, false, 0, 1.0f, 0, WheelCircumferenceMm, 0},  // M1A, M1B, encoder A, B
    {42, 41, 7, 6, false, false, 0, 1.0f, 0, WheelCircumferenceMm, 0}  // M2A, M2B, encoder A, B
};
constexpr const MotorSettings (&motorSettingsFor(bool carriage2))[2] {
  return carriage2 ? Carriage2Motors : Motors;
}
constexpr double NominalCountsPerWheel = 11.0 * 9.3 * 4.0;
constexpr float NominalWheelRpm = 1452.0f;
constexpr uint8_t ServoPin = 21, StrobePin = 16;

#if defined(BK370_SWAP_ROLES) && (defined(BK_MIXED_GAN) || defined(BK_SHARED_CABLE) || (BK_ROLE != 1 && BK_ROLE != 2))
#error Swapped roles require the normal two-BK370 firmware
#endif
#if (defined(BK370_CARRIAGE_NODE) && BK370_CARRIAGE_NODE == 2) || \
    (!defined(BK370_CARRIAGE_NODE) && ((BK_ROLE == 2 && !defined(BK370_SWAP_ROLES)) || (BK_ROLE == 1 && defined(BK370_SWAP_ROLES))))
constexpr uint8_t GreenPin = 18, RedPin = 17;
#else
constexpr uint8_t GreenPin = 17, RedPin = 18;
#endif
constexpr uint16_t ServoTravel90Ms = 350;
constexpr uint16_t ServoOpenDwellMs = 1200;
constexpr uint16_t ServoClosedDwellMs = 2000;
constexpr uint16_t MinServoDwellMs = 100, MaxServoDwellMs = 10000;
constexpr uint8_t SdaPin = 8, SclPin = 9, InaAddress = 0x40;
constexpr float ShuntOhms = 0.010f; // R010. Verify the installed shunt.
constexpr float MotorOverCurrentTripA = 8.192f; // Total current through this INA226, not per motor.
constexpr float MinMotorOverCurrentTripA = 0.5f, MaxMotorOverCurrentTripA = 8.192f;
constexpr uint32_t OverCurrentConfirmMs = 500;
constexpr uint32_t MinOverCurrentConfirmMs = 500, MaxOverCurrentConfirmMs = 10000;
constexpr uint32_t HighCurrentGuardUa = 6000000U, HighCurrentGuardMs = 3000U;
constexpr uint32_t OverCurrentHoldMs = 1000, OverCurrentRecoveryMs = 500;
// True when the motor supply is wired directly to the 3S battery through the shunt.
constexpr bool InaMeasuresBatteryFeed = true;  // Set false if a regulator holds the motor rail at 12 V.
// Software undervoltage policy; hardware BMS remains mandatory.
constexpr bool EnableBatteryVoltageProtection = false;
constexpr uint16_t EmptyMv = 9600, FullMv = 12400;
constexpr uint16_t CutoffMv = 10000, LowBatteryMv = 10000, RecoveryMv = 10200;
constexpr uint16_t ShutdownMv = 9600;
constexpr uint32_t BatteryCutoffConfirmMs = 2000, BatteryShutdownConfirmMs = 1000;
static_assert(ShutdownMv < CutoffMv && CutoffMv <= RecoveryMv, "Battery thresholds must be ordered");
constexpr uint32_t BatteryRecoveryMs = 2000;
constexpr float LowBatteryMaxKmh = 5.f;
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
constexpr uint8_t MainMac[6] = {0x7C, 0x4F, 0xAD, 0x21, 0xDD, 0x44};
constexpr uint8_t RemoteMac[6] = {0xCC, 0x68, 0xC7, 0x83, 0xBB, 0xA0};
constexpr const uint8_t* roleMac(bool logical2) {
  return physicalCarriage2(logical2)?RemoteMac:MainMac;
}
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
constexpr float SharedJogMaxMps = 5.f / 3.6f;
constexpr float ManualJogMaxMps = 5.f / 3.6f;
constexpr float UnreferencedJogMaxMps = 0.30f;
constexpr uint32_t ParkIdleDelayMs = 5 * 60 * 1000;
constexpr float ParkToleranceM = 0.005f;
constexpr uint8_t ParkCorrectionLimit = 3;
constexpr float DefaultSpeedKmh = 5.0f;
constexpr uint8_t DefaultSpeedPreset = uint8_t(DefaultSpeedKmh);
constexpr bool speedPreset(int code) { return code == 5 || code == 75 || code == 10 || code == 15 || code == 20; }
constexpr float presetKmh(uint8_t code) { return code == 75 ? 7.5f : float(code); }
inline int presetCode(float kmh) {
  for (uint8_t code : {uint8_t(5), uint8_t(75), uint8_t(10), uint8_t(15), uint8_t(20)})
    if (kmh == presetKmh(code)) return code;
  return -1;
}
// Full output range only with INA226 protection.
constexpr uint8_t DriverPwmCeilingPercent = 100;
constexpr uint8_t UnmonitoredPwmCeilingPercent = 35;
constexpr uint8_t DefaultMaxPwmPercent = DriverPwmCeilingPercent;
constexpr float DriverDutyRisePerSecond = .50f;
constexpr float ManualJogDutyRisePerSecond = 1.f;
constexpr float TravelDutyRisePerSecond = 1.5f;
constexpr float SpeedKp = 0.045f;
constexpr float SpeedKi = 0.12f;
constexpr uint32_t RampDownMs = 450;
constexpr uint8_t DefaultStartSpeedDkmh = 20, DefaultFinishSpeedDkmh = 20;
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
