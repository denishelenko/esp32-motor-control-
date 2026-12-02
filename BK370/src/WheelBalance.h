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
  void updateLinear(float mps1, float mps2, float seconds, float limit) {
    if (seconds <= 0) return;
    seconds = std::min(seconds, .1f);
    limit = std::clamp(limit, .05f, .5f);
    // Do not suppress balance during startup or a single-wheel stall.
    filteredLinear_ += seconds/(.06f+seconds)*(mps1-mps2-filteredLinear_);
    const float error=filteredLinear_-std::clamp(filteredLinear_,-.015f,.015f);
    if (error*trim_<0) integral_=trim_=0;
    // Avoid winding up against a stationary wheel. Feedback protection remains active.
    if (std::min(mps1,mps2)>.015f) integral_=std::clamp(integral_+.8f*error*seconds,-limit,limit);
    else integral_=0;
    if (std::fabs(error)<.001f) integral_*=std::max(0.f,1.f-4.f*seconds);
    const float requested=std::clamp(1.5f*error+integral_,-limit,limit);
    const float step=1.5f*seconds;
    trim_=std::clamp(trim_+std::clamp(requested-trim_,-step,step),-limit,limit);
  }
  float correction(unsigned motor,float progressDifference,float limit) const {
    const float lead=motor==0 ? progressDifference : -progressDifference;
    if (trim(1-motor)>0) return 0;
    return std::min(limit,std::max(trim(motor),std::clamp(lead*2.f,0.f,.18f)));
  }
  float trim(unsigned motor) const { return std::max(0.0f, motor == 0 ? trim_ : -trim_); }

 private:
  static constexpr float MaxTrim = 0.5f;
  float filteredDifference_ = 0, filteredLinear_ = 0, integral_ = 0, trim_ = 0;
};

}  // namespace bk370
