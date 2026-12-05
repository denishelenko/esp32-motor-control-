#pragma once
#include <algorithm>
#include <cmath>

namespace bk370 {

// Limit the leading wheel even when both PI outputs are slew-limited.
inline float leadingDutyCeiling(float signedLead,unsigned motor,float otherDuty,float rise,float ceiling) {
  if(!std::isfinite(signedLead)||!std::isfinite(otherDuty)||!std::isfinite(rise))return 0.f;
  const float lead=motor==0?signedLead:-signedLead;
  if(lead<=.010f)return ceiling;
  const float blend=std::clamp((lead-.010f)/.030f,0.f,1.f);
  const float ratio=1.f-.65f*blend;
  return std::min(ceiling,std::max(0.f,otherDuty+rise)*ratio);
}
class WheelBalance {
 public:
  static constexpr float PositionDeadbandM = .002f;
  static constexpr float SpeedDeadbandMps = .015f;
  void reset() {
    filteredDifference_ = filteredLinear_ = integral_ = trim_ = 0;
    resetSaturation();
  }
  void resetSaturation() {
    for (unsigned i=0;i<2;++i) {
      filteredSpeed_[i]=saturationTime_[i]=0;
      saturated_[i]=false;
    }
    saturationReference_=-1;
  }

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
  void updateLinear(float mps1, float mps2, float seconds, float limit, float progressDifference=0.f, float positionDeadband=PositionDeadbandM,float positionGain=2.f) {
    if (seconds <= 0) return;
    seconds = std::min(seconds, .1f);
    limit = std::clamp(limit, .05f, .5f);
    // Do not suppress balance during startup or a single-wheel stall.
    filteredLinear_ += seconds/(.06f+seconds)*(mps1-mps2-filteredLinear_);
    const float error=filteredLinear_-std::clamp(filteredLinear_,-SpeedDeadbandMps,SpeedDeadbandMps);
    // Per-wheel PI learns the steady offset; balance only corrects live error.
    // Position feedback is signed and bounded; no encoder re-zeroing.
    positionDeadband=std::clamp(positionDeadband,0.f,.005f);
    const float positionError=progressDifference-std::clamp(progressDifference,-positionDeadband,positionDeadband);
    const float positionCorrection=std::clamp(positionGain*positionError,-.18f,.18f);
    const float requested=std::clamp(1.5f*error+positionCorrection,-limit,limit);
    const float step=1.5f*seconds;
    trim_=std::clamp(trim_+std::clamp(requested-trim_,-step,step),-limit,limit);
  }
  // Use the previous output of both wheels from the same sample.
  void updateSaturation(float mps1,float mps2,float duty1,float duty2,
                        float ceiling1,float ceiling2,float seconds) {
    if (seconds<=0) return;
    seconds=std::min(seconds,.1f);
    const float speed[2]={mps1,mps2}, duty[2]={duty1,duty2}, ceiling[2]={ceiling1,ceiling2};
    for (unsigned i=0;i<2;++i) {
      filteredSpeed_[i]+=seconds/(.10f+seconds)*(std::max(0.f,speed[i])-filteredSpeed_[i]);
      if (ceiling[i]<=0 || speed[i]<.10f || duty[i]<.95f*ceiling[i]) {
        saturated_[i]=false; saturationTime_[i]=0;
      } else if (duty[i]>=.99f*ceiling[i]) {
        saturationTime_[i]=std::min(.80f,saturationTime_[i]+seconds);
        if (saturationTime_[i]>=.15f) saturated_[i]=true;
      } else if (!saturated_[i]) saturationTime_[i]=0;
    }
    if (saturationReference_>=0 && !saturated_[saturationReference_]) saturationReference_=-1;
    if (saturationReference_<0) {
      if (saturated_[0] && saturated_[1]) saturationReference_=filteredSpeed_[0]<=filteredSpeed_[1]?0:1;
      else if (saturated_[0]) saturationReference_=0;
      else if (saturated_[1]) saturationReference_=1;
    } else {
      const int other=1-saturationReference_;
      if (saturated_[other] && saturationTime_[other]>=.60f &&
          filteredSpeed_[other]+.035f<filteredSpeed_[saturationReference_])
        saturationReference_=other;
    }
  }
  // Keep the limiting wheel's torque available. The other follows its measured speed.
  float reachableTarget(unsigned motor,float requested) const {
    if (saturationReference_<0) return requested;
    const unsigned reference=unsigned(saturationReference_);
    if (motor==reference) return requested;
    const float correction=trim(reference)-trim(motor);
    return std::clamp(filteredSpeed_[reference]+correction,0.f,requested);
  }
  float controlTrim(unsigned motor) const { return saturationReference_<0 ? trim(motor) : 0.f; }
  int saturationReference() const { return saturationReference_; }
  float trim(unsigned motor) const { return std::max(0.0f, motor == 0 ? trim_ : -trim_); }

 private:
  static constexpr float MaxTrim = 0.5f;
  float filteredDifference_ = 0, filteredLinear_ = 0, integral_ = 0, trim_ = 0;
  float filteredSpeed_[2]{}, saturationTime_[2]{};
  bool saturated_[2]{};
  int saturationReference_=-1;
};

}  // namespace bk370
