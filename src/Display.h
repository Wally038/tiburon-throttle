#pragma once
#include <Arduino.h>
#include <U8g2lib.h>

/// Everything the main throttle screen shows.
struct ThrottleView {
  const char *label = nullptr; // shown above the cab number ("CAB" if empty)
  int address = 0;
  int speed = 0;          // 0..126 DCC speed step
  bool forward = true;
  bool headlightOn = false;
  int batteryPercent = -1; // -1 = unknown
  bool charging = false;
  const char *message = nullptr; // bottom-line notice, or nullptr for the speed bar
  bool messageInverted = false;  // draw the notice white-on-black for emphasis
};

/// Staff setup mode, driven by the four guest keys (PAGE, -, +, NEXT).
struct SetupView {
  enum Page { Address = 0, Label, MaxSpeed, Momentum, Info, PageCount };
  int page = Address;
  int address = 0;
  int cursorDigit = 0; // address digit being edited (0 = ones)
  int numDigits = 5;
  char label[16] = "";  // padded with spaces to the full editable length
  int labelLength = 10; // editable positions
  int labelCursor = 0;  // position being edited
  int maxSpeedPercent = 100;
  int momentumMs = 0;
  // 0 normally; 1..100 while NEXT (save) or PAGE (cancel) is being held.
  int holdPercent = 0;
  bool holdIsSave = true;
  // Info page (read-only)
  const char *ipText = nullptr;
  float batteryVolts = 0;
  int sliderRaw = 0;
  const char *version = "";
};

class Display {
public:
  bool begin(uint8_t primaryAddress, uint8_t secondaryAddress);
  bool present() const { return _present; }

  void showSplash(const char *version);
  /// "Joining WiFi..." / "Finding trains..." screen with a train animation;
  /// animMs drives the animation (pass millis()).
  void showConnecting(int address, const char *line1, const char *line2, int batteryPercent, bool charging,
                      unsigned long animMs);
  void showThrottle(const ThrottleView &v);
  void showSetup(const SetupView &v);
  void showMessage(const char *title, const char *line);
  void powerOff();

private:
  void _drawBattery(int x, int y, int percent, bool charging);
  void _drawStatusBar(const char *left, int batteryPercent, bool charging);

  U8G2_SSD1306_128X64_NONAME_F_HW_I2C _u8g2{U8G2_R0, U8X8_PIN_NONE};
  bool _present = false;
};
