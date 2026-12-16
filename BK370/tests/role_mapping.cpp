#include "../src/RoleMapping.h"
using namespace bk370;
static_assert(physicalNumber(false,false)==1);
static_assert(physicalNumber(true,false)==2);
static_assert(physicalNumber(false,true)==2);
static_assert(physicalNumber(true,true)==1);
static_assert(rolePairBit(false)==0 && rolePairBit(true)==8);
static_assert(physicalNumber(false)==(SwapCarriageRoles?2:1));
static_assert(physicalNumber(true)==(SwapCarriageRoles?1:2));
int main(){}
