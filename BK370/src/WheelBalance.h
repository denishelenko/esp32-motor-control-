#pragma once
#include <algorithm>
#include <cmath>

namespace bk370 {

class WheelBalance {
 public:
  void reset() { filteredDifference_ = filteredLinear_ = integral_ = trim_ = 0; }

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

  // Compare linear wheel speeds, not RPM (different rolling diameters).
  void updateLinear(float mps1, float mps2, float seconds, float limit, float progressDifference=0.f) {
    if (seconds <= 0) return;
    seconds = std::min(seconds, .1f);
    limit = std::clamp(limit, .05f, .5f);
    // Do not suppress balance during startup or a single-wheel stall.
    filteredLinear_ += seconds/(.06f+seconds)*(mps1-mps2-filteredLinear_);
    const float error=filteredLinear_-std::clamp(filteredLinear_,-.015f,.015f);
    // Per-wheel PI learns the steady offset; balance only corrects live error.
    // Position feedback is signed and bounded; no encoder re-zeroing.
    const float positionError=progressDifference-std::clamp(progressDifference,-.005f,.005f);
    const float positionCorrection=std::clamp(2.f*positionError,-.18f,.18f);
    const float requested=std::clamp(1.5f*error+positionCorrection,-limit,limit);
    const float step=1.5f*seconds;
    trim_=std::clamp(trim_+std::clamp(requested-trim_,-step,step),-limit,limit);
  }
  float trim(unsigned motor) const { return std::max(0.0f, motor == 0 ? trim_ : -trim_); }

 private:
  static constexpr float MaxTrim = 0.5f;
  float filteredDifference_ = 0, filteredLinear_ = 0, integral_ = 0, trim_ = 0;
};

}  // namespace bk370
