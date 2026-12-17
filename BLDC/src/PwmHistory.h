#pragma once
#include <stdint.h>

namespace bldc {
struct PwmPoint {
  uint32_t at;
  int16_t m1, m2;
  uint8_t carriage, fault, faultMotor;
  int16_t actual, requested, profile;
  bool speedValid;
};

// Bounded history, independent of INA226 and browser sessions.
template<uint32_t Capacity>
class PwmHistory {
 public:
  void record(uint32_t now, uint8_t carriage, int16_t m1, int16_t m2,
              uint8_t fault, uint8_t faultMotor, int16_t actual=0, int16_t requested=0, int16_t profile=0,bool speedValid=false) {
    points_[end_ % Capacity] = {now, m1, m2, carriage, fault, faultMotor,actual,requested,profile,speedValid};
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
