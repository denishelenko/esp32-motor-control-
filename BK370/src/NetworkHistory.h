#pragma once
#include <stdint.h>
#include <stddef.h>
namespace bk370 {
struct NetworkPoint {
 uint32_t at, wifiDrops, gotIp, wsOpen, wsClose, leaseTimeout, reason, loopGap, broadcastGap, heap, remoteAge;
 int16_t wifiRssi, radioRssi;
 uint16_t clients;
 uint8_t wifiUp, radioUp;
};
template<size_t N> class NetworkHistory {
 NetworkPoint data_[N]{};
 uint32_t end_=0;
 public:
 void push(const NetworkPoint &p){data_[end_%N]=p; ++end_;}
 uint32_t end() const {return end_;}
 uint32_t begin() const {return end_>N?end_-N:0;}
 const NetworkPoint &at(uint32_t i) const {return data_[i%N];}
};
}
