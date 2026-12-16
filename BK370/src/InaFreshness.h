#pragma once
#include <atomic>
#include <cstdint>

namespace bk370 {
// Independent freshness: missing voltage must not hide an overcurrent.
class InaFreshness {
 public:
  static constexpr uint32_t CurrentMaxAgeMs=40, BusGraceMs=250, BusNormalMs=150;
  void observeBus(uint32_t now,bool readOk,bool inRange) {
    if(!readOk)return;
    rejected_.store(!inRange,std::memory_order_release);
    if(inRange){busAt_.store(now,std::memory_order_release);busSeen_.store(true,std::memory_order_release);}
  }
  void observeCurrent(uint32_t now,bool valid) {
    if(valid){currentAt_.store(now,std::memory_order_release);currentSeen_.store(true,std::memory_order_release);}
  }
  static uint32_t age(uint32_t now,uint32_t at) {
    const uint32_t dt=now-at;
    return int32_t(dt)<0?0:dt;
  }
  uint32_t currentAge(uint32_t now) const {
    return currentSeen_.load(std::memory_order_acquire)?age(now,currentAt_.load(std::memory_order_acquire)):UINT32_MAX;
  }
  uint32_t busAge(uint32_t now) const {
    return busSeen_.load(std::memory_order_acquire)?age(now,busAt_.load(std::memory_order_acquire)):UINT32_MAX;
  }
  bool currentFresh(uint32_t now) const {return currentAge(now)<=CurrentMaxAgeMs;}
  bool busFresh(uint32_t now,bool grace) const {
    return !rejected_.load(std::memory_order_acquire)&&busAge(now)<=(grace?BusGraceMs:BusNormalMs);
  }
  bool permits(uint32_t now,bool batchValid,bool grace,bool protectionClear) const {
    return protectionClear&&currentFresh(now)&&busFresh(now,grace)&&(batchValid||grace);
  }
 private:
  std::atomic<uint32_t> currentAt_{0},busAt_{0};
  std::atomic<bool> currentSeen_{false},busSeen_{false},rejected_{false};
};
}
