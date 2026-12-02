#pragma once
#include <Adafruit_LC709203F.h>
#include <Adafruit_MAX1704X.h>
#include <Arduino.h>

/// Battery level for the throttle.
///
/// The ESP32-S3 Feather's battery monitor (a MAX17048, or an LC709203F on
/// early boards) measures the voltage on the battery connector. Its built-in
/// "percent" estimate assumes a single LiPo cell, so for a 3 x AA NiMH pack
/// the percentage is worked out here from the pack voltage instead.
class Battery {
public:
  void begin();
  void update();

  bool present() const { return _chip != Chip::None; }
  /// 0..100, or -1 if unknown.
  int percent() const { return _percent; }
  /// Smoothed pack voltage, or 0 if unknown.
  float voltage() const { return _voltage; }
  /// True while USB is charging a LiPo (LiPo mode with a MAX17048 only).
  bool charging() const { return _charging; }
  /// True once the pack has been confirmed flat on several readings in a row.
  bool empty() const { return _lowReadings >= EMPTY_CONFIRM_READINGS; }

private:
  enum class Chip { None, MAX17048, LC709203F };
  static constexpr uint8_t EMPTY_CONFIRM_READINGS = 3;

  void _read();
  static int _percentFromVoltage(float volts);

  Chip _chip = Chip::None;
  Adafruit_MAX17048 _max;
  Adafruit_LC709203F _lc;
  int _percent = -1;
  float _voltage = 0;
  bool _charging = false;
  uint8_t _lowReadings = 0;
  unsigned long _lastRead = 0;
};
