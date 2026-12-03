#include "Display.h"
#include <Wire.h>

namespace {
bool i2cDevicePresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

constexpr const uint8_t *FONT_SMALL = u8g2_font_6x10_tf;
constexpr const uint8_t *FONT_LABEL = u8g2_font_helvB08_tf;
constexpr const uint8_t *FONT_MEDIUM = u8g2_font_helvB12_tf;
constexpr const uint8_t *FONT_BIG_DIGITS = u8g2_font_logisoso24_tn;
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
  _u8g2.setFont(FONT_SMALL);
  if (left)
    _u8g2.drawStr(0, 8, left);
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

void Display::showConnecting(int address, const char *line1, const char *line2, int batteryPercent, bool charging) {
  if (!_present)
    return;
  _u8g2.clearBuffer();
  char cab[16];
  snprintf(cab, sizeof cab, "CAB %d", address);
  _drawStatusBar(cab, batteryPercent, charging);
  _u8g2.setFont(FONT_MEDIUM);
  if (line1)
    _u8g2.drawStr(0, 34, line1);
  _u8g2.setFont(FONT_SMALL);
  if (line2)
    _u8g2.drawStr(0, 52, line2);
  _u8g2.sendBuffer();
}

void Display::showThrottle(const ThrottleView &v) {
  if (!_present)
    return;
  _u8g2.clearBuffer();

  // --- Top line: headlight state and battery.
  _drawStatusBar(v.headlightOn ? "LIGHT ON" : "", v.batteryPercent, v.charging);

  // --- Cab number (left, large).
  _u8g2.setFont(FONT_LABEL);
  _u8g2.drawStr(0, 20, "CAB");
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

void Display::showSetup(int address, int cursorDigit, int numDigits, const char *ipText) {
  if (!_present)
    return;
  _u8g2.clearBuffer();
  _u8g2.setFont(FONT_LABEL);
  _u8g2.drawStr(0, 10, "SETUP: LOCO ADDRESS");

  // Draw the address one digit at a time so the cursor digit can be underlined.
  _u8g2.setFont(FONT_BIG_DIGITS);
  const int digitW = 16;
  int x = (128 - numDigits * digitW) / 2;
  int value = address;
  char d[2] = {0, 0};
  for (int i = numDigits - 1; i >= 0; i--) {
    int place = 1;
    for (int p = 0; p < i; p++)
      place *= 10;
    d[0] = '0' + (value / place) % 10;
    int dx = x + (numDigits - 1 - i) * digitW;
    _u8g2.drawStr(dx, 40, d);
    if (i == cursorDigit)
      _u8g2.drawBox(dx, 43, digitW - 3, 2);
  }

  _u8g2.setFont(FONT_SMALL);
  _u8g2.drawStr(0, 54, "Turn:+/-  <>:digit");
  _u8g2.drawStr(0, 63, "Centre: save");
  if (ipText)
    _u8g2.drawStr(128 - _u8g2.getStrWidth(ipText), 63, ipText);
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
