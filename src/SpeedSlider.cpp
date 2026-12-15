#include "SpeedSlider.h"

namespace {
constexpr unsigned long SAMPLE_INTERVAL_MS = 10;
constexpr float FILTER_ALPHA = 0.2f; // exponential moving average weight
constexpr float HYSTERESIS = 0.6f;   // in speed steps
} // namespace

SpeedSlider::SpeedSlider(Reader read, int rawMin, int rawMax, bool invert, int maxSpeed)
    : _read(read), _rawMin(rawMin), _rawMax(rawMax), _invert(invert), _maxSpeed(maxSpeed) {}

void SpeedSlider::begin() {
  int r = _read();
  _filtered = r >= 0 ? r : _rawMin;
  _speed = _rawToSpeed(_filtered);
}

void SpeedSlider::update() {
  _changed = false;
  unsigned long now = millis();
  if (now - _lastSample < SAMPLE_INTERVAL_MS)
    return;
  _lastSample = now;

  int r = _read();
  if (r < 0)
    return; // missed reading (e.g. I2C glitch): keep the last speed
  _filtered += FILTER_ALPHA * (r - _filtered);

  // Continuous (fractional) position in speed steps.
  float span = float(_rawMax - _rawMin);
  float pos = (_filtered - _rawMin) / span;
  if (_invert)
    pos = 1.0f - pos;
  pos = constrain(pos, 0.0f, 1.0f) * _maxSpeed;

  // Only move to a new step once the position is clearly past its boundary.
  if (pos > _speed + 0.5f + HYSTERESIS || pos < _speed - 0.5f - HYSTERESIS) {
    int next = constrain(int(lroundf(pos)), 0, _maxSpeed);
    if (next != _speed) {
      _speed = next;
      _changed = true;
    }
  }
  // Make sure the true ends are always reachable despite the hysteresis.
  if (pos <= 0.0f && _speed != 0) {
    _speed = 0;
    _changed = true;
  } else if (pos >= _maxSpeed && _speed != _maxSpeed) {
    _speed = _maxSpeed;
    _changed = true;
  }
}

int SpeedSlider::_rawToSpeed(float raw) const {
  float pos = (raw - _rawMin) / float(_rawMax - _rawMin);
  if (_invert)
    pos = 1.0f - pos;
  return constrain(int(lroundf(constrain(pos, 0.0f, 1.0f) * _maxSpeed)), 0, _maxSpeed);
}
