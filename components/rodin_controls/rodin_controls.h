// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "esphome/core/defines.h"
#include "dispatch.h"
#ifdef USE_RODIN_BOOST_SHARED_GATE
#include "boost.h"
#endif
#include "esphome/components/cc1101/cc1101.h"
#include "esphome/components/text_sensor/text_sensor.h"

namespace esphome::rodin_controls {
class Controls final : public Component
#ifdef USE_RODIN_BOOST_SHARED_GATE
    , public cc1101::CC1101Listener
#endif
{
#ifdef USE_RODIN_BOOST_SHARED_GATE
 public:
  void request_boost();
  void set_boost_result(text_sensor::TextSensor *s) { boost_result_ = s; }
  void on_packet(const std::vector<uint8_t> &, float, float, uint8_t) override;
 private:
  void report_boost_(BoostResult result);
  Boost boost_;
  text_sensor::TextSensor *boost_result_{};
#endif
 public:
  void set_radio(cc1101::CC1101Component *radio) { radio_ = radio; }
  void set_result(text_sensor::TextSensor *result) { result_ = result; }
  // Only for a trusted local panel reader: true = positive observation of bloq OFF.
  // Unknown, lost observation source or bloq ON = false. Never bind to an API action.
  void observe_local_unlock(bool unlocked) { permit_.observe(unlocked, millis_64()); }
  void temperatures_31() { run_(Command::query(Operation::TEMPERATURE_31)); }
  void temperatures_32() { run_(Command::query(Operation::TEMPERATURE_32)); }
  void status_request() { run_(Command::query(Operation::STATUS)); }
  void low_airflow(int value, int displayed_high) { run_(Command::low_airflow(value, displayed_high)); }
  void high_airflow(int value, int displayed_low) { run_(Command::high_airflow(value, displayed_low)); }
  void clock(int day, int hour, int minute) { run_(Command::clock(day, hour, minute)); }
  void away(bool enabled) { run_(Command::away(enabled)); }
  void factory_filter_threshold() { run_(Command::factory_filter_threshold()); }
 private:
  void run_(const Command &command);
  cc1101::CC1101Component *radio_{};
  text_sensor::TextSensor *result_{};
  uint32_t sequence_{};
  PanelPermit permit_;
};
}  // namespace esphome::rodin_controls
