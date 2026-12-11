// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "tx_gate.h"
#include <array>

namespace esphome::rodin_controls {
// Fixed kitchen Boost operation of the IDEO gateway; deliberately no raw-TX API.
constexpr std::array<uint8_t, 16> boost_packet() {
  return {1, '0', '1', 0x94, '0','0','0','0','0','0','0','0','7','6',3,0};
}

enum class BoostResult { NONE, NO_LOW, BUSY, UNAVAILABLE, ERROR, SENT, TIMEOUT };
class Boost {
 public:
  template<class Clock, class Send> BoostResult press(const Clock &clock, bool ready, TxGate &gate, Send send) {
    const uint64_t now = clock();
    if (pending_ || now < inhibit_until_) return BoostResult::BUSY;
    if (!low_ || now - observed_ > 180000) return BoostResult::NO_LOW;
    if (!ready) return BoostResult::UNAVAILABLE;
    if (!gate.acquire(now)) return BoostResult::BUSY;
    low_ = false;
    const bool sent = send();
    const uint64_t finished = clock();
    if (!sent) {
      // A transport error does not prove that the appliance did not hear us.
      inhibit_until_ = finished + 1800000;
      gate.release(finished);
      return BoostResult::ERROR;
    }
    pending_ = true;
    sent_ = finished;
    return BoostResult::SENT;
  }
  BoostResult tick(uint64_t now, TxGate &gate) {
    if (!pending_ || now - sent_ < 180000) return BoostResult::NONE;
    pending_ = false;
    low_ = false;
    inhibit_until_ = sent_ + 1800000;
    gate.release(now);
    return BoostResult::TIMEOUT;
  }
  BoostResult observe(uint64_t now, uint8_t device, uint8_t code, uint16_t a, uint16_t b, TxGate &gate) {
    const auto expired = tick(now,gate);
    if (code == 0x94) low_ = false;  // A remote Boost invalidates the previously reported low speed.
    if (device != '0' || code != 0x33 || (!a && !b)) return expired;
    low_ = a == 1 && b == 255;
    observed_ = now;
    // The listener has neither an RF arrival timestamp nor a request ID.
    // Status remains RX telemetry; it never completes the pending operation.
    return expired;
  }
 private:
  bool low_{false}, pending_{false};
  uint64_t observed_{}, sent_{}, inhibit_until_{};
};
}  // namespace esphome::rodin_controls
