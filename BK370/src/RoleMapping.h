#pragma once
#include <cstdint>

namespace bk370 {
#ifdef BK370_DEDICATED_MAIN
constexpr bool DedicatedMain = true;
#else
constexpr bool DedicatedMain = false;
#endif
#ifdef BK370_CARRIAGE_NODE
constexpr uint8_t DedicatedNode = BK370_CARRIAGE_NODE;
static_assert(DedicatedNode==1 || DedicatedNode==2,"Dedicated node must be K1 or K2");
#else
constexpr uint8_t DedicatedNode = 0;
#endif
constexpr bool DedicatedNetwork = DedicatedMain || DedicatedNode!=0;
static_assert(!(DedicatedMain && DedicatedNode),"MAIN cannot also be a carriage");

#ifdef BK370_SWAP_ROLES
constexpr bool SwapCarriageRoles = true;
#else
constexpr bool SwapCarriageRoles = false;
#endif

// Hardware identity is independent of the logical K1/K2 role.
constexpr bool physicalCarriage2(bool logical2,bool swapped=SwapCarriageRoles) {
  return logical2 != swapped;
}
constexpr uint8_t physicalNumber(bool logical2,bool swapped=SwapCarriageRoles) {
  return physicalCarriage2(logical2,swapped)?2:1;
}
constexpr uint8_t rolePairBit(bool swapped=SwapCarriageRoles) {return swapped?8:0;}
}
