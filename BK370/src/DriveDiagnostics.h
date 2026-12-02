#pragma once
#include <cstdint>

namespace bk370 {
// Advisory only. Never delays or clears a motor fault.
class DriveDiagnostics {
 public:
  void reset() { candidate_=0; warned_=false; }
  unsigned update(uint32_t now, int sign, const int16_t* pwm, float v1, float v2) {
    const float v[2]={sign*v1,sign*v2};
    unsigned candidate=0;
    for (unsigned i=0;i<2;++i)
      if (sign*pwm[i]>0 && v[i]>=-.015f && v[i]<=.015f && v[1-i]>.05f) candidate=i+1;
    if (!candidate) { reset(); return 0; }
    if (candidate!=candidate_) { candidate_=candidate; since_=now; warned_=false; }
    if (!warned_ && now-since_>=250) { warned_=true; return candidate_; }
    return 0;
  }
 private:
  unsigned candidate_=0;
  uint32_t since_=0;
  bool warned_=false;
};
}
