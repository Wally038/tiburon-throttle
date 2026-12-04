#pragma once
#include <Arduino.h>

/// Reads the slide potentiometer and turns it into a steady DCC speed step
/// (0..maxSpeed). Uses a moving average plus hysteresis so the speed doesn't
/// flicker between neighbouring steps.
class SpeedSlider {
public:
  SpeedSlider(uint8_t pin, int rawMin, int rawMax, bool invert, int maxSpeed);

  void begin();
  void update();

  /// Current speed step, 0..maxSpeed.
  int speed() const { return _speed; }

  /// Smoothed raw ADC reading (0-4095), for diagnostics and calibration.
  int raw() const { return int(_filtered); }

  /// True when the speed step changed in the last update().
  bool changed() const { return _changed; }

private:
  int _rawToSpeed(float raw) const;

  uint8_t _pin;
  int _rawMin;
  int _rawMax;
  bool _invert;
  int _maxSpeed;
  float _filtered = 0;
  int _speed = 0;
  bool _changed = false;
  unsigned long _lastSample = 0;
};
