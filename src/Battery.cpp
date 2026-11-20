#include "Battery.h"

namespace {
constexpr unsigned long READ_INTERVAL_MS = 5000;
}

void Battery::begin() {
  if (_max.begin(&Wire)) {
    _chip = Chip::MAX17048;
  } else if (_lc.begin(&Wire)) {
    _chip = Chip::LC709203F;
    _lc.setPackSize(LC709203F_APA_1000MAH); // closest setting for a 1000-1200 mAh cell
    _lc.setAlarmVoltage(3.4);
  } else {
    _chip = Chip::None;
  }
  _read();
}

void Battery::update() {
  if (millis() - _lastRead >= READ_INTERVAL_MS)
    _read();
}

void Battery::_read() {
  _lastRead = millis();
  float pct = -1;
  switch (_chip) {
  case Chip::MAX17048:
    pct = _max.cellPercent();
    _voltage = _max.cellVoltage();
    _charging = _max.chargeRate() > 0.5f; // %/hour
    break;
  case Chip::LC709203F:
    pct = _lc.cellPercent();
    _voltage = _lc.cellVoltage();
    _charging = false;
    break;
  case Chip::None:
    break;
  }
  // The gauges can briefly report over 100% or NaN while settling.
  if (isnan(pct) || pct < 0)
    _percent = (_chip == Chip::None) ? -1 : _percent;
  else
    _percent = constrain(int(lroundf(pct)), 0, 100);
}
