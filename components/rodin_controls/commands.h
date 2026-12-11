// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cstdint>
#include <optional>

namespace esphome::rodin_controls {
enum class Operation { TEMPERATURE_31, TEMPERATURE_32, STATUS };
using Packet = std::array<uint8_t, 16>;

// Only named operations can construct a valid command. No public raw packet builder.
class Command {
 public:
  static Command query(Operation op) {
    switch (op) {
      case Operation::TEMPERATURE_31: return {"temperatures 31", 0x31};
      case Operation::TEMPERATURE_32: return {"temperatures 32", 0x32};
      case Operation::STATUS: return {"etat 33", 0x33};
      default: return {};
    }
  }
  static Command low_airflow(int value, int displayed_high) {
    return {"consigne petite", 0x3c, uint16_t(value), 0,
            airflow_valid(value) && airflow_valid(displayed_high) && value < displayed_high};
  }
  static Command high_airflow(int value, int displayed_low) {
    return {"consigne grande", 0x3d, uint16_t(value), 0,
            airflow_valid(value) && airflow_valid(displayed_low) && displayed_low < value};
  }
  static Command clock(int day, int hour, int minute) {
    if (day < 1 || day > 7 || hour < 0 || hour > 23 || minute < 0 || minute > 59)
      return {"horloge", 0x3a, 0, 0, false};
    return {"horloge", 0x3a, uint16_t(minute), uint16_t(hour * 256 + day)};
  }
  static Command away(bool enabled) {
    return {enabled ? "activer absence" : "annuler absence", 0x41, uint16_t(enabled)};
  }
  static Command factory_filter_threshold() { return {"seuil filtre usine 2750 tr/min", 0x59, 2750}; }
  const char *name() const { return name_; }
  bool is_query() const { return code_ >= 0x31 && code_ <= 0x33; }
  std::optional<Packet> packet() const {
    if (!valid_) return {};
    constexpr char hex[] = "0123456789ABCDEF";
    Packet data{1, '0', '0', code_};
    const uint32_t words = (uint32_t(first_) << 16) | second_;
    for (unsigned i = 0; i < 8; ++i) data[4+i] = hex[(words >> (28-4*i)) & 15];
    uint8_t sum = 0;
    for (unsigned i = 0; i < 12; ++i) sum += data[i];
    data[12] = hex[sum >> 4]; data[13] = hex[sum & 15]; data[14] = 3;
    return data;
  }
 private:
  static bool airflow_valid(int value) { return value >= 90 && value <= 325 && value % 5 == 0; }
  Command() = default;
  Command(const char *name, uint8_t code, uint16_t first = 0, uint16_t second = 0, bool valid = true)
      : name_(name), code_(code), first_(first), second_(second), valid_(valid) {}
  const char *name_{"inconnue"};
  uint8_t code_{};
  uint16_t first_{}, second_{};
  bool valid_{false};
};
}  // namespace esphome::rodin_controls
