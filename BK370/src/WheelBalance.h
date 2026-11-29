#pragma once
#include <algorithm>
#include <cmath>

namespace bk370 {

class WheelBalance {
 public:
  void reset() { filteredDifference_ = integral_ = trim_ = 0; }

  void update(float rpm1, float rpm2, float seconds) {
    // Let the drive and its feedback check handle a motor that has not started.
    if (std::min(rpm1, rpm2) < 5.0f) { reset(); return; }
    seconds = std::min(seconds, 0.1f);
    filteredDifference_ += seconds / (0.04f + seconds) * (rpm1 - rpm2 - filteredDifference_);
    const float error = filteredDifference_ - std::clamp(filteredDifference_, -4.0f, 4.0f);

    // When the faster wheel changes, release the previous wheel before trimming the other.
    if (error * trim_ < 0) integral_ = trim_ = 0;
    integral_ = std::clamp(integral_ + 0.012f * error * seconds, -MaxTrim, MaxTrim);
    const float requested = std::clamp(0.008f * error + integral_, -MaxTrim, MaxTrim);
    const float step = 0.9f * seconds;
    trim_ += std::clamp(requested - trim_, -step, step);
  }

  float trim(unsigned motor) const { return std::max(0.0f, motor == 0 ? trim_ : -trim_); }

 private:
  static constexpr float MaxTrim = 0.5f;
  float filteredDifference_ = 0, integral_ = 0, trim_ = 0;
};

}  // namespace bk370
