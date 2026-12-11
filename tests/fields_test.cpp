#include "../components/rodin_rf/rodin_fields.h"
#include <cassert>
#include <map>
using rodin::Field;
using Values = std::map<Field, float>;
static Values fields(unsigned code, unsigned a, unsigned b, unsigned device = 0x30) {
  Values out;
  rodin::interpret({uint8_t(device), uint8_t(code), uint16_t(a), uint16_t(b)},
                   [&](Field k, float v) { assert(out.emplace(k,v).second); });
  return out;
}
int main() {
  assert(fields(0x33,0,255).at(Field::SPEED) == 0);
  assert(fields(0x33,1,255).at(Field::SPEED) == 1);
  assert(!fields(0x33,0,0).count(Field::SPEED));
  assert(fields(0x33,0,255,0x31).empty());
  assert(fields(0x31,215,215).at(Field::T31_P2) == 21.5f);
  assert(fields(0x32,180,215).at(Field::T32_P1) == 18.f);
  assert(fields(0x31,0,215).at(Field::T31_P1) == 0.f);
  assert(fields(0x31,0,0).empty());
  assert(!fields(0x31,0xffff,215).count(Field::T31_P1));
  assert(fields(0x33,2,0x90ff).at(Field::BYPASS_CODE) == 9);
  assert(fields(0x33,2,0x90ff).at(Field::RUN_BYTE) == 255);
  assert(fields(0x33,2,0x90ff).at(Field::FAN_CODE) == 2);
  assert(!fields(0x33,2,0x90ff).count(Field::SPEED));
  assert(fields(0x3a,59,0x1707).at(Field::CLOCK_HOUR) == 23);
  assert(fields(0x3a,60,0x1707).empty());
  assert(fields(0x3a,1,0x1801).empty());
  assert(fields(0x3a,1,0x10ff).empty());
  assert(fields(0x3b,3,0).at(Field::SCHEDULE) == 3);
  assert(fields(0x3c,110,0).at(Field::LOW_SETTING) == 110);
  assert(fields(0x3d,288,0).at(Field::HIGH_SETTING) == 288);
  assert(fields(0x41,1,0).at(Field::HOLIDAY_CODE) == 1);
  assert(fields(0x59,1200,0).at(Field::FILTER_THRESHOLD) == 1200);
  assert(fields(0x40,1,24,0x31).at(Field::FORCE_HOURS) == 24);
  assert(fields(0x40,1,25).empty());
  assert(fields(0x42,1,325).at(Field::BYPASS_FAN) == 325);
  assert(fields(0x42,1,326).empty());
  for (auto k : {0x3b,0x3c,0x3d,0x41,0x59}) assert(fields(k,1,255).empty());
  for (auto k : {0x58,0x59,0x5a,0x94,0xFE}) assert(fields(k,180,215).empty());
}
