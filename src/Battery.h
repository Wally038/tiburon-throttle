#pragma once
#include <Adafruit_LC709203F.h>
#include <Adafruit_MAX1704X.h>
#include <Arduino.h>

/// Reads the ESP32-S3 Feather's on-board battery monitor. Current boards use
/// a MAX17048; early production runs used an LC709203F. Both are supported.
class Battery {
public:
  void begin();
  void update();

  bool present() const { return _chip != Chip::None; }
  /// 0..100, or -1 if unknown.
  int percent() const { return _percent; }
  float voltage() const { return _voltage; }
  /// True while USB is charging the LiPo (MAX17048 only).
  bool charging() const { return _charging; }

private:
  enum class Chip { None, MAX17048, LC709203F };
  void _read();

  Chip _chip = Chip::None;
  Adafruit_MAX17048 _max;
  Adafruit_LC709203F _lc;
  int _percent = -1;
  float _voltage = 0;
  bool _charging = false;
  unsigned long _lastRead = 0;
};
