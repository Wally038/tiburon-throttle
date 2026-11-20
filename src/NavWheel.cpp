#include "NavWheel.h"

namespace {
// seesaw pin numbers on the ANO adapter, in Key order.
constexpr uint8_t SEESAW_PINS[NavWheel::KeyCount] = {1, 2, 3, 4, 5}; // Select, Up, Left, Down, Right
constexpr unsigned long POLL_INTERVAL_MS = 20;
} // namespace

bool NavWheel::begin(uint8_t address) {
  _present = _ss.begin(address);
  if (!_present)
    return false;
  uint32_t mask = 0;
  for (uint8_t p : SEESAW_PINS)
    mask |= (1UL << p);
  _ss.pinModeBulk(mask, INPUT_PULLUP);
  _lastPos = _ss.getEncoderPosition();
  return true;
}

void NavWheel::update() {
  _delta = 0;
  _pressedEdges = 0;
  if (!_present)
    return;
  unsigned long now = millis();
  if (now - _lastPoll < POLL_INTERVAL_MS)
    return;
  _lastPoll = now;

  int32_t pos = _ss.getEncoderPosition();
  // The seesaw counts the opposite way to what feels natural on the ANO wheel.
  _delta = _lastPos - pos;
  _lastPos = pos;

  uint32_t bits = _ss.digitalReadBulk(0xFFFFFFFF);
  uint8_t down = 0;
  for (uint8_t k = 0; k < KeyCount; k++) {
    if (!(bits & (1UL << SEESAW_PINS[k]))) // active low
      down |= (1u << k);
  }
  uint8_t newlyDown = down & ~_down;
  for (uint8_t k = 0; k < KeyCount; k++) {
    if (newlyDown & (1u << k))
      _downSince[k] = now;
  }
  _pressedEdges = newlyDown;
  _down = down;
}

unsigned long NavWheel::heldFor(Key k) const { return isDown(k) ? millis() - _downSince[k] : 0; }
