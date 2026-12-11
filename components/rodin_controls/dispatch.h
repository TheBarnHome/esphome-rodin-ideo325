// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "commands.h"
#include "tx_gate.h"

namespace esphome::rodin_controls {
// One recent local observation authorizes one deliberate settings attempt.
// This permission is not an actuator and is neither restored nor exposed via HA.
class PanelPermit {
 public:
  void observe(bool unlocked, uint64_t now) { granted_ = unlocked; observed_ = now; }
  bool take(uint64_t now) {
    const bool current = granted_ && (now - observed_ < 30000);
    granted_ = false;
    return current;
  }
 private:
  uint64_t observed_{};
  bool granted_{false};
};
enum class Result { INVALID, LOCKED, RADIO_UNAVAILABLE, BUSY, RADIO_ERROR, SENT_UNCONFIRMED };

template<typename Clock, typename Send>
Result dispatch(const Command &command, bool settings_permitted, bool ready, TxGate &gate, Clock clock, Send send) {
  const auto packet = command.packet();
  if (!packet) return Result::INVALID;
  if (!command.is_query() && !settings_permitted) return Result::LOCKED;
  if (!ready) return Result::RADIO_UNAVAILABLE;
  if (!gate.acquire(clock())) return Result::BUSY;
  const bool sent = send(*packet);
  gate.release(clock());  // cooldown starts *after* the SPI transaction, also on errors
  return sent ? Result::SENT_UNCONFIRMED : Result::RADIO_ERROR;
}
}  // namespace esphome::rodin_controls
