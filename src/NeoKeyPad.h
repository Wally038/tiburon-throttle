#pragma once
#include <Adafruit_NeoKey_1x4.h>
#include <Arduino.h>

/// The four guest keys: MX-style switches on an Adafruit NeoKey 1x4 QT
/// (#4980) on the STEMMA QT chain, each with an RGB NeoPixel underneath.
class NeoKeyPad {
public:
  static constexpr uint8_t KEYS = 4;

  bool begin(uint8_t address, uint8_t brightness);
  /// Poll the keys (rate-limited, so call it every loop).
  void update();

  bool present() const { return _present; }
  bool isDown(uint8_t key) const { return _present && (_down & (1u << key)); }

  /// Set a key's colour (0xRRGGBB). Sent to the board by show(), and only
  /// when something actually changed, to keep I2C traffic down.
  void setColor(uint8_t key, uint32_t rgb);
  void show();
  void allOff();

private:
  Adafruit_NeoKey_1x4 _nk;
  bool _present = false;
  uint8_t _down = 0;
  uint32_t _wanted[KEYS] = {};
  uint32_t _shown[KEYS] = {};
  bool _dirty = true;
  unsigned long _lastPoll = 0;
};
