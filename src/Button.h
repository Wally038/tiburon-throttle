#pragma once
#include <Arduino.h>

/// Debounced push button wired between a pin and GND (active low).
/// Call update() every loop, then query the edge/hold helpers.
class Button {
public:
  explicit Button(uint8_t pin, uint16_t debounceMs = 25) : _pin(pin), _debounceMs(debounceMs) {}

  void begin() {
    pinMode(_pin, INPUT_PULLUP);
    _stable = _raw = (digitalRead(_pin) == LOW);
    _changedAt = millis();
  }

  /// Read the pin (active low) and update the debounced state.
  void update() { update(digitalRead(_pin) == LOW); }

  /// Update from a state read elsewhere (e.g. a key on an I2C keypad).
  void update(bool now) {
    _pressedEdge = _releasedEdge = false;
    unsigned long t = millis();
    if (now != _raw) {
      _raw = now;
      _changedAt = t;
    }
    if (_raw != _stable && (t - _changedAt) >= _debounceMs) {
      _stable = _raw;
      if (_stable) {
        _pressedEdge = true;
        _pressedAt = t;
        _holdReported = false;
      } else {
        _releasedEdge = true;
        _lastPressMs = t - _pressedAt;
      }
    }
  }

  bool isDown() const { return _stable; }
  bool pressed() const { return _pressedEdge; }
  bool released() const { return _releasedEdge; }
  unsigned long heldFor() const { return _stable ? millis() - _pressedAt : 0; }

  /// True once per press, when the button has been held for at least ms.
  bool heldOnce(unsigned long ms) {
    if (_stable && !_holdReported && heldFor() >= ms) {
      _holdReported = true;
      return true;
    }
    return false;
  }

  /// True on the press, then repeatedly while held (for +/- keys).
  bool repeated(unsigned long firstDelayMs = 450, unsigned long everyMs = 110) {
    if (_pressedEdge) {
      _nextRepeat = _pressedAt + firstDelayMs;
      return !_holdReported;
    }
    if (_stable && !_holdReported && millis() >= _nextRepeat) {
      _nextRepeat += everyMs;
      return true;
    }
    return false;
  }

  /// True on release of a short press: shorter than maxMs, not reported by
  /// heldOnce() and not suppressed.
  bool tapped(unsigned long maxMs = 600) const { return _releasedEdge && !_holdReported && _lastPressMs < maxMs; }

  /// Ignore the current press (e.g. the press that woke the throttle).
  void suppressCurrentPress() { _holdReported = true; }

private:
  uint8_t _pin;
  uint16_t _debounceMs;
  bool _raw = false;
  bool _stable = false;
  bool _pressedEdge = false;
  bool _releasedEdge = false;
  bool _holdReported = false;
  unsigned long _changedAt = 0;
  unsigned long _pressedAt = 0;
  unsigned long _nextRepeat = 0;
  unsigned long _lastPressMs = 0;
};
