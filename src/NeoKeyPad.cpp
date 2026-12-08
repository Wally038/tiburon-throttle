#include "NeoKeyPad.h"

namespace {
constexpr unsigned long POLL_INTERVAL_MS = 10;
}

bool NeoKeyPad::begin(uint8_t address, uint8_t brightness) {
  _present = _nk.begin(address);
  if (!_present)
    return false;
  _nk.pixels.setBrightness(brightness);
  allOff();
  return true;
}

void NeoKeyPad::update() {
  if (!_present)
    return;
  unsigned long now = millis();
  if (now - _lastPoll < POLL_INTERVAL_MS)
    return;
  _lastPoll = now;
  _down = _nk.read() & 0x0F; // bit n = key n held
}

void NeoKeyPad::setColor(uint8_t key, uint32_t rgb) {
  if (key >= KEYS || _wanted[key] == rgb)
    return;
  _wanted[key] = rgb;
  _dirty = true;
}

void NeoKeyPad::show() {
  if (!_present || !_dirty)
    return;
  for (uint8_t k = 0; k < KEYS; k++) {
    if (_wanted[k] != _shown[k]) {
      _nk.pixels.setPixelColor(k, _wanted[k]);
      _shown[k] = _wanted[k];
    }
  }
  _nk.pixels.show();
  _dirty = false;
}

void NeoKeyPad::allOff() {
  for (uint8_t k = 0; k < KEYS; k++)
    _wanted[k] = 0;
  _dirty = true;
  if (_present) {
    for (uint8_t k = 0; k < KEYS; k++) {
      _nk.pixels.setPixelColor(k, 0);
      _shown[k] = 0;
    }
    _nk.pixels.show();
    _dirty = false;
  }
}
