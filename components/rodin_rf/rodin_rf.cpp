#include "rodin_rf.h"
#include "rodin_frame.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome::rodin_rf {
static const char *const TAG = "rodin";

void RodinRF::on_packet(const std::vector<uint8_t> &packet, float, float rssi, uint8_t lqi) {
  [[maybe_unused]] char raw[16 * 3];
  rodin::Frame f{};
  if (!rodin::decode(packet.data(), packet.size(), f)) {
    ++rejected_;
    if (rejected_frames_) rejected_frames_->publish_state(rejected_);
    ESP_LOGD(TAG, "Rejet : %s", format_hex_pretty_to(raw, packet));
    return;
  }
  ++accepted_;
  if (valid_frames_) valid_frames_->publish_state(accepted_);
  if (rssi_) rssi_->publish_state(rssi);
  ESP_LOGI(TAG, "RX #%u dev=%02X code=%02X p1=%04X p2=%04X RSSI=%.1f LQI=%u raw=%s",
           static_cast<unsigned>(accepted_), f.device, f.code, f.first, f.second, rssi, lqi,
           format_hex_pretty_to(raw, packet));
}
}  // namespace esphome::rodin_rf
