#pragma once
#include <Arduino.h>

/// Turns slide potentiometer readings into a steady DCC speed step
/// (0..maxSpeed). Uses a moving average plus hysteresis so the speed doesn't
/// flicker between neighbouring steps. The reading comes from a function, so
/// the same code serves a NeoSlider over I2C or a pot on an analog pin.
class SpeedSlider {
public:
  /// Returns the raw reading, or a negative number if it couldn't be read.
  using Reader = int (*)();

  SpeedSlider(Reader read, int rawMin, int rawMax, bool invert, int maxSpeed);

  void begin();
  void update();

  /// Current speed step, 0..maxSpeed.
  int speed() const { return _speed; }

  /// Smoothed raw reading, for diagnostics and calibration.
  int raw() const { return int(_filtered); }

  /// True when the speed step changed in the last update().
  bool changed() const { return _changed; }

private:
  int _rawToSpeed(float raw) const;

  Reader _read;
  int _rawMin;
  int _rawMax;
  bool _invert;
  int _maxSpeed;
  float _filtered = 0;
  int _speed = 0;
  bool _changed = false;
  unsigned long _lastSample = 0;
};
