#include "Battery.h"
#include "config.h"

namespace {
constexpr unsigned long READ_INTERVAL_MS = 2000;
// Voltage dips while WiFi transmits, so the reading is smoothed.
constexpr float VOLTAGE_FILTER_ALPHA = 0.3f;

struct CurvePoint {
  float volts;
  int percent;
};

#if BATTERY_TYPE == BATTERY_NIMH_3AA
// 3 x NiMH AA under the throttle's load (roughly 100-250 mA). NiMH stays
// near 1.2 V per cell for most of its life and drops quickly at the end.
// 0% is the point the throttle switches off (BATTERY_CUTOFF_VOLTS, 1.1 V per
// cell), leaving enough headroom for the Feather's 3.3 V regulator.
constexpr CurvePoint CURVE[] = {
    {4.05f, 100}, {3.90f, 95}, {3.78f, 85}, {3.69f, 70}, {3.63f, 55}, {3.57f, 40},
    {3.51f, 30},  {3.45f, 20}, {3.39f, 10}, {3.33f, 3},  {3.30f, 0},
};
#else
// Single LiPo cell (only used for the empty check; the gauge gives percent).
constexpr CurvePoint CURVE[] = {
    {4.15f, 100}, {4.00f, 85}, {3.85f, 60}, {3.75f, 40}, {3.65f, 20}, {3.50f, 5}, {3.40f, 0},
};
#endif
} // namespace

void Battery::begin() {
  if (_max.begin(&Wire)) {
    _chip = Chip::MAX17048;
  } else if (_lc.begin(&Wire)) {
    _chip = Chip::LC709203F;
#if BATTERY_TYPE == BATTERY_LIPO
    _lc.setPackSize(LC709203F_APA_1000MAH);
#endif
  } else {
    _chip = Chip::None;
  }
  _read();
}

void Battery::update() {
  if (millis() - _lastRead >= READ_INTERVAL_MS)
    _read();
}

int Battery::_percentFromVoltage(float v) {
  constexpr size_t n = sizeof(CURVE) / sizeof(CURVE[0]);
  if (v >= CURVE[0].volts)
    return CURVE[0].percent;
  for (size_t i = 1; i < n; i++) {
    if (v >= CURVE[i].volts) {
      // Interpolate between the two neighbouring points.
      const CurvePoint &hi = CURVE[i - 1], &lo = CURVE[i];
      float t = (v - lo.volts) / (hi.volts - lo.volts);
      return int(lroundf(lo.percent + t * (hi.percent - lo.percent)));
    }
  }
  return 0;
}

void Battery::_read() {
  _lastRead = millis();
  float raw = NAN;
  float gaugePct = NAN;
  switch (_chip) {
  case Chip::MAX17048:
    raw = _max.cellVoltage();
    gaugePct = _max.cellPercent();
#if BATTERY_TYPE == BATTERY_LIPO
    _charging = _max.chargeRate() > 0.5f; // %/hour
#endif
    break;
  case Chip::LC709203F:
    raw = _lc.cellVoltage();
    gaugePct = _lc.cellPercent();
    break;
  case Chip::None:
    return;
  }

  // Ignore impossible readings (gauge still starting up, I2C glitch).
  if (isnan(raw) || raw < 1.0f || raw > 6.0f)
    return;
  _voltage = (_voltage <= 0) ? raw : _voltage + VOLTAGE_FILTER_ALPHA * (raw - _voltage);

#if BATTERY_TYPE == BATTERY_NIMH_3AA
  (void)gaugePct; // the gauge's percent assumes a LiPo, so it isn't used
  _percent = _percentFromVoltage(_voltage);
#else
  if (!isnan(gaugePct) && gaugePct >= 0)
    _percent = constrain(int(lroundf(gaugePct)), 0, 100);
  else
    _percent = _percentFromVoltage(_voltage);
#endif

  if (_voltage < BATTERY_CUTOFF_VOLTS && !_charging) {
    if (_lowReadings < EMPTY_CONFIRM_READINGS)
      _lowReadings++;
  } else {
    _lowReadings = 0;
  }
}
