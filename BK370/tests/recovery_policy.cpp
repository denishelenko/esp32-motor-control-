#include "../src/RecoveryPolicy.h"
#include <cassert>
using namespace bk370;
int main(){
  assert(endpointCanWarn(0,true,true,true,false));
  assert(endpointCanWarn(3,true,true,true,true));
  assert(!endpointCanWarn(1,true,true,true,true));
  assert(!endpointCanWarn(2,true,true,true,true));
  assert(!endpointCanWarn(3,true,true,true,false));
  assert(!endpointCanWarn(0,false,true,true,true));
  assert(!endpointCanWarn(0,true,false,true,true));
  assert(!endpointCanWarn(0,true,true,false,true));
  assert(nextRecoverySerial(0)==1);
  assert(nextRecoverySerial(RecoverySerialMask)==1);
  assert((RecoveryWarning|RecoveryReset|RecoveryCentre|RecoveryReady|RecoveryPrepare|RecoveryPower)&RecoveryWarning);
}
