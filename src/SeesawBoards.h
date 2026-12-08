#pragma once
#include <Arduino.h>
#include <Adafruit_seesaw.h>
#include <seesaw_neopixel.h>

/// Seesaw boards on the STEMMA QT chain are told apart by their Adafruit
/// product ID rather than a fixed address, so it doesn't matter which board
/// had its address jumper changed. (The NeoKey 1x4 and the NeoSlider both
/// ship at 0x30, so one of them must be moved; see README.)
constexpr uint16_t PID_NEOKEY_1X4 = 4980;
constexpr uint16_t PID_NEOSLIDER = 5295;

/// Look for a seesaw board with the given product ID at 0x30..0x33 (the
/// addresses the A0/A1 jumpers give). Returns its address, or 0 if absent.
uint8_t findSeesaw(uint16_t productId);

/// Adafruit NeoSlider (#5295): 75 mm slide potentiometer with four
/// NeoPixels, read over I2C through its seesaw chip.
class NeoSliderBoard {
public:
  static constexpr uint8_t PIXELS = 4;

  bool begin(uint8_t address, uint8_t brightness);
  bool present() const { return _present; }

  /// Slider position, 0..1023, or -1 if the read failed.
  int readRaw();

  /// Set a pixel (0xRRGGBB); sent by show(), only if something changed.
  void setColor(uint8_t i, uint32_t rgb);
  void show();
  void allOff();

private:
  static constexpr uint8_t ANALOG_PIN = 18; // seesaw pin wired to the wiper
  static constexpr uint8_t PIXEL_PIN = 14;  // seesaw pin driving the NeoPixels
  Adafruit_seesaw _ss;
  seesaw_NeoPixel _pixels{PIXELS, PIXEL_PIN, NEO_GRB + NEO_KHZ800};
  bool _present = false;
  uint32_t _wanted[PIXELS] = {};
  uint32_t _shown[PIXELS] = {};
  bool _dirty = false;
};
