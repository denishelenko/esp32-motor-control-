#pragma once
#include <cstdint>

namespace bk370 {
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
