#pragma once
#include <Arduino.h>
#include <U8g2lib.h>

/// Everything the main throttle screen shows.
struct ThrottleView {
  int address = 0;
  int speed = 0;          // 0..126 DCC speed step
  bool forward = true;
  bool headlightOn = false;
  int batteryPercent = -1; // -1 = unknown
  bool charging = false;
  const char *message = nullptr; // bottom-line notice, or nullptr for the speed bar
  bool messageInverted = false;  // draw the notice white-on-black for emphasis
};

class Display {
public:
  bool begin(uint8_t primaryAddress, uint8_t secondaryAddress);
  bool present() const { return _present; }

  void showSplash(const char *version);
  void showConnecting(int address, const char *line1, const char *line2, int batteryPercent, bool charging);
  void showThrottle(const ThrottleView &v);
  void showSetup(int address, int cursorDigit, int numDigits, const char *ipText);
  void showMessage(const char *title, const char *line);
  void powerOff();

private:
  void _drawBattery(int x, int y, int percent, bool charging);
  void _drawStatusBar(const char *left, int batteryPercent, bool charging);

  U8G2_SSD1306_128X64_NONAME_F_HW_I2C _u8g2{U8G2_R0, U8X8_PIN_NONE};
  bool _present = false;
};
