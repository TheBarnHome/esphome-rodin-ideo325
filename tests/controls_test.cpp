// SPDX-License-Identifier: GPL-3.0-only
#include "../components/rodin_controls/commands.h"
#include "../components/rodin_rf/rodin_frame.h"
#include <cassert>
using namespace esphome::rodin_controls;

static void check(Command command, int code, int a, int b) {
  const auto packet = command.packet();
  assert(packet);
  rodin::Frame f{};
  assert(rodin::decode(packet->data(), packet->size(), f));
  assert(f.device == '0' && f.code == code && f.first == a && f.second == b);
}
int main() {
  check(Command::query(Operation::TEMPERATURE_31), 0x31, 0, 0);
  check(Command::query(Operation::TEMPERATURE_32), 0x32, 0, 0);
  check(Command::query(Operation::STATUS), 0x33, 0, 0);
  assert(!Command::query(static_cast<Operation>(255)).packet());
  // The other setpoint is deliberately supplied from the local panel, not from an RX echo.
  check(Command::low_airflow(90, 150), 0x3c, 90, 0);
  check(Command::high_airflow(325, 210), 0x3d, 325, 0);
  for (int bad : {-1, 0, 85, 91, 326, 65536}) {
    assert(!Command::low_airflow(bad, 325).packet());
    assert(!Command::high_airflow(bad, 90).packet());
    assert(!Command::low_airflow(90, bad).packet());
    assert(!Command::high_airflow(325, bad).packet());
  }
  assert(!Command::low_airflow(155, 150).packet());
  assert(!Command::high_airflow(145, 150).packet());
  check(Command::clock(1, 0, 0), 0x3a, 0, 1);
  check(Command::clock(7, 23, 59), 0x3a, 59, 0x1707);
  for (int day : {-1, 0, 8, 65537}) assert(!Command::clock(day, 0, 0).packet());
  for (int hour : {-1, 24, 65536}) assert(!Command::clock(1, hour, 0).packet());
  for (int minute : {-1, 60, 65536}) assert(!Command::clock(1, 0, minute).packet());
  check(Command::away(true), 0x41, 1, 0);
  check(Command::away(false), 0x41, 0, 0);
  // Only this notice-specified factory value, no user-supplied threshold.
  check(Command::factory_filter_threshold(), 0x59, 2750, 0);
}
