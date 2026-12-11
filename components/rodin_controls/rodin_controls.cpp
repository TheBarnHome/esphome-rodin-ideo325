// SPDX-License-Identifier: GPL-3.0-only
#include "rodin_controls.h"
#include "esphome/core/log.h"
#include <cstdio>
#ifdef USE_RODIN_BOOST_SHARED_GATE
#include "esphome/components/rodin_rf/rodin_frame.h"
#endif

namespace esphome::rodin_controls {
#ifdef USE_RODIN_BOOST_SHARED_GATE
void Controls::request_boost() {
  const auto status = boost_.press([] { return millis_64(); }, radio_ && radio_->is_ready(), shared_tx_gate(), [&] {
    constexpr auto bytes = boost_packet();
    return radio_->transmit_packet(bytes.data(), bytes.size()) == cc1101::CC1101Error::NONE;
  });
  if (status == BoostResult::SENT) {
    set_timeout(180000, [this] { report_boost_(boost_.tick(millis_64(), shared_tx_gate())); });
  }
  report_boost_(status);
}
void Controls::on_packet(const std::vector<uint8_t> &p, float, float, uint8_t) {
  rodin::Frame f{};
  if (rodin::decode(p.data(), p.size(), f))
    report_boost_(boost_.observe(millis_64(), f.device, f.code, f.first, f.second, shared_tx_gate()));
}
void Controls::report_boost_(BoostResult r) {
  const char *s;
  switch (r) {
    case BoostResult::NONE: return;
    case BoostResult::NO_LOW: s = "Refus : petite vitesse non confirmée récemment"; break;
    case BoostResult::BUSY: s = "Refus : commande en cours ou temporisation"; break;
    case BoostResult::UNAVAILABLE: s = "Refus : radio indisponible"; break;
    case BoostResult::ERROR: s = "Erreur radio : effet inconnu"; break;
    case BoostResult::SENT: s = "Envoyé non confirmé : vérifier le régime sur la VMC"; break;
    case BoostResult::TIMEOUT: s = "Délai expiré : grande vitesse non confirmée"; break;
    default: return;
  }
  ESP_LOGI("rodin.boost", "%s", s);
  boost_result_->publish_state(s);
}
#endif
void Controls::run_(const Command &command) {
  const bool unlocked = !command.is_query() && permit_.take(millis_64());
  int radio_error = -1;
  const auto status = dispatch(command, unlocked, radio_ && radio_->is_ready(), shared_tx_gate(),
    [] { return millis(); }, [&](const Packet &packet) {
      const auto err = radio_->transmit_packet(packet.data(), packet.size());
      radio_error = static_cast<int>(err);
      ESP_LOGI("rodin.controls", "TX tentative dev=%02X code=%02X p1=%.4s p2=%.4s pilote=%d",
               packet[2], packet[3], reinterpret_cast<const char *>(packet.data()+4),
               reinterpret_cast<const char *>(packet.data()+8), radio_error);
      return err == cc1101::CC1101Error::NONE;
    });
  const char *description;
  switch (status) {
    case Result::INVALID: description = "paramètres refusés"; break;
    case Result::LOCKED: description = "blocage local actif ou inconnu"; break;
    case Result::RADIO_UNAVAILABLE: description = "radio indisponible"; break;
    case Result::BUSY: description = "radio occupée ou délai entre appuis"; break;
    case Result::RADIO_ERROR: description = "erreur pilote, effet inconnu"; break;
    default: description = "envoyé non confirmé"; break;
  }
  char line[128];
  std::snprintf(line, sizeof(line), "#%lu %s : %s", static_cast<unsigned long>(++sequence_), command.name(), description);
  ESP_LOGI("rodin.controls", "%s", line);
  result_->publish_state(line);
}
}  // namespace esphome::rodin_controls
