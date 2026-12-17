#pragma once
#include <cstdint>

namespace bldc {
class EndpointProgress {
 public:
  void reset(){active_=false;}
  void begin(int64_t ticks){active_=true;startTicks_=ticks;}
  bool active() const {return active_;}
  int64_t travel(int64_t ticks) const {return ticks-startTicks_;}
 private:
  bool active_=false;
  int64_t startTicks_=0;
};
}
