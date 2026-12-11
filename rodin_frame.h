#pragma once
#include <cstddef>
#include <cstdint>

namespace rodin {
struct Frame { uint8_t device, code; uint16_t first, second; };
inline bool decode(const uint8_t *p, std::size_t n, Frame &out) {
  if (!p || n != 16 || p[0] != 1 || p[1] != '0' || p[14] != 3 || p[15] != 0) return false;
  uint8_t sum = 0;
  for (std::size_t i = 0; i < 12; ++i) sum += p[i];
  constexpr char digits[] = "0123456789ABCDEF";
  if (p[12] != digits[sum >> 4] || p[13] != digits[sum & 15]) return false;
  uint16_t words[2]{};
  for (std::size_t i = 0; i < 8; ++i) {
    const uint8_t c = p[4 + i];
    unsigned v;
    if (c >= '0' && c <= '9') v = c - '0';
    else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
    else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
    else return false;
    words[i / 4] = static_cast<uint16_t>((words[i / 4] << 4) | v);
  }
  out = {p[2], p[3], words[0], words[1]};
  return true;
}
}  // namespace rodin