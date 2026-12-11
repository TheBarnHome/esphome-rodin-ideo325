#include "../components/rodin_rf/rodin_frame.h"
#include <array>
#include <cassert>
#include <cstdio>

int main() {
  // Synthetic format vector, not a radio capture.
  const std::array<uint8_t, 16> sample{1, '0', '0', 0x33, '0','0','0','0',
                                      '0','0','0','0', '1','4', 3, 0};
  rodin::Frame f{};
  assert(rodin::decode(sample.data(), sample.size(), f));
  assert(f.device == '0' && f.code == 0x33 && f.first == 0 && f.second == 0);
  std::puts("valid synthetic frame: OK");
  const std::array<uint8_t, 16> words{1, '0', '1', 0x31, '0','0','D','7',
                                     '0','0','B','E', '5','5', 3, 0};
  assert(rodin::decode(words.data(), words.size(), f));
  assert(f.device == '1' && f.code == 0x31 && f.first == 0xD7 && f.second == 0xBE);
  assert(!rodin::decode(nullptr, 16, f));
  for (std::size_t n = 0; n < 16; ++n) assert(!rodin::decode(words.data(), n, f));
  assert(!rodin::decode(words.data(), 17, f));
  for (std::size_t i = 0; i < words.size(); ++i) {
    auto bad = words;
    bad[i] ^= 1;
    assert(!rodin::decode(bad.data(), bad.size(), f));
  }
  auto non_hex = sample;
  non_hex[4] = 'G';
  non_hex[12] = '2'; non_hex[13] = 'B'; // valid sum, invalid payload
  assert(!rodin::decode(non_hex.data(), non_hex.size(), f));
  assert(f.first == 0xD7 && f.second == 0xBE); // errors never overwrite the last result
  std::puts("fields, lengths, integrity and invalid payload: OK");
}