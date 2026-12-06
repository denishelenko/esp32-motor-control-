#pragma once
#include <stdint.h>
namespace bk370 {
// Idle status only; timed commands retain the original remainingMs.
constexpr uint32_t RecoveryWarning=0x80000000u, RecoveryReset=0x40000000u,
  RecoveryCentre=0x20000000u, RecoveryReady=0x10000000u, RecoveryPrepare=0x08000000u,
  RecoveryPower=0x04000000u, RecoverySerialMask=0x03ffffffu;
constexpr bool endpointCanWarn(uint8_t missing,bool known,bool inBounds,bool agreeing,bool bothMoved) {
  return known&&inBounds&&agreeing&&(missing==0||(missing==3&&bothMoved));
}
constexpr uint32_t nextRecoverySerial(uint32_t old) {
  return (old&RecoverySerialMask)==RecoverySerialMask?1u:(old&RecoverySerialMask)+1u;
}
}
