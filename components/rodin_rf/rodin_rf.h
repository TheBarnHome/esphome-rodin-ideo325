#pragma once
#include "esphome/components/cc1101/cc1101.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "rodin_fields.h"

namespace esphome::rodin_rf {
class RodinRF final : public Component, public cc1101::CC1101Listener {
 public:
  void set_valid_frames(sensor::Sensor *s) { valid_frames_ = s; }
  void set_rejected_frames(sensor::Sensor *s) { rejected_frames_ = s; }
  void set_field(rodin::Field k, sensor::Sensor *s) { fields_[static_cast<size_t>(k)] = s; }
  void set_speed(text_sensor::TextSensor *s) { speed_ = s; }
  void set_raw_frame(text_sensor::TextSensor *s) { raw_ = s; }
  void set_rssi(sensor::Sensor *s) { rssi_ = s; }
  void on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) override;

 private:
  sensor::Sensor *fields_[static_cast<size_t>(rodin::Field::COUNT)]{};
  text_sensor::TextSensor *speed_{nullptr}, *raw_{nullptr};
  uint32_t accepted_{0}, rejected_{0};
  sensor::Sensor *valid_frames_{nullptr}, *rejected_frames_{nullptr}, *rssi_{nullptr};
};
}  // namespace esphome::rodin_rf
