#include "Display.h"
#include <Wire.h>

#include "TrainAnimation.h"

namespace {
bool i2cDevicePresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

constexpr const uint8_t *FONT_TINY = u8g2_font_5x7_tf;
constexpr const uint8_t *FONT_SMALL = u8g2_font_6x10_tf;
constexpr const uint8_t *FONT_LABEL = u8g2_font_helvB08_tf;
constexpr const uint8_t *FONT_MEDIUM = u8g2_font_helvB12_tf;
constexpr const uint8_t *FONT_BIG_DIGITS = u8g2_font_logisoso24_tn;
constexpr const uint8_t *FONT_MONO_BIG = u8g2_font_7x14B_tf; // label editor
} // namespace

bool Display::begin(uint8_t primaryAddress, uint8_t secondaryAddress) {
  // The OLED's power-on reset circuit can hold it off the bus for a moment
  // after the I2C power is switched on, so keep trying for a short while.
  uint8_t addr = 0;
  unsigned long start = millis();
  while (!addr && millis() - start < 500) {
    if (i2cDevicePresent(primaryAddress))
      addr = primaryAddress;
    else if (i2cDevicePresent(secondaryAddress))
      addr = secondaryAddress;
    else
      delay(20);
  }
  if (!addr)
    return _present = false;

  _u8g2.setI2CAddress(addr << 1); // U8g2 expects the 8-bit address
  _u8g2.begin();
  _u8g2.setContrast(255);
  _u8g2.setFontMode(1);
  return _present = true;
}

void Display::_drawBattery(int x, int y, int percent, bool charging) {
  // Battery outline 18x8 at (x,y) with a nub, followed by the percentage.
  _u8g2.drawFrame(x, y, 16, 8);
  _u8g2.drawBox(x + 16, y + 2, 2, 4);
  if (percent >= 0) {
    int w = (percent * 12 + 50) / 100;
    if (w > 0)
      _u8g2.drawBox(x + 2, y + 2, w, 4);
  }
  _u8g2.setFont(FONT_SMALL);
  char buf[8];
  if (percent < 0)
    snprintf(buf, sizeof buf, "--%%");
  else
    snprintf(buf, sizeof buf, "%d%%", percent);
  int tw = _u8g2.getStrWidth(buf);
  _u8g2.drawStr(x - tw - 2 - (charging ? 6 : 0), y + 8, buf);
  if (charging) {
    // Small lightning bolt between the text and the battery.
    int bx = x - 7;
    _u8g2.drawLine(bx + 3, y, bx + 1, y + 4);
    _u8g2.drawLine(bx + 1, y + 4, bx + 4, y + 4);
    _u8g2.drawLine(bx + 4, y + 4, bx + 2, y + 8);
  }
}

void Display::_drawStatusBar(const char *left, int batteryPercent, bool charging) {
  _u8g2.setFont(FONT_TINY);
  if (left)
    _u8g2.drawStr(0, 7, left);
  _drawBattery(110, 0, batteryPercent, charging);
}

void Display::showSplash(const char *version) {
  if (!_present)
    return;
  _u8g2.clearBuffer();
  _u8g2.setFont(FONT_MEDIUM);
  _u8g2.drawStr(0, 16, "Tiburon RR");
  _u8g2.setFont(FONT_SMALL);
  _u8g2.drawStr(0, 32, "DCC-EX Throttle");
  _u8g2.drawStr(0, 46, "Version");
  _u8g2.drawStr(48, 46, version);
  _u8g2.sendBuffer();
}

void Display::showConnecting(int address, const char *line1, const char *line2, int batteryPercent, bool charging,
                             unsigned long animMs) {
  if (!_present)
    return;
  _u8g2.clearBuffer();
  char cab[16];
  snprintf(cab, sizeof cab, "CAB %d", address);
  _drawStatusBar(cab, batteryPercent, charging);
  // What it's waiting for, then the network / command station in small type,
  // and a little train chuffing along underneath while it waits.
  _u8g2.setFont(FONT_LABEL);
  if (line1)
    _u8g2.drawStr(0, 17, line1);
  _u8g2.setFont(FONT_TINY);
  if (line2)
    _u8g2.drawStr(0, 24, line2);
  drawTrainScene(_u8g2, animMs, 25);
  _u8g2.sendBuffer();
}

void Display::showThrottle(const ThrottleView &v) {
  if (!_present)
    return;
  _u8g2.clearBuffer();

  // --- Top line: headlight state and battery.
  _drawStatusBar(v.headlightOn ? "LIGHT ON" : "LIGHT OFF", v.batteryPercent, v.charging);

  // --- Cab number (left, large).
  _u8g2.setFont(FONT_LABEL);
  // Throttle label (e.g. the line name) above the cab number. Fall back to a
  // smaller font if a label of wide letters doesn't fit beside the arrow.
  const char *label = (v.label && v.label[0]) ? v.label : "CAB";
  if (_u8g2.getStrWidth(label) > 92)
    _u8g2.setFont(FONT_SMALL);
  _u8g2.drawStr(0, 20, label);
  char buf[12];
  snprintf(buf, sizeof buf, "%d", v.address);
  _u8g2.setFont(FONT_BIG_DIGITS);
  _u8g2.drawStr(0, 46, buf);

  // --- Direction (right): a big arrow with FWD / REV under it.
  const int ax = 96, ay = 18; // arrow box 30x16
  if (v.forward) {
    _u8g2.drawBox(ax, ay + 5, 16, 6);
    _u8g2.drawTriangle(ax + 14, ay, ax + 14, ay + 16, ax + 30, ay + 8);
  } else {
    _u8g2.drawBox(ax + 14, ay + 5, 16, 6);
    _u8g2.drawTriangle(ax + 16, ay, ax + 16, ay + 16, ax, ay + 8);
  }
  _u8g2.setFont(FONT_LABEL);
  const char *dir = v.forward ? "FWD" : "REV";
  _u8g2.drawStr(ax + 15 - _u8g2.getStrWidth(dir) / 2, 46, dir);

  // --- Bottom: speed bar or a notice.
  if (v.message) {
    _u8g2.setFont(FONT_LABEL);
    int w = _u8g2.getStrWidth(v.message);
    if (v.messageInverted) {
      _u8g2.drawBox(0, 51, 128, 13);
      _u8g2.setDrawColor(0);
    }
    _u8g2.drawStr((128 - w) / 2, 62, v.message);
    _u8g2.setDrawColor(1);
  } else {
    int pct = (v.speed * 100 + 63) / 126;
    snprintf(buf, sizeof buf, "%3d%%", pct);
    _u8g2.setFont(FONT_LABEL);
    _u8g2.drawStr(0, 62, "SPEED");
    _u8g2.drawStr(128 - _u8g2.getStrWidth(buf), 62, buf);
    const int bx = 36, bw = 64;
    _u8g2.drawFrame(bx, 54, bw, 9);
    int fill = (v.speed * (bw - 4) + 63) / 126;
    if (fill > 0)
      _u8g2.drawBox(bx + 2, 56, fill, 5);
  }
  _u8g2.sendBuffer();
}

void Display::showSetup(const SetupView &v) {
  if (!_present)
    return;
  static const char *const TITLES[SetupView::PageCount] = {"LOCO ADDRESS", "LABEL", "MAX SPEED", "MOMENTUM", "INFO"};
  _u8g2.clearBuffer();

  // Header: page title, plus one dot per page with the current one filled.
  _u8g2.setFont(FONT_LABEL);
  _u8g2.drawStr(0, 9, TITLES[v.page]);
  for (int i = 0; i < SetupView::PageCount; i++) {
    int cx = 128 - (SetupView::PageCount - i) * 8 + 3;
    if (i == v.page)
      _u8g2.drawDisc(cx, 5, 3);
    else
      _u8g2.drawCircle(cx, 5, 3);
  }
  _u8g2.drawHLine(0, 12, 128);

  char buf[24];
  const int valueBaseline = 42;
  switch (v.page) {
  case SetupView::Address: {
    // Draw one digit at a time so the digit being edited can be underlined.
    _u8g2.setFont(FONT_BIG_DIGITS);
    const int digitW = 16;
    const int valueBaseline = 39; // a little higher, to leave room for the underline
    int x = (128 - v.numDigits * digitW) / 2;
    char d[2] = {0, 0};
    for (int i = v.numDigits - 1; i >= 0; i--) {
      int place = 1;
      for (int p = 0; p < i; p++)
        place *= 10;
      d[0] = '0' + (v.address / place) % 10;
      int dx = x + (v.numDigits - 1 - i) * digitW;
      _u8g2.drawStr(dx, valueBaseline, d);
      if (i == v.cursorDigit)
        _u8g2.drawBox(dx, valueBaseline + 3, digitW - 3, 2);
    }
    _u8g2.setFont(FONT_SMALL);
    _u8g2.drawStr(0, 53, "NEXT:digit hold:save");
    break;
  }
  case SetupView::Label: {
    // One fixed-width cell per character; the cell being edited is
    // underlined and blank cells show a dot so the length is visible.
    _u8g2.setFont(FONT_MONO_BIG);
    const int cellW = 12;
    int x0 = (128 - v.labelLength * cellW) / 2;
    char c[2] = {0, 0};
    for (int i = 0; i < v.labelLength; i++) {
      int cx = x0 + i * cellW;
      c[0] = v.label[i] ? v.label[i] : ' ';
      if (c[0] == ' ')
        _u8g2.drawPixel(cx + 4, valueBaseline - 4);
      else
        _u8g2.drawStr(cx + 2, valueBaseline - 4, c);
      if (i == v.labelCursor)
        _u8g2.drawBox(cx + 1, valueBaseline - 1, cellW - 2, 2);
    }
    _u8g2.setFont(FONT_SMALL);
    _u8g2.drawStr(0, 53, "NEXT:letter hold:save");
    break;
  }
  case SetupView::MaxSpeed: {
    snprintf(buf, sizeof buf, "%d", v.maxSpeedPercent);
    _u8g2.setFont(FONT_BIG_DIGITS);
    int w = _u8g2.getStrWidth(buf);
    _u8g2.drawStr(4, valueBaseline, buf);
    _u8g2.setFont(FONT_MEDIUM);
    _u8g2.drawStr(4 + w + 3, valueBaseline, "%");
    // Bar showing the limit.
    const int bx = 72, by = valueBaseline - 18, bw = 54, bh = 14;
    _u8g2.drawFrame(bx, by, bw, bh);
    int fill = (v.maxSpeedPercent * (bw - 4) + 50) / 100;
    _u8g2.drawBox(bx + 2, by + 2, fill, bh - 4);
    _u8g2.setFont(FONT_SMALL);
    _u8g2.drawStr(0, 53, "Top of slider = this");
    break;
  }
  case SetupView::Momentum: {
    _u8g2.setFont(FONT_BIG_DIGITS);
    if (v.momentumMs == 0) {
      _u8g2.setFont(FONT_MEDIUM);
      _u8g2.drawStr(4, valueBaseline - 4, "OFF");
    } else {
      snprintf(buf, sizeof buf, "%d", v.momentumMs);
      int w = _u8g2.getStrWidth(buf);
      _u8g2.drawStr(4, valueBaseline, buf);
      _u8g2.setFont(FONT_SMALL);
      _u8g2.drawStr(4 + w + 4, valueBaseline - 10, "ms per");
      _u8g2.drawStr(4 + w + 4, valueBaseline, "step");
    }
    // Roughly how long the loco takes to reach the guests' top speed.
    _u8g2.setFont(FONT_SMALL);
    if (v.momentumMs > 0) {
      int steps = (126 * v.maxSpeedPercent + 50) / 100;
      long tenths = (long(steps) * v.momentumMs + 50) / 100;
      snprintf(buf, sizeof buf, "0 to max: %ld.%lds", tenths / 10, tenths % 10);
    } else {
      snprintf(buf, sizeof buf, "Instant response");
    }
    _u8g2.drawStr(0, 53, buf);
    break;
  }
  case SetupView::Info: {
    _u8g2.setFont(FONT_SMALL);
    snprintf(buf, sizeof buf, "IP %s", v.ipText ? v.ipText : "(no WiFi)");
    _u8g2.drawStr(0, 23, buf);
    snprintf(buf, sizeof buf, "Battery %.2f V", v.batteryVolts);
    _u8g2.drawStr(0, 33, buf);
    snprintf(buf, sizeof buf, "Slider raw %d", v.sliderRaw);
    _u8g2.drawStr(0, 43, buf);
    snprintf(buf, sizeof buf, "Firmware %s", v.version);
    _u8g2.drawStr(0, 52, buf);
    break;
  }
  }

  // Bottom row: what each of the four keys does, one label above each key
  // (left to right: DIRECTION, HORN, HEADLIGHT, STOP). Hold NEXT to save.
  // While NEXT (save) or PAGE (cancel) is being held, the row becomes a
  // bar that fills up until the hold registers.
  _u8g2.setFont(FONT_TINY);
  _u8g2.drawHLine(0, 55, 128);
  if (v.holdPercent > 0) {
    const char *what = v.holdIsSave ? "SAVING" : "CANCEL";
    int w = (v.holdPercent * 128 + 50) / 100;
    _u8g2.drawBox(0, 56, w, 8);
    _u8g2.setDrawColor(2); // XOR so the text shows on both halves
    _u8g2.setFontMode(1);
    _u8g2.drawStr((128 - _u8g2.getStrWidth(what)) / 2, 63, what);
    _u8g2.setFontMode(0);
    _u8g2.setDrawColor(1);
  } else {
    bool hasCursor = v.page == SetupView::Address || v.page == SetupView::Label;
    const char *keys[4] = {"PAGE", "-", "+", hasCursor ? "NEXT" : "SAVE"};
    for (int i = 0; i < 4; i++) {
      int cx = 16 + i * 32;
      _u8g2.drawStr(cx - _u8g2.getStrWidth(keys[i]) / 2, 63, keys[i]);
      if (i)
        _u8g2.drawVLine(i * 32, 56, 8);
    }
  }
  _u8g2.sendBuffer();
}

void Display::showMessage(const char *title, const char *line) {
  if (!_present)
    return;
  _u8g2.clearBuffer();
  _u8g2.setFont(FONT_MEDIUM);
  if (title)
    _u8g2.drawStr((128 - _u8g2.getStrWidth(title)) / 2, 28, title);
  _u8g2.setFont(FONT_SMALL);
  if (line)
    _u8g2.drawStr((128 - _u8g2.getStrWidth(line)) / 2, 48, line);
  _u8g2.sendBuffer();
}

void Display::powerOff() {
  if (!_present)
    return;
  _u8g2.clearDisplay();
  _u8g2.setPowerSave(1);
}
