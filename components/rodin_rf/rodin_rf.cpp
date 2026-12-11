#include "rodin_rf.h"
#include "rodin_frame.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome::rodin_rf {
static const char *const TAG = "rodin";

void RodinRF::on_packet(const std::vector<uint8_t> &packet, float offset, float rssi, uint8_t lqi) {
  [[maybe_unused]] char raw[16 * 3];
  rodin::Frame f{};
  if (!rodin::decode(packet.data(), packet.size(), f)) {
    ++rejected_;
    if (rejected_frames_) rejected_frames_->publish_state(rejected_);
    ESP_LOGD(TAG, "Rejet : %s", format_hex_pretty_to(raw, packet));
    return;
  }
  auto publish = [&](rodin::Field k, float value) {
    if (k == rodin::Field::SPEED) {
      if (speed_) speed_->publish_state(value == 0 ? "Grande vitesse" : "Petite vitesse");
    } else if (auto *s = fields_[static_cast<size_t>(k)]) {
      s->publish_state(value);
    }
  };
  publish(rodin::Field::DEVICE, f.device); publish(rodin::Field::CODE, f.code);
  publish(rodin::Field::PARAM1, f.first); publish(rodin::Field::PARAM2, f.second);
  publish(rodin::Field::LQI, lqi); publish(rodin::Field::FREQ_OFFSET, offset);
  if (raw_) raw_->publish_state(format_hex_pretty_to(raw, packet));
  rodin::interpret(f, publish);
  ++accepted_;
  if (valid_frames_) valid_frames_->publish_state(accepted_);
  if (rssi_) rssi_->publish_state(rssi);
  ESP_LOGI(TAG, "RX #%u dev=%02X code=%02X p1=%04X p2=%04X RSSI=%.1f LQI=%u raw=%s",
           static_cast<unsigned>(accepted_), f.device, f.code, f.first, f.second, rssi, lqi,
           format_hex_pretty_to(raw, packet));
}
}  // namespace esphome::rodin_rf
