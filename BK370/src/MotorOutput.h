#pragma once
#include <stdint.h>
#include "Settings.h"

namespace bk370 {
// Both inputs are explicitly cleared at zero. Never drive both legs.
template<class Write>
bool writeDirectionalPwm(const MotorSettings &cfg, int duty, Write write) {
  const int physical = cfg.reverseMotor ? -duty : duty;
  if (!physical) {
    const bool a = write(cfg.pwmA, 0);
    const bool b = write(cfg.pwmB, 0);
    return a && b;
  }
  if (physical > 0) return write(cfg.pwmB, 0) && write(cfg.pwmA, physical);
  return write(cfg.pwmA, 0) && write(cfg.pwmB, -physical);
}
}
