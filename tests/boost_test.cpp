#include "../components/rodin_controls/boost.h"
#include "../components/rodin_controls/dispatch.h"
#include <cassert>

struct Clock {
  uint64_t now;
  uint64_t operator()() const { return now; }
};

int main() {
  // Synthetic expectation from the reference gateway, not an RF capture.
  const std::array<uint8_t, 16> expected{1, '0', '1', 0x94, '0','0','0','0','0','0','0','0','7','6',3,0};
  assert(esphome::rodin_controls::boost_packet() == expected);
  using namespace esphome::rodin_controls;
  TxGate gate;
  Boost b;
  unsigned sends=0;
  auto tx=[&]{++sends; return true;};
  assert(b.press(Clock{0},true,gate,tx)==BoostResult::NO_LOW);
  b.observe(1,0x30,0x33,1,255,gate);
  assert(b.press(Clock{200001},true,gate,tx)==BoostResult::NO_LOW);
  b.observe(200002,0x30,0x33,1,255,gate);
  b.observe(200003,0x30,0x33,0,0,gate); // query, not a status
  assert(b.press(Clock{200004},true,gate,tx)==BoostResult::SENT);
  assert(b.press(Clock{200005},true,gate,tx)==BoostResult::BUSY);
  assert(!gate.acquire(200006));
  assert(b.observe(200007,0x31,0x94,0,0,gate)==BoostResult::NONE);
  // A queued high or a sequence of unsolicited reports is never causal proof.
  for (unsigned i=0; i<10; ++i)
    assert(b.observe(200008+i,0x30,0x33,0,255,gate)==BoostResult::NONE);
  assert(b.press(Clock{200020},true,gate,tx)==BoostResult::BUSY);
  assert(!gate.acquire(380003));
  assert(b.tick(380003,gate)==BoostResult::NONE);
  assert(b.tick(380004,gate)==BoostResult::TIMEOUT); // even in complete radio silence
  assert(b.tick(380005,gate)==BoostResult::NONE);
  assert(!gate.acquire(385003)); assert(gate.acquire(385004)); gate.release(385004);
  assert(sends==1);
  for (auto device : {'0', '1'}) {
    TxGate free_gate;
    Boost remote;
    remote.observe(1,'0',0x33,1,255,free_gate);
    remote.observe(2,device,0x94,0,0,free_gate);
    remote.observe(3,'0',0x33,0,0,free_gate); // a query does not re-arm
    assert(remote.press(Clock{4},true,free_gate,tx)==BoostResult::NO_LOW);
    remote.observe(5,'0',0x33,1,255,free_gate);
    remote.observe(6,'0',0x33,2,255,free_gate);
    assert(remote.press(Clock{7},true,free_gate,tx)==BoostResult::NO_LOW);
  }
  assert(sends==1);
  for (bool success : {false,true}) {
    Clock clock{1000}; Boost slow; TxGate radio;
    slow.observe(clock.now,'0',0x33,1,255,radio);
    unsigned attempts = 0;
    auto blocking = [&] { ++attempts; clock.now += 1200; assert(!radio.acquire(clock.now)); return success; };
    assert(slow.press(clock,true,radio,blocking)==(success ? BoostResult::SENT : BoostResult::ERROR));
    const auto end = clock.now;
    if (success) {
      assert(slow.tick(end+179999,radio)==BoostResult::NONE);
      assert(!radio.acquire(end+179999));
      assert(slow.tick(end+180000,radio)==BoostResult::TIMEOUT);
    } else {
      assert(!radio.acquire(end+4999));
      assert(radio.acquire(end+5000)); radio.release(end+5000);
    }
    clock.now=end+1799999;
    slow.observe(clock.now,'0',0x33,1,255,radio);
    assert(slow.press(clock,true,radio,blocking)==BoostResult::BUSY && attempts==1);
    ++clock.now;
    assert(slow.press(clock,true,radio,blocking)==(success ? BoostResult::SENT : BoostResult::ERROR));
    assert(attempts==2);
  }
  // Both production dispatch paths contend for the same gate in either order.
  TxGate shared; Boost competing; Clock now{100};
  competing.observe(now.now,'0',0x33,1,255,shared);
  const auto status = Command::query(Operation::STATUS);
  auto competing_read = [&](const Packet &) {
    assert(competing.press(now,true,shared,tx)==BoostResult::BUSY);
    return true;
  };
  assert(dispatch(status,false,true,shared,now,competing_read)==Result::SENT_UNCONFIRMED);
  now.now += 5000;
  assert(competing.press(now,true,shared,tx)==BoostResult::SENT);
  assert(dispatch(status,false,true,shared,now,competing_read)==Result::BUSY);
  assert(competing.observe(now.now+180001,'0',0x33,0,255,shared)==BoostResult::TIMEOUT);
  assert(sends==2);
}
