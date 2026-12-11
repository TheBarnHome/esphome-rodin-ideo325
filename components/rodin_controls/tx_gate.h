// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>

#if defined(USE_RODIN_REQUIRE_SHARED_BOOST_GATE) && !defined(USE_RODIN_BOOST_SHARED_GATE)
#error "Boost must use the shared Rodin TX gate in a combined profile"
#endif

namespace esphome::rodin_controls {
// Single ESPHome main loop only. No queue, no retry. Retain ownership across an
// asynchronous Boost confirmation; nothing else may transmit during that period.
class TxGate {
 public:
  bool acquire(uint32_t now) {
    if (held_ || (used_ && uint32_t(now - released_) < 5000)) return false;
    held_ = true;
    return true;
  }
  void release(uint32_t now) {
    if (!held_) return;
    released_ = now;
    used_ = true;
    held_ = false;
  }
 private:
  uint32_t released_{};
  bool held_{false}, used_{false};
};
inline TxGate &shared_tx_gate() {
  static TxGate gate;
  return gate;
}
}  // namespace esphome::rodin_controls
