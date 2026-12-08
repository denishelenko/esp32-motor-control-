#pragma once
#include <stdint.h>

namespace bk370 {
constexpr uint16_t As5600ConfMask=0x3FFF,As5600PowerWatchdogMask=0x2003;
constexpr uint16_t as5600NormalConf(uint16_t conf) {
  return conf & As5600ConfMask & ~As5600PowerWatchdogMask;
}
constexpr bool as5600ConfVerified(uint16_t before,uint16_t after) {
  return (after&As5600ConfMask)==as5600NormalConf(before);
}
}
