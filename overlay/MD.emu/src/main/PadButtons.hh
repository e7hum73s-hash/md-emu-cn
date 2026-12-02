#pragma once
#include <cstdint>
// Merge the dedicated four-key chord with independent buttons. Releasing either
// source must not cancel a key that is still held by the other source.
struct MdPadButtons
{
 static constexpr unsigned comboCode = 13;
 static constexpr std::uint16_t comboMask = 0x0780; // START | X | Y | Z
 std::uint16_t individual{};
 bool combo{};
 constexpr std::uint16_t update(unsigned code, bool pushed)
 {
  if(code == comboCode) combo = pushed;
  else if(code >= 1 && code <= 12)
  {
   auto mask = std::uint16_t(1u << (code - 1));
   individual = pushed ? individual | mask : individual & ~mask;
  }
  return individual | (combo ? comboMask : 0);
 }
};
