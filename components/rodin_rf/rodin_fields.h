#pragma once
#include "rodin_frame.h"

namespace rodin {
enum class Field {
  DEVICE, CODE, PARAM1, PARAM2, LQI, FREQ_OFFSET, SPEED,
  T31_P1, T31_P2, T32_P1, FAN_CODE, BYPASS_CODE, RUN_BYTE,
  CLOCK_DAY, CLOCK_HOUR, CLOCK_MINUTE, SCHEDULE, LOW_SETTING, HIGH_SETTING,
  FORCE_CODE, FORCE_HOURS, HOLIDAY_CODE, BYPASS_SETTING, BYPASS_FAN, FILTER_THRESHOLD, COUNT
};

// Diagnostics describe packet values, not the physical position of an actuator.
template<class Emit> void interpret(const Frame &f, Emit emit) {
  const auto a = f.first, b = f.second;
  if ((a == 0 && b == 0) || (f.device != 0x30 && f.device != 0x31)) return;
  if (f.code >= 0x31 && f.code <= 0x33 && f.device != 0x30) return;
  auto candidate = [&](Field k, uint16_t word) {
    // Negative encoding and sentinels not verified; raw words always available.
    if (word <= 1000) emit(k, word * 0.1f);
  };
  switch (f.code) {
    case 0x31: candidate(Field::T31_P1, a); candidate(Field::T31_P2, b); break;
    case 0x32: candidate(Field::T32_P1, a); break;
    case 0x33:
      emit(Field::FAN_CODE, a);
      emit(Field::BYPASS_CODE, b >> 12);
      emit(Field::RUN_BYTE, b & 255);
      if (b == 0x00ff && a <= 1) emit(Field::SPEED, a);
      break;
    case 0x3a: {
      unsigned day = b & 255, hour = b >> 8, minute = a & 255;
      if (day <= 7 && hour < 24 && minute < 60) {
        emit(Field::CLOCK_DAY, day); emit(Field::CLOCK_HOUR, hour); emit(Field::CLOCK_MINUTE, minute);
      }
      break;
    }
    case 0x3b: if (!b) emit(Field::SCHEDULE, a); break;
    case 0x3c: if (!b) emit(Field::LOW_SETTING, a); break;
    case 0x3d: if (!b) emit(Field::HIGH_SETTING, a); break;
    case 0x40: if (b <= 24) { emit(Field::FORCE_CODE, a); emit(Field::FORCE_HOURS, b); } break;
    case 0x41: if (!b) emit(Field::HOLIDAY_CODE, a); break;
    case 0x42: if (b <= 325) { emit(Field::BYPASS_SETTING, a); emit(Field::BYPASS_FAN, b); } break;
    case 0x59: if (!b) emit(Field::FILTER_THRESHOLD, a); break;
  }
}
} // namespace rodin
