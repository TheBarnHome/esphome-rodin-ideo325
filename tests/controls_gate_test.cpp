// SPDX-License-Identifier: GPL-3.0-only
#include <cassert>
#include "../components/rodin_controls/dispatch.h"
using namespace esphome::rodin_controls;
int main() {
  PanelPermit permit;
  assert(!permit.take(0));
  permit.observe(true, 1000);
  assert(!permit.take(31000));
  permit.observe(true, 40000);
  permit.observe(false, 40001);
  assert(!permit.take(40002));
  permit.observe(true, 50000);
  assert(permit.take(50001) && !permit.take(50002));
  permit.observe(true, 0);
  assert(!permit.take(0x100000001ull));  // old proof must never revive after millis wraps
  TxGate gate;
  unsigned calls = 0;
  uint32_t now = 0xfffffff0;
  auto read_clock = [&] { return now; };
  bool success = true;
  auto send = [&](const Packet &) { ++calls; assert(!gate.acquire(now)); ++now; return success; };
  auto act = [&](Command c, bool unlocked = false, bool radio_ok = true) {
    return dispatch(c, unlocked, radio_ok, gate, read_clock, send);
  };
  const auto status = Command::query(Operation::STATUS);
  assert(calls == 0);
  assert(act(Command::clock(0,0,0), true) == Result::INVALID);
  assert(act(Command::away(true)) == Result::LOCKED);
  assert(act(status, false, false) == Result::RADIO_UNAVAILABLE);
  assert(gate.acquire(now)); // Boost acquired the same arbiter, no timeout can steal ownership.
  now += 10000;
  assert(act(status) == Result::BUSY);
  gate.release(now);
  now += 4999;
  assert(act(status) == Result::BUSY && calls == 0);
  ++now;
  assert(act(status) == Result::SENT_UNCONFIRMED && calls == 1);
  now += 5000;
  success = false;
  assert(act(Command::away(false), true) == Result::RADIO_ERROR && calls == 2);
  assert(act(status) == Result::BUSY && calls == 2);
  TxGate rollover;
  assert(rollover.acquire(0xfffffffe)); rollover.release(0xfffffffe);
  assert(!rollover.acquire(1)); assert(rollover.acquire(5000));
}
