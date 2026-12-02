#pragma once
#include <stdint.h>

namespace bk370 {
struct PwmPoint {
  uint32_t at;
  int16_t m1, m2;
  uint8_t carriage, fault, faultMotor;
  int16_t speed1, speed2, targetSpeed;
  bool speedValid;
};

// Bounded history, independent of INA226 and browser sessions.
template<uint32_t Capacity>
class PwmHistory {
 public:
  void record(uint32_t now, uint8_t carriage, int16_t m1, int16_t m2,
              uint8_t fault, uint8_t faultMotor, int16_t speed1=0, int16_t speed2=0, int16_t targetSpeed=0,bool speedValid=false) {
    points_[end_ % Capacity] = {now, m1, m2, carriage, fault, faultMotor,speed1,speed2,targetSpeed,speedValid};
    ++end_;
  }
  uint32_t end() const { return end_; }
  uint32_t oldest() const { return end_ > Capacity ? end_ - Capacity : 0; }
  uint32_t resume(uint32_t cursor) const {
    return cursor < oldest() || cursor > end_ ? oldest() : cursor;
  }
  const PwmPoint &at(uint32_t cursor) const { return points_[cursor % Capacity]; }
 private:
  PwmPoint points_[Capacity]{};
  uint32_t end_ = 0;
};
}
