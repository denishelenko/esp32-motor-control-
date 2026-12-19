#pragma once
#include <stdint.h>
#if __has_include("../bldc.local.h")
#include "../bldc.local.h"
#endif
// Optional service lock; motion always requires a valid encoder and safety permit.
#ifndef BLDC_ENABLE_MOTION
#define BLDC_ENABLE_MOTION 1
#endif
#ifndef BLDC_ENCODER_DIAMETER_MM
#define BLDC_ENCODER_DIAMETER_MM 22.f
#endif
#ifndef BLDC_ENCODER_COUNTS_PER_TURN
#define BLDC_ENCODER_COUNTS_PER_TURN 100.f
#endif
// ESP-NOW is opt-in. Local Wi-Fi needs no fixed MAC.
#ifndef BLDC_ENABLE_RADIO
#define BLDC_ENABLE_RADIO 0
#endif
// Count one rising edge of A per encoder period.
#ifndef BLDC_ENCODER_DECODE_X4
#define BLDC_ENCODER_DECODE_X4 false
#endif
// Keep disabled until both NC switches are connected and tested.
#ifndef BLDC_ENABLE_LIMIT_SWITCHES
#define BLDC_ENABLE_LIMIT_SWITCHES 0
#endif
constexpr uint8_t BLDC_LIMIT_LEFT_PIN=18, BLDC_LIMIT_RIGHT_PIN=21;
#ifndef BLDC_ENCODER_REVERSE
#define BLDC_ENCODER_REVERSE false
#endif
#ifndef BLDC_M1_REVERSE
#define BLDC_M1_REVERSE false
#endif
#ifndef BLDC_M2_REVERSE
#define BLDC_M2_REVERSE true
#endif
#ifndef BLDC_MAX_DUTY_PERCENT
#define BLDC_MAX_DUTY_PERCENT 100
#endif
// Initial UI ceiling; 100% is DShot 1000, not ESC full range.
#ifndef BLDC_DEFAULT_DUTY_PERCENT
#define BLDC_DEFAULT_DUTY_PERCENT 80
#endif
static_assert(BLDC_DEFAULT_DUTY_PERCENT>=1 && BLDC_DEFAULT_DUTY_PERCENT<=100);
#ifndef BLDC_BATTERY_CELLS
#define BLDC_BATTERY_CELLS 6
#endif
static_assert(BLDC_BATTERY_CELLS==3 || BLDC_BATTERY_CELLS==6);
#ifndef BLDC_CUTOFF_MV
#define BLDC_CUTOFF_MV (3000 * BLDC_BATTERY_CELLS)
#endif
#ifndef BLDC_RECOVERY_MV
#define BLDC_RECOVERY_MV (3100 * BLDC_BATTERY_CELLS)
#endif
#ifndef BLDC_SHUTDOWN_MV
#define BLDC_SHUTDOWN_MV (2900 * BLDC_BATTERY_CELLS)
#endif
static_assert(BLDC_MAX_DUTY_PERCENT>0 && BLDC_MAX_DUTY_PERCENT<=100);
static_assert(BLDC_ENCODER_DIAMETER_MM>0 && BLDC_ENCODER_COUNTS_PER_TURN>0);
