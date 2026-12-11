#pragma once
#include "esphome/components/cc1101/cc1101.h"
#include "esphome/components/sensor/sensor.h"

namespace esphome::rodin_rf {
class RodinRF final : public Component, public cc1101::CC1101Listener {
 public:
  void set_valid_frames(sensor::Sensor *s) { valid_frames_ = s; }
  void set_rejected_frames(sensor::Sensor *s) { rejected_frames_ = s; }
  void set_rssi(sensor::Sensor *s) { rssi_ = s; }
  void on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) override;

 private:
  uint32_t accepted_{0}, rejected_{0};
  sensor::Sensor *valid_frames_{nullptr}, *rejected_frames_{nullptr}, *rssi_{nullptr};
};
}  // namespace esphome::rodin_rf
