#pragma once
#include <stdint.h>

namespace bk370 {
class MotorFeedbackCheck {
 public:
  void update(int duty, int64_t count, uint32_t now) {
    const int8_t direction = (duty > 0) - (duty < 0);
    if (direction == direction_) return;
    direction_ = direction;
    since_ = now;
    count_ = count;
    interval_ = 1000;
  }
  bool sample(int64_t count, uint32_t now, int64_t &progress) {
    if (!direction_ || now - since_ < interval_) return false;
    progress = direction_ * (count - count_);
    since_ = now;
    count_ = count;
    interval_ = 500;
    return true;
  }
 private:
  int8_t direction_ = 0;
  uint32_t since_ = 0, interval_ = 1000;
  int64_t count_ = 0;
};

}
