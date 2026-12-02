#include "DeviceIdentity.h"
#include <cassert>
int main(){using namespace bk370; assert(loadDeviceName("motor-control")=="carriage-02"); assert(loadDeviceName("carriage-01")=="carriage-02"); Preferences::stored="first-name"; assert(loadDeviceName("motor-control")=="first-name"); assert(!validDeviceName("-x")); assert(!validDeviceName("bad.local")); assert(validDeviceName("carriage-02"));}
