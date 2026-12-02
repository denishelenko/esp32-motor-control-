#pragma once
#include <cmath>
namespace bk370 {
// Draft only. Not included or called by any firmware entry point.
// Inputs: independently verified centre-coordinate limits; never inferred from a stall.
struct TrackCalibrationResult { float centre, left, right, availableLength; };
inline bool planCalibratedTrack(float left,float right,float reserve,float requestedLength,TrackCalibrationResult& result) {
  if (!std::isfinite(left)||!std::isfinite(right)||!std::isfinite(reserve)||!std::isfinite(requestedLength)||
      reserve<.15f||right<=left||requestedLength<0) return false;
  const float length=right-left-2*reserve;
  if (length<=0 || requestedLength>length+.0001f) return false;
  const float centre=left+(right-left)*.5f;
  const float use=requestedLength>0 ? requestedLength : length;
  result={centre,centre-use*.5f,centre+use*.5f,length};
  return true;
}
}
