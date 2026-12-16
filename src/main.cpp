// Tiburon Railroad Museum - DCC-EX single-locomotive throttle
//
// Hardware: Adafruit ESP32-S3 Feather (#5477), 1.3" OLED (#938), NeoSlider
// (#5295) for speed, with four NeoPixels that light up with it, and buttons for power, direction, horn, headlight and
// stop. Staff settings are reached with a key combination at power-on and
// edited with the same four guest keys.
// With BUTTONS_NEOKEY (the default on this branch) the four guest buttons are
// MX key switches on a NeoKey 1x4 QT (#4980) and the power key is a NeoKey
// socket breakout (#4978) wired straight to the Feather.
//
// See README.md for wiring and operation.

#include <Arduino.h>
#include <DCCEXProtocol.h>
#include <Preferences.h>
#include <WiFi.h>
#include <Wire.h>

#include "driver/rtc_io.h"
#include "esp_sleep.h"

#include "Battery.h"
#include "Button.h"
#include "Display.h"
#include "SeesawBoards.h"
#include "SpeedSlider.h"
#include "config.h"

#if BUTTONS_NEOKEY
#include "NeoKeyPad.h"
#include <Adafruit_NeoPixel.h>
#endif

// ---------------------------------------------------------------------------
// Hardware objects
// ---------------------------------------------------------------------------
Display display;
Battery battery;
#if SLIDER_NEOSLIDER
NeoSliderBoard sliderBoard;
int readSliderRaw() { return sliderBoard.readRaw(); }
#else
int readSliderRaw() { return analogRead(PIN_SPEED_SLIDER); }
#endif
SpeedSlider slider(readSliderRaw, SLIDER_RAW_MIN, SLIDER_RAW_MAX, SLIDER_INVERT, MAX_DCC_SPEED);

Button btnPower(PIN_BTN_POWER);
#if BUTTONS_NEOKEY
// The guest keys live on the NeoKey board; these Button objects only do the
// debouncing and edge detection, fed from keypad.isDown() every loop.
constexpr uint8_t NO_PIN = 255;
Button btnDirection(NO_PIN);
Button btnHorn(NO_PIN);
Button btnStop(NO_PIN);
Button btnHeadlight(NO_PIN);
NeoKeyPad keypad;
Adafruit_NeoPixel powerPixel(1, PIN_POWER_PIXEL_DATA, NEO_GRB + NEO_KHZ800);
#else
Button btnDirection(PIN_BTN_DIRECTION);
Button btnHorn(PIN_BTN_HORN);
Button btnStop(PIN_BTN_STOP);
Button btnHeadlight(PIN_BTN_HEADLIGHT);
#endif

WiFiClient client;
DCCEXProtocol dccex;
Preferences prefs;

// ---------------------------------------------------------------------------
// Throttle state
// ---------------------------------------------------------------------------
enum class AppState { Connecting, Running, Setup };
AppState state = AppState::Connecting;
AppState stateBeforeSetup = AppState::Connecting;

Loco *loco = nullptr;
int locoAddress = DEFAULT_LOCO_ADDRESS;
Direction direction = Forward;
int sentSpeed = 0; // DCC speed step last sent (after the max-speed limit)

// Staff settings, stored in flash.
int maxSpeedPercent = DEFAULT_MAX_SPEED_PERCENT;
int momentumMs = DEFAULT_MOMENTUM_MS;
char locoLabel[LABEL_MAX_LEN + 1] = DEFAULT_LABEL;
bool headlightOn = false;
bool hornOn = false;

// Safety interlock: after power-up, reconnecting, a STOP press or a loco
// change, the train won't move until the slider has been brought back to 0.
enum class LockReason { None, Startup, Stopped };
LockReason lockReason = LockReason::Startup;

unsigned long lastActivity = 0;
unsigned long wifiStartedAt = 0;
unsigned long lastConnectAttempt = 0;
unsigned long lastDraw = 0;

const char *notice = nullptr; // short-lived message on the bottom line
unsigned long noticeUntil = 0;

// Setup-mode editing state
SetupView edit;
constexpr int EDIT_DIGITS = 5;
bool setupKeysArmed = false; // wait for the keys that opened setup to be released
unsigned long setupLastInput = 0;
bool setupComboPossible = true; // the setup combination only works just after power-on

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
void showNotice(const char *text, unsigned long ms = 2000) {
  notice = text;
  noticeUntil = millis() + ms;
}

bool isConnected() { return WiFi.status() == WL_CONNECTED && client.connected(); }

int dirParam(Direction d) { return d == Forward ? 1 : 0; }

/// Send a throttle command straight away (not via the library's batched
/// update), used where the command must go out before something else happens.
void sendImmediateThrottle(int address, int speed, Direction d) {
  char cmd[24];
  snprintf(cmd, sizeof cmd, "t %d %d %d", address, speed, dirParam(d));
  dccex.sendCommand(cmd);
}

void sendImmediateFunction(int address, int function, bool on) {
  char cmd[24];
  snprintf(cmd, sizeof cmd, "F %d %d %d", address, function, on ? 1 : 0);
  dccex.sendCommand(cmd);
}

void lockSlider(LockReason reason) {
  lockReason = reason;
  sentSpeed = 0;
}

void setHeadlight(bool on) {
  headlightOn = on;
  if (!isConnected())
    return;
  if (on)
    dccex.functionOn(loco, HEADLIGHT_FUNCTION);
  else
    dccex.functionOff(loco, HEADLIGHT_FUNCTION);
}

/// Slider position (0..126) to the DCC speed step actually sent, scaled so
/// the top of the slider gives maxSpeedPercent of full speed.
int sliderToDcc(int sliderStep) {
  int maxStep = (MAX_DCC_SPEED * maxSpeedPercent + 50) / 100;
  return (sliderStep * maxStep + MAX_DCC_SPEED / 2) / MAX_DCC_SPEED;
}

/// Send this throttle's momentum setting for its loco to the command station.
void applyMomentum() {
  if (isConnected())
    dccex.setMomentum(loco, momentumMs);
}

/// Copy src into a label: uppercase it, drop characters not in the charset,
/// cut it to LABEL_MAX_LEN and remove leading/trailing spaces.
void cleanLabel(const char *src, char *dst) {
  int n = 0;
  for (const char *p = src; *p && n < LABEL_MAX_LEN; p++) {
    char c = toupper((unsigned char)*p);
    if (strchr(LABEL_CHARSET, c))
      dst[n++] = c;
  }
  dst[n] = '\0';
  while (n > 0 && dst[n - 1] == ' ')
    dst[--n] = '\0';
  int lead = 0;
  while (dst[lead] == ' ')
    lead++;
  if (lead)
    memmove(dst, dst + lead, n - lead + 1);
}

/// Step the character at position i of the label being edited through
/// LABEL_CHARSET (wrapping round).
void stepLabelChar(char *label, int i, int delta) {
  static const char CHARSET[] = LABEL_CHARSET;
  const int n = sizeof(CHARSET) - 1;
  const char *at = strchr(CHARSET, label[i]);
  int idx = at ? int(at - CHARSET) : 0;
  idx = ((idx + delta) % n + n) % n;
  label[i] = CHARSET[idx];
}

int powerOf10(int n) {
  int v = 1;
  while (n-- > 0)
    v *= 10;
  return v;
}

// ---------------------------------------------------------------------------
// Power off (deep sleep). The power button wakes the throttle; waking
// restarts the firmware from setup().
// ---------------------------------------------------------------------------
[[noreturn]] void powerDown(const char *reason) {
  Serial.printf("Powering off: %s\n", reason);
  display.showMessage("Powering off", reason);

  if (isConnected()) {
    if (hornOn)
      sendImmediateFunction(locoAddress, HORN_FUNCTION, false);
    sendImmediateThrottle(locoAddress, 0, direction);
    client.flush();
    delay(150);
    client.stop();
  }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  delay(1500); // let people read the message
  display.powerOff();

#if SLIDER_NEOSLIDER
  sliderBoard.allOff();
#endif
#if BUTTONS_NEOKEY
  keypad.allOff();
  powerPixel.clear();
  powerPixel.show();
  delay(2);
  digitalWrite(PIN_POWER_PIXEL_VCC, LOW); // the pixel draws ~1 mA even when dark
  pinMode(PIN_POWER_PIXEL_DATA, INPUT);   // don't back-power it through the data pin
#else
  for (uint8_t pin : {PIN_LED_POWER, PIN_LED_HEADLIGHT, PIN_LED_DIRECTION, PIN_LED_HORN, PIN_LED_STOP})
    digitalWrite(pin, LOW);
#endif

  // Don't go to sleep while the power button is still held, or it would
  // wake straight back up.
  while (digitalRead(PIN_BTN_POWER) == LOW)
    delay(10);
  delay(50);

#if defined(NEOPIXEL_POWER)
  digitalWrite(NEOPIXEL_POWER, LOW); // on-board NeoPixel isn't used
#endif
#if defined(PIN_I2C_POWER)
  // Cut power to the STEMMA QT devices (OLED and encoder).
  digitalWrite(PIN_I2C_POWER, LOW);
#endif

  gpio_num_t wakePin = static_cast<gpio_num_t>(PIN_BTN_POWER);
  rtc_gpio_pullup_en(wakePin);
  rtc_gpio_pulldown_dis(wakePin);
  esp_sleep_enable_ext0_wakeup(wakePin, 0); // wake when pressed (low)
  esp_deep_sleep_start();
  while (true) {
  }
}

// ---------------------------------------------------------------------------
// Locomotive address
// ---------------------------------------------------------------------------
void selectLoco(int address) {
  if (loco) {
    if (isConnected()) {
      // Make sure the previous loco is left stopped with its horn off.
      if (hornOn)
        sendImmediateFunction(loco->getAddress(), HORN_FUNCTION, false);
      sendImmediateThrottle(loco->getAddress(), 0, direction);
    }
    delete loco;
  }
  locoAddress = address;
  loco = new Loco(locoAddress, LocoSource::LocoSourceEntry);
  direction = Forward;
  hornOn = false;
  lockSlider(LockReason::Startup);
  if (isConnected()) {
    dccex.setThrottle(loco, 0, direction);
    applyMomentum();
    setHeadlight(HEADLIGHT_ON_AT_CONNECT);
  }
}

// ---------------------------------------------------------------------------
// Connection handling
// ---------------------------------------------------------------------------
void startWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false); // lower latency for throttle commands
  char host[24];
  snprintf(host, sizeof host, "throttle-%d", locoAddress);
  WiFi.setHostname(host);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  wifiStartedAt = millis();
}

void onConnected() {
  Serial.println("Connected to EX-CommandStation");
  dccex.connect(&client);
  lockSlider(LockReason::Startup);
  dccex.setThrottle(loco, 0, direction);
  applyMomentum();
  setHeadlight(headlightOn || HEADLIGHT_ON_AT_CONNECT);
  state = AppState::Running;
}

void handleConnecting() {
  if (WiFi.status() != WL_CONNECTED) {
    // Restart the WiFi join if it has been stuck for a while.
    if (millis() - wifiStartedAt > 20000) {
      WiFi.disconnect();
      startWiFi();
    }
    return;
  }
  if (millis() - lastConnectAttempt < 2000)
    return;
  lastConnectAttempt = millis();
  if (client.connect(COMMANDSTATION_IP, COMMANDSTATION_PORT, 2000))
    onConnected();
}

void drawConnecting() {
  char line2[40];
  if (WiFi.status() != WL_CONNECTED) {
    snprintf(line2, sizeof line2, "%s", WIFI_SSID);
    display.showConnecting(locoAddress, "Joining WiFi...", line2, battery.percent(), battery.charging(), millis());
  } else {
    snprintf(line2, sizeof line2, "%s:%d", COMMANDSTATION_IP, COMMANDSTATION_PORT);
    display.showConnecting(locoAddress, "Finding trains...", line2, battery.percent(), battery.charging(), millis());
  }
}

// ---------------------------------------------------------------------------
// Normal running: guest controls
// ---------------------------------------------------------------------------
void handleRunning() {
  if (!isConnected()) {
    Serial.println("Lost connection");
    client.stop();
    hornOn = false;
    lockSlider(LockReason::Startup);
    state = AppState::Connecting;
    return;
  }
  dccex.check();

  // STOP: emergency-stop this loco only, then require the slider back at 0.
  if (btnStop.pressed()) {
    sendImmediateThrottle(locoAddress, -1, direction); // DCC-EX: speed -1 = emergency stop
    dccex.setThrottle(loco, 0, direction);
    lockSlider(LockReason::Stopped);
  }

  // Speed slider.
  if (lockReason != LockReason::None) {
    if (slider.speed() == 0) {
      lockReason = LockReason::None;
    }
  } else if (slider.changed() && sliderToDcc(slider.speed()) != sentSpeed) {
    sentSpeed = sliderToDcc(slider.speed());
    dccex.setThrottle(loco, sentSpeed, direction);
  }

  // Direction: only while stopped.
  if (btnDirection.pressed()) {
    if (sentSpeed == 0) {
      direction = (direction == Forward) ? Reverse : Forward;
      dccex.setThrottle(loco, 0, direction);
    } else {
      showNotice("Stop train first");
    }
  }

  // Horn: sounds while held.
  if (btnHorn.pressed() && !hornOn) {
    hornOn = true;
    dccex.functionOn(loco, HORN_FUNCTION);
  } else if (btnHorn.released() && hornOn) {
    hornOn = false;
    dccex.functionOff(loco, HORN_FUNCTION);
  }

  // Headlight toggle.
  if (btnHeadlight.pressed())
    setHeadlight(!headlightOn);
}

void drawRunning() {
  ThrottleView v;
  v.address = locoAddress;
  // The bar and percentage follow the slider, so the top of the slider reads
  // 100% to guests whatever max-speed limit staff have set.
  v.speed = (lockReason == LockReason::None) ? slider.speed() : 0;
  v.forward = (direction == Forward);
  v.headlightOn = headlightOn;
  v.label = locoLabel;
  v.batteryPercent = battery.percent();
  v.charging = battery.charging();

  static char idleText[32];
  unsigned long idleFor = millis() - lastActivity;
  bool lowBattery = battery.percent() >= 0 && battery.percent() <= BATTERY_WARN_PERCENT && !battery.charging();

  if (notice && millis() < noticeUntil) {
    v.message = notice;
  } else if (idleFor + IDLE_WARNING_MS >= IDLE_TIMEOUT_MS) {
    unsigned long left = (IDLE_TIMEOUT_MS - min(idleFor, IDLE_TIMEOUT_MS) + 999) / 1000;
    snprintf(idleText, sizeof idleText, "Sleeping in %lus", left);
    v.message = idleText;
    v.messageInverted = true;
  } else if (lockReason != LockReason::None && slider.speed() != 0) {
    v.message = (lockReason == LockReason::Stopped) ? "STOPPED: slide to 0" : "Slide speed to 0";
    v.messageInverted = true;
#if SLIDER_NEOSLIDER
  } else if (!sliderBoard.present()) {
    v.message = "Speed slider not found";
    v.messageInverted = true;
#endif
#if BUTTONS_NEOKEY
  } else if (!keypad.present()) {
    v.message = "Button board not found";
    v.messageInverted = true;
#endif
  } else if (lowBattery && (millis() / 2000) % 2) {
    v.message = "BATTERY LOW";
    v.messageInverted = true;
  }
  display.showThrottle(v);
}

// ---------------------------------------------------------------------------
// Setup mode (staff only)
// Open it by holding DIRECTION + STOP while switching on (see loop()). The
// four guest keys then become, left to right:
//   DIRECTION  PAGE  - next page (hold 2 s: leave WITHOUT saving)
//   HORN       -     - decrease the value (hold to repeat)
//   HEADLIGHT  +     - increase the value (hold to repeat)
//   STOP       NEXT  - next digit / letter (hold 2 s: save and leave)
// 60 s with no input leaves setup without saving.
// ---------------------------------------------------------------------------
bool anyGuestKeyDown() {
  return btnDirection.isDown() || btnHorn.isDown() || btnHeadlight.isDown() || btnStop.isDown();
}

void enterSetup() {
  stateBeforeSetup = state;
  if (state == AppState::Running && sentSpeed != 0) {
    dccex.setThrottle(loco, 0, direction);
    lockSlider(LockReason::Startup);
  }
  edit = SetupView();
  edit.page = SetupView::Address;
  edit.address = locoAddress;
  edit.cursorDigit = 0;
  edit.numDigits = EDIT_DIGITS;
  edit.maxSpeedPercent = maxSpeedPercent;
  edit.momentumMs = momentumMs;
  // Label editor works on a fixed-length, space-padded copy.
  edit.labelLength = LABEL_MAX_LEN;
  snprintf(edit.label, sizeof edit.label, "%-*s", LABEL_MAX_LEN, locoLabel);
  edit.labelCursor = 0;
  setupKeysArmed = false;
  setupLastInput = millis();
  state = AppState::Setup;
}

void leaveSetup(bool save) {
  state = (stateBeforeSetup == AppState::Running && isConnected()) ? AppState::Running : AppState::Connecting;
  if (!save) {
    showNotice("Setup cancelled");
    return;
  }
  bool changed = false;
  if (edit.maxSpeedPercent != maxSpeedPercent) {
    maxSpeedPercent = edit.maxSpeedPercent;
    prefs.putInt("maxpct", maxSpeedPercent);
    changed = true;
  }
  if (edit.momentumMs != momentumMs) {
    momentumMs = edit.momentumMs;
    prefs.putInt("mom", momentumMs);
    applyMomentum();
    changed = true;
  }
  char newLabel[LABEL_MAX_LEN + 1];
  cleanLabel(edit.label, newLabel);
  if (strcmp(newLabel, locoLabel) != 0) {
    strcpy(locoLabel, newLabel);
    prefs.putString("label", locoLabel);
    changed = true;
  }
  if (edit.address != locoAddress) {
    prefs.putInt("addr", edit.address);
    selectLoco(edit.address); // also sends momentum for the new loco
    changed = true;
  }
  showNotice(changed ? "Settings saved" : "No change");
}

void handleSetup() {
  if (isConnected())
    dccex.check();

  if (anyGuestKeyDown())
    setupLastInput = millis();
  if (millis() - setupLastInput > SETUP_TIMEOUT_MS) {
    leaveSetup(false);
    return;
  }

  // Ignore the keys that opened setup until they're all released.
  if (!setupKeysArmed) {
    if (!anyGuestKeyDown())
      setupKeysArmed = true;
    return;
  }

  Button &keyPage = btnDirection;
  Button &keyMinus = btnHorn;
  Button &keyPlus = btnHeadlight;
  Button &keyNext = btnStop;

  if (keyNext.heldOnce(SETUP_SAVE_HOLD_MS)) {
    leaveSetup(true);
    return;
  }
  if (keyPage.heldOnce(SETUP_SAVE_HOLD_MS)) {
    leaveSetup(false);
    return;
  }

  // PAGE: next page (wraps around). Acts on release, so a long hold
  // (cancel) doesn't also turn the page.
  if (keyPage.tapped())
    edit.page = (edit.page + 1) % SetupView::PageCount;

  int delta = 0;
  if (keyPlus.repeated())
    delta++;
  if (keyMinus.repeated())
    delta--;
  bool next = keyNext.tapped();

  switch (edit.page) {
  case SetupView::Address:
    if (delta) {
      long v = long(edit.address) + long(delta) * powerOf10(edit.cursorDigit);
      edit.address = constrain(v, (long)MIN_LOCO_ADDRESS, (long)MAX_LOCO_ADDRESS);
    }
    // NEXT walks the cursor from the ones digit leftwards, then wraps.
    if (next)
      edit.cursorDigit = (edit.cursorDigit + 1) % EDIT_DIGITS;
    break;
  case SetupView::Label:
    if (delta)
      stepLabelChar(edit.label, edit.labelCursor, delta);
    if (next)
      edit.labelCursor = (edit.labelCursor + 1) % edit.labelLength;
    break;
  case SetupView::MaxSpeed:
    edit.maxSpeedPercent =
        constrain(edit.maxSpeedPercent + delta * MAX_SPEED_PERCENT_STEP, MIN_MAX_SPEED_PERCENT, 100);
    break;
  case SetupView::Momentum:
    edit.momentumMs = constrain(edit.momentumMs + delta * MOMENTUM_STEP_MS, 0, MAX_MOMENTUM_MS);
    break;
  default:
    break; // Info page is read-only
  }
}

void drawSetup() {
  static char ip[20];
  ip[0] = '\0';
  if (WiFi.status() == WL_CONNECTED)
    snprintf(ip, sizeof ip, "%s", WiFi.localIP().toString().c_str());
  edit.ipText = ip[0] ? ip : nullptr;
  edit.batteryVolts = battery.voltage();
  edit.sliderRaw = slider.raw();
  edit.version = FIRMWARE_VERSION;
  // Hold progress, shown once a hold is clearly more than a tap.
  edit.holdPercent = 0;
  for (bool save : {true, false}) {
    unsigned long held = (save ? btnStop : btnDirection).heldFor();
    if (setupKeysArmed && held > 300) {
      edit.holdPercent = constrain(int(held * 100 / SETUP_SAVE_HOLD_MS), 1, 100);
      edit.holdIsSave = save;
    }
  }
  display.showSetup(edit);
}

// ---------------------------------------------------------------------------
// Start-up diagnostics: list what's on the I2C bus (OLED, encoder, battery
// monitor) on the serial monitor.
// ---------------------------------------------------------------------------
void scanI2C() {
  Serial.println("I2C devices found:");
  int found = 0;
  for (uint8_t addr = 0x08; addr < 0x78; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0)
      continue;
    const char *name = "";
    switch (addr) {
    case OLED_ADDRESS_PRIMARY:
    case OLED_ADDRESS_SECONDARY:
      name = "OLED display";
      break;
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
      name = "seesaw board (NeoKey 1x4 or NeoSlider)";
      break;
    case 0x36:
      name = "MAX17048 battery monitor (on the Feather)";
      break;
    case 0x0B:
      name = "LC709203F battery monitor (on the Feather)";
      break;
    }
    Serial.printf("  0x%02X %s\n", addr, name);
    found++;
  }
  if (!found)
    Serial.println("  none - check the STEMMA QT cables");
}

// ---------------------------------------------------------------------------
// Button LEDs
// ---------------------------------------------------------------------------
// Guest key lights while driving:
//   DIRECTION  green = forward, amber = reverse (dark while connecting)
//   HORN       red while silent, green while the horn sounds
//   HEADLIGHT  red while off, yellow while on
//   STOP       lit while pressed, then flashing until the slider is back at 0
void updateLeds() {
  bool running = (state == AppState::Running);
  bool blink = (millis() / 400) % 2;
  bool stopLit = running && (btnStop.isDown() || (lockReason == LockReason::Stopped && blink));
#if BUTTONS_NEOKEY
  // Power key stays lit; it flashes quickly if the screen wasn't found.
  uint32_t power = (display.present() || (millis() / 150) % 2) ? COLOR_POWER : 0;
  static uint32_t powerShown = 0xFFFFFFFF;
  if (power != powerShown) {
    powerShown = power;
    powerPixel.setPixelColor(0, power);
    powerPixel.show();
  }
  if (!keypad.present())
    return;
  if (state == AppState::Setup) {
    // Each key lit in its setup colour; a held key turns white.
    keypad.setColor(NEOKEY_KEY_DIRECTION, btnDirection.isDown() ? 0xFFFFFF : COLOR_SETUP_PAGE);
    keypad.setColor(NEOKEY_KEY_HORN, btnHorn.isDown() ? 0xFFFFFF : COLOR_SETUP_MINUS);
    keypad.setColor(NEOKEY_KEY_HEADLIGHT, btnHeadlight.isDown() ? 0xFFFFFF : COLOR_SETUP_PLUS);
    keypad.setColor(NEOKEY_KEY_STOP, btnStop.isDown() ? 0xFFFFFF : COLOR_SETUP_NEXT);
  } else if (setupComboPossible && btnDirection.isDown() && btnStop.isDown()) {
    // Setup combination being held at power-on: show that it's been seen.
    for (uint8_t k = 0; k < NeoKeyPad::KEYS; k++)
      keypad.setColor(k, blink ? 0xFFFFFF : 0);
  } else {
    // While finding WiFi / the loco the guest keys stay dark; only the power
    // key is lit.
    keypad.setColor(NEOKEY_KEY_DIRECTION, !running ? 0 : direction == Forward ? COLOR_DIRECTION_FWD : COLOR_DIRECTION_REV);
    keypad.setColor(NEOKEY_KEY_HORN, !running ? 0 : hornOn ? COLOR_HORN_ON : COLOR_HORN_OFF);
    keypad.setColor(NEOKEY_KEY_HEADLIGHT, !running ? 0 : headlightOn ? COLOR_HEADLIGHT_ON : COLOR_HEADLIGHT_OFF);
    keypad.setColor(NEOKEY_KEY_STOP, stopLit ? COLOR_STOP : 0);
  }
  keypad.show();
#else
  // Power light stays on; it flashes quickly if the screen wasn't found.
  digitalWrite(PIN_LED_POWER, display.present() ? HIGH : ((millis() / 150) % 2));
  digitalWrite(PIN_LED_HEADLIGHT, running && headlightOn);
  digitalWrite(PIN_LED_DIRECTION, running);
  digitalWrite(PIN_LED_HORN, running && hornOn);
  digitalWrite(PIN_LED_STOP, stopLit);
#endif
}

// ---------------------------------------------------------------------------
// NeoSlider lights
//   Finding WiFi / the loco  - a blue light sweeps up and down
//   Driving                  - a bar that fills with the speed, in the
//                              direction colour (green forward, amber reverse);
//                              the unlit part glows faintly
//   Waiting for slider at 0  - red lights run down towards zero
//   Setup                    - white bar showing the slider position
// ---------------------------------------------------------------------------
#if SLIDER_NEOSLIDER
uint32_t scaleColor(uint32_t c, float f) {
  f = constrain(f, 0.0f, 1.0f);
  uint8_t r = ((c >> 16) & 0xFF) * f, g = ((c >> 8) & 0xFF) * f, b = (c & 0xFF) * f;
  return (uint32_t(r) << 16) | (uint32_t(g) << 8) | b;
}

void barLights(uint32_t *px, uint32_t color, int step) {
  const float glow = SLIDER_GLOW_PERCENT / 100.0f;
  float level = step * float(NeoSliderBoard::PIXELS) / MAX_DCC_SPEED;
  for (int i = 0; i < NeoSliderBoard::PIXELS; i++)
    px[i] = scaleColor(color, glow + (1.0f - glow) * constrain(level - i, 0.0f, 1.0f));
}

void updateSliderLights() {
  static unsigned long lastFrame = 0;
  if (!sliderBoard.present() || millis() - lastFrame < 30)
    return;
  lastFrame = millis();
  const int n = NeoSliderBoard::PIXELS;
  uint32_t px[NeoSliderBoard::PIXELS] = {};
  unsigned long t = millis();

  switch (state) {
  case AppState::Connecting: {
    // Bounce from end to end once every 1.6 s.
    float phase = (t % 1600) / 1600.0f;
    float pos = (phase < 0.5f ? phase * 2 : (1 - phase) * 2) * (n - 1);
    for (int i = 0; i < n; i++)
      px[i] = scaleColor(COLOR_SLIDER_CONNECTING, 1.0f - fabsf(i - pos));
    break;
  }
  case AppState::Running:
    if (lockReason != LockReason::None && slider.speed() != 0) {
      // A red light runs from the top down to zero, with a short tail.
      int head = n - 1 - int((t / 150) % n);
      px[head] = COLOR_STOP;
      if (head + 1 < n)
        px[head + 1] = scaleColor(COLOR_STOP, 0.25f);
    } else {
      barLights(px, direction == Forward ? COLOR_DIRECTION_FWD : COLOR_DIRECTION_REV, slider.speed());
    }
    break;
  case AppState::Setup:
    barLights(px, COLOR_SLIDER_SETUP, slider.speed());
    break;
  }
  for (int i = 0; i < n; i++)
    sliderBoard.setColor(SLIDER_LEDS_REVERSED ? n - 1 - i : i, px[i]);
  sliderBoard.show();
}
#endif

// ---------------------------------------------------------------------------
// Arduino entry points
// ---------------------------------------------------------------------------
void setup() {
  // Light the power button first so it's obvious the press worked.
#if BUTTONS_NEOKEY
  pinMode(PIN_POWER_PIXEL_VCC, OUTPUT);
  digitalWrite(PIN_POWER_PIXEL_VCC, HIGH);
  delay(5);
  powerPixel.begin();
  powerPixel.setBrightness(KEY_BRIGHTNESS);
  powerPixel.setPixelColor(0, COLOR_POWER);
  powerPixel.show();
#else
  pinMode(PIN_LED_POWER, OUTPUT);
  digitalWrite(PIN_LED_POWER, HIGH);
  for (uint8_t pin : {PIN_LED_HEADLIGHT, PIN_LED_DIRECTION, PIN_LED_HORN, PIN_LED_STOP}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
#endif

  // The wake pin was configured as an RTC pin for deep sleep; hand it back.
  rtc_gpio_deinit(static_cast<gpio_num_t>(PIN_BTN_POWER));

  Serial.begin(115200);
  // Give the serial monitor a moment to connect so start-up messages aren't
  // lost (no wait when USB isn't connected).
  while (!Serial && millis() < 1500)
    delay(10);
  Serial.printf("\nTiburon throttle %s\n", FIRMWARE_VERSION);

#if defined(PIN_I2C_POWER)
  pinMode(PIN_I2C_POWER, OUTPUT);
  digitalWrite(PIN_I2C_POWER, HIGH);
  delay(20);
#endif
  Wire.begin();
  Wire.setClock(400000);
  scanI2C();

  // Find the seesaw boards before starting any of them.
#if SLIDER_NEOSLIDER
  uint8_t sliderAddr = findSeesaw(PID_NEOSLIDER);
#endif
#if BUTTONS_NEOKEY
  btnPower.begin();
  uint8_t keyAddr = findSeesaw(PID_NEOKEY_1X4);
  if (keyAddr && keypad.begin(keyAddr, KEY_BRIGHTNESS)) {
    Serial.printf("NeoKey 1x4 at 0x%02X\n", keyAddr);
    // Quick light check: each key flashes white in turn.
    for (uint8_t k = 0; k < NeoKeyPad::KEYS; k++) {
      keypad.setColor(k, 0xFFFFFF);
      keypad.show();
      delay(90);
      keypad.setColor(k, 0);
    }
    keypad.show();
  } else
    Serial.println("NeoKey 1x4 not found - check the STEMMA QT cable and that it isn't at the same address as the NeoSlider");
#else
  for (Button *b : {&btnPower, &btnDirection, &btnHorn, &btnStop, &btnHeadlight})
    b->begin();
#endif
  // The press that woke us must not immediately count as "hold to power off".
  btnPower.suppressCurrentPress();

  if (!display.begin(OLED_ADDRESS_PRIMARY, OLED_ADDRESS_SECONDARY))
    Serial.println("OLED not found at 0x3D or 0x3C - the power light will flash quickly");
  display.showSplash(FIRMWARE_VERSION);

  battery.begin();
#if SLIDER_NEOSLIDER
  if (sliderAddr && sliderBoard.begin(sliderAddr, SLIDER_BRIGHTNESS))
    Serial.printf("NeoSlider at 0x%02X\n", sliderAddr);
  else
    Serial.println("NeoSlider not found - check the STEMMA QT cable and that it isn't at the same address as the NeoKey 1x4");
#else
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_SPEED_SLIDER, ADC_11db); // full 0-3.3 V range
#endif
  slider.begin();

  prefs.begin("throttle", false);
  int saved = prefs.getInt("addr", DEFAULT_LOCO_ADDRESS);
  if (saved < MIN_LOCO_ADDRESS || saved > MAX_LOCO_ADDRESS)
    saved = DEFAULT_LOCO_ADDRESS;
  locoAddress = saved;
  maxSpeedPercent = constrain(prefs.getInt("maxpct", DEFAULT_MAX_SPEED_PERCENT), MIN_MAX_SPEED_PERCENT, 100);
  momentumMs = constrain(prefs.getInt("mom", DEFAULT_MOMENTUM_MS), 0, MAX_MOMENTUM_MS);
  cleanLabel(prefs.getString("label", DEFAULT_LABEL).c_str(), locoLabel);
  loco = new Loco(locoAddress, LocoSource::LocoSourceEntry);
  Serial.printf("Label \"%s\"\n", locoLabel);
  Serial.printf("Loco address %d, max speed %d%%, momentum %d ms/step\n", locoAddress, maxSpeedPercent,
                momentumMs);

  dccex.setLogStream(&Serial);
  delay(800); // show the splash briefly
  startWiFi();
  lastActivity = millis();
}

void loop() {
#if BUTTONS_NEOKEY
  btnPower.update();
  keypad.update();
  btnDirection.update(keypad.isDown(NEOKEY_KEY_DIRECTION));
  btnHorn.update(keypad.isDown(NEOKEY_KEY_HORN));
  btnStop.update(keypad.isDown(NEOKEY_KEY_STOP));
  btnHeadlight.update(keypad.isDown(NEOKEY_KEY_HEADLIGHT));
#else
  for (Button *b : {&btnPower, &btnDirection, &btnHorn, &btnStop, &btnHeadlight})
    b->update();
#endif
  slider.update();
  battery.update();

  // Diagnostics: report the slider's raw reading on the serial monitor when
  // it moves. Use these numbers to set SLIDER_RAW_MIN / SLIDER_RAW_MAX.
  static int lastRawPrinted = -1000;
  static unsigned long lastRawPrintAt = 0;
  if (abs(slider.raw() - lastRawPrinted) > SLIDER_RAW_MAX / 100 && millis() - lastRawPrintAt > 250) {
    lastRawPrinted = slider.raw();
    lastRawPrintAt = millis();
    Serial.printf("Slider raw %4d -> speed %3d%s\n", slider.raw(), slider.speed(),
                  lockReason != LockReason::None ? "  (waiting for slider at 0)" : "");
  }

  // Anything a person does counts as activity for the idle timer.
  if (btnPower.isDown() || btnDirection.isDown() || btnHorn.isDown() || btnStop.isDown() || btnHeadlight.isDown() ||
      slider.changed())
    lastActivity = millis();

  // Power button: hold to switch off.
  if (btnPower.heldOnce(POWER_HOLD_MS))
    powerDown("Thanks for visiting!");

  if (millis() - lastActivity >= IDLE_TIMEOUT_MS)
    powerDown("Idle for 5 minutes");

  // Battery protection. The battery class only reports empty after several
  // low readings in a row; also give the readings 10 s to settle after boot.
  if (millis() > 10000 && battery.empty())
    powerDown("Batteries flat");

  // Staff setup: hold DIRECTION + STOP while switching on. Both keys must be
  // down within SETUP_COMBO_WINDOW_MS of power-on and then held together for
  // SETUP_HOLD_MS. After that window the combination does nothing, so guests
  // pressing keys while driving can't open setup.
  if (setupComboPossible && state != AppState::Setup) {
    bool both = btnDirection.isDown() && btnStop.isDown();
    if (both && min(btnDirection.heldFor(), btnStop.heldFor()) >= SETUP_HOLD_MS) {
      setupComboPossible = false;
      enterSetup();
    } else if (!both && millis() > SETUP_COMBO_WINDOW_MS) {
      setupComboPossible = false;
    }
  }

  switch (state) {
  case AppState::Connecting:
    handleConnecting();
    break;
  case AppState::Running:
    handleRunning();
    break;
  case AppState::Setup:
    handleSetup();
    break;
  }

  updateLeds();
#if SLIDER_NEOSLIDER
  updateSliderLights();
#endif

  // Redraw 10 times a second, or 25 while the train animation is playing.
  unsigned long drawEvery = (state == AppState::Connecting) ? 40 : 100;
  if (millis() - lastDraw >= drawEvery) {
    lastDraw = millis();
    switch (state) {
    case AppState::Connecting:
      drawConnecting();
      break;
    case AppState::Running:
      drawRunning();
      break;
    case AppState::Setup:
      drawSetup();
      break;
    }
  }
}
