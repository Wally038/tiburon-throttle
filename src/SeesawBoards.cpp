#include "SeesawBoards.h"
#include <Wire.h>

uint8_t findSeesaw(uint16_t productId) {
  for (uint8_t addr = 0x30; addr <= 0x33; addr++) {
    // Quick presence check first: seesaw begin() retries for ~100 ms on an
    // empty address.
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0)
      continue;
    // Identify the board WITHOUT resetting it: a reset would wipe the setup
    // of a board that has already been started (e.g. the NeoKey's lights).
    Adafruit_seesaw ss;
    uint16_t pid = 0;
    uint8_t y, m, d;
    if (ss.begin(addr, -1, false) && ss.getProdDatecode(&pid, &y, &m, &d) && pid == productId)
      return addr;
  }
  return 0;
}

bool NeoSliderBoard::begin(uint8_t address, uint8_t brightness) {
  _present = _ss.begin(address) && _pixels.begin(address);
  if (!_present)
    return false;
  _pixels.setBrightness(brightness);
  allOff();
  return true;
}

int NeoSliderBoard::readRaw() {
  if (!_present)
    return -1;
  uint16_t v = _ss.analogRead(ANALOG_PIN);
  return v <= 1023 ? int(v) : -1; // 0xFFFF on a bus error
}

void NeoSliderBoard::setColor(uint8_t i, uint32_t rgb) {
  if (i >= PIXELS || _wanted[i] == rgb)
    return;
  _wanted[i] = rgb;
  _dirty = true;
}

void NeoSliderBoard::show() {
  if (!_present || !_dirty)
    return;
  for (uint8_t i = 0; i < PIXELS; i++) {
    if (_wanted[i] != _shown[i]) {
      _pixels.setPixelColor(i, _wanted[i]);
      _shown[i] = _wanted[i];
    }
  }
  _pixels.show();
  _dirty = false;
}

void NeoSliderBoard::allOff() {
  for (uint8_t i = 0; i < PIXELS; i++)
    _wanted[i] = _shown[i] = 0;
  _dirty = false;
  if (!_present)
    return;
  for (uint8_t i = 0; i < PIXELS; i++)
    _pixels.setPixelColor(i, 0);
  _pixels.show();
}
