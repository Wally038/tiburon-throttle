#pragma once
#include <Adafruit_seesaw.h>
#include <Arduino.h>

/// Adafruit ANO rotary navigation wheel on the I2C STEMMA QT adapter (#6310).
/// Used only by museum staff, for setting the locomotive address.
class NavWheel {
public:
  enum Key : uint8_t { Select = 0, Up, Left, Down, Right, KeyCount };

  bool begin(uint8_t address);
  void update();

  bool present() const { return _present; }

  /// Detents turned since the last update() (positive = clockwise).
  int32_t turned() const { return _delta; }
  bool pressed(Key k) const { return _pressedEdges & (1u << k); }
  /// True when a key is first pressed and then repeatedly while it's held,
  /// for stepping values up and down.
  bool repeated(Key k) const { return _repeatEdges & (1u << k); }
  bool isDown(Key k) const { return _down & (1u << k); }
  unsigned long heldFor(Key k) const;
  /// True if anything happened on the wheel during the last update().
  bool activity() const { return _delta != 0 || _pressedEdges != 0 || _down != 0; }

private:
  Adafruit_seesaw _ss;
  bool _present = false;
  int32_t _lastPos = 0;
  int32_t _delta = 0;
  uint8_t _down = 0;
  uint8_t _pressedEdges = 0;
  uint8_t _repeatEdges = 0;
  unsigned long _nextRepeat[KeyCount] = {};
  unsigned long _downSince[KeyCount] = {};
  unsigned long _lastPoll = 0;
};
