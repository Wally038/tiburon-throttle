#pragma once
// ---------------------------------------------------------------------------
// Tiburon Railroad Museum throttle - build-time configuration
//
// Site-specific values (WiFi name/password, command station IP) belong in
// include/myConfig.h, which is not committed. Copy include/myConfig.example.h
// to include/myConfig.h and edit it. Anything defined there overrides the
// defaults below.
// ---------------------------------------------------------------------------

#if __has_include("myConfig.h")
#include "myConfig.h"
#endif

#include <Arduino.h>

// ----- Network / command station -------------------------------------------
#ifndef WIFI_SSID
#define WIFI_SSID "DCCEX_xxxxxx"
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "PASS_xxxxxx"
#endif
#ifndef COMMANDSTATION_IP
#define COMMANDSTATION_IP "192.168.4.1"
#endif
#ifndef COMMANDSTATION_PORT
#define COMMANDSTATION_PORT 2560
#endif

// ----- Locomotive defaults --------------------------------------------------
// Address used the very first time a throttle boots. After that, the address
// set in staff setup mode is stored in flash and survives power-off.
#ifndef DEFAULT_LOCO_ADDRESS
#define DEFAULT_LOCO_ADDRESS 3
#endif
#define MIN_LOCO_ADDRESS 1
#define MAX_LOCO_ADDRESS 10239

#ifndef HEADLIGHT_FUNCTION
#define HEADLIGHT_FUNCTION 0
#endif
#ifndef HORN_FUNCTION
#define HORN_FUNCTION 2
#endif
// Turn the headlight on automatically when the throttle connects.
#ifndef HEADLIGHT_ON_AT_CONNECT
#define HEADLIGHT_ON_AT_CONNECT true
#endif

// ----- Power management -----------------------------------------------------
#ifndef IDLE_TIMEOUT_MS
#define IDLE_TIMEOUT_MS (5UL * 60UL * 1000UL) // 5 minutes
#endif
// Show a countdown on screen for this long before powering off.
#ifndef IDLE_WARNING_MS
#define IDLE_WARNING_MS (30UL * 1000UL)
#endif
// Hold the power button this long to switch off.
#ifndef POWER_HOLD_MS
#define POWER_HOLD_MS 1500UL
#endif
// ----- Battery ---------------------------------------------------------------
// BATTERY_NIMH_3AA: three rechargeable NiMH AA cells in a holder plugged
//                   into the Feather's JST battery connector (default).
// BATTERY_LIPO:     a single 3.7 V LiPo cell, charged by the Feather.
#define BATTERY_NIMH_3AA 1
#define BATTERY_LIPO 2
#ifndef BATTERY_TYPE
#define BATTERY_TYPE BATTERY_NIMH_3AA
#endif

// Show "BATTERY LOW" at or below this percentage.
#ifndef BATTERY_WARN_PERCENT
#define BATTERY_WARN_PERCENT 15
#endif
// Switch off when the smoothed pack voltage stays below this. For 3 x NiMH
// this is 1.1 V per cell: lower than that, the Feather's 3.3 V regulator
// can't keep WiFi running reliably, and the cells are nearly flat anyway.
#ifndef BATTERY_CUTOFF_VOLTS
#if BATTERY_TYPE == BATTERY_NIMH_3AA
#define BATTERY_CUTOFF_VOLTS 3.30f
#else
#define BATTERY_CUTOFF_VOLTS 3.40f
#endif
#endif

// ----- Speed slider ---------------------------------------------------------
// 1 = Adafruit NeoSlider (#5295) on the STEMMA QT chain, with four NeoPixels
//     that light up with the speed.
// 0 = plain slide potentiometer (#4219) on analog pin "A5".
#ifndef SLIDER_NEOSLIDER
#define SLIDER_NEOSLIDER 1
#endif

// Raw readings treated as the ends of travel (NeoSlider 0-1023, analog pin
// 0-4095). Readings beyond these are clamped, which gives a small dead zone at
// each end so "zero" and "full" are easy to hit. The serial monitor and the
// INFO setup page show the raw reading, for adjusting these.
#if SLIDER_NEOSLIDER
#ifndef SLIDER_RAW_MIN
#define SLIDER_RAW_MIN 20
#endif
#ifndef SLIDER_RAW_MAX
#define SLIDER_RAW_MAX 1000
#endif
#else
#ifndef SLIDER_RAW_MIN
#define SLIDER_RAW_MIN 120
#endif
#ifndef SLIDER_RAW_MAX
#define SLIDER_RAW_MAX 3950
#endif
#endif
// Set true if pushing the slider away from the user reads lower.
#ifndef SLIDER_INVERT
#define SLIDER_INVERT false
#endif
#define MAX_DCC_SPEED 126

// NeoSlider lights. Set SLIDER_LEDS_REVERSED true if the speed bar fills
// from the wrong end (from the top of the slider rather than the zero end).
#ifndef SLIDER_LEDS_REVERSED
#define SLIDER_LEDS_REVERSED false
#endif
#ifndef SLIDER_BRIGHTNESS
#define SLIDER_BRIGHTNESS 80 // 0-255
#endif
#define SLIDER_GLOW_PERCENT 15             // unlit part of the bar, % of full
#define COLOR_SLIDER_CONNECTING 0x0040FF   // sweep while finding WiFi / the loco
#define COLOR_SLIDER_SETUP 0xFFFFFF        // in setup: shows the slider position

// ----- Throttle label ----------------------------------------------------------
// Short name shown above the cab number on the guest screen (e.g. which line
// this throttle runs). Staff change it in setup mode; this is the value on
// the very first boot. Up to LABEL_MAX_LEN characters from LABEL_CHARSET.
#ifndef DEFAULT_LABEL
#define DEFAULT_LABEL "TIBURON"
#endif
#define LABEL_MAX_LEN 10
// Characters offered when editing, in Up/Down order. Starts with a space.
#define LABEL_CHARSET " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.&/'"

// ----- Guest limits (staff can change these in setup mode) -------------------
// Top of the slider gives this percentage of full DCC speed. Lower it to
// keep guests from running trains flat out.
#ifndef DEFAULT_MAX_SPEED_PERCENT
#define DEFAULT_MAX_SPEED_PERCENT 100
#endif
#define MIN_MAX_SPEED_PERCENT 10
#define MAX_SPEED_PERCENT_STEP 5

// Momentum sent to the EX-CommandStation with <m cab ms>, in milliseconds per
// speed step (0 = off). 40 ms/step takes about 5 s from stop to full speed.
// Needs an EX-CommandStation version that supports momentum.
#ifndef DEFAULT_MOMENTUM_MS
#define DEFAULT_MOMENTUM_MS 0
#endif
#define MAX_MOMENTUM_MS 250
#define MOMENTUM_STEP_MS 5

// ----- Setup mode (staff only) ------------------------------------------------
// Open setup by holding DIRECTION + STOP while switching on. Both keys must be
// down within SETUP_COMBO_WINDOW_MS of power-on, then held together for
// SETUP_HOLD_MS. Later in a session the combination does nothing.
#ifndef SETUP_HOLD_MS
#define SETUP_HOLD_MS 2000UL
#endif
#ifndef SETUP_COMBO_WINDOW_MS
#define SETUP_COMBO_WINDOW_MS 6000UL
#endif
#define SETUP_SAVE_HOLD_MS 2000UL // in setup: hold NEXT to save, hold PAGE to cancel
#define SETUP_TIMEOUT_MS 60000UL  // leave setup without saving after inactivity

// ----- Buttons -----------------------------------------------------------------
// BUTTONS_NEOKEY 1: the four guest keys are MX-style key switches on an
//   Adafruit NeoKey 1x4 QT (#4980) on the STEMMA QT chain, lit by its RGB
//   NeoPixels; the power key is a NeoKey socket breakout (#4978) wired to
//   Feather pins. Shallow: about 8-10 mm behind the panel.
// BUTTONS_NEOKEY 0: the original 16 mm illuminated panel buttons, each wired
//   to its own switch and LED pins (see below).
#ifndef BUTTONS_NEOKEY
#define BUTTONS_NEOKEY 1
#endif

// Which NeoKey 1x4 key (0 = leftmost, "A" on the board) does what.
#ifndef NEOKEY_KEY_DIRECTION
#define NEOKEY_KEY_DIRECTION 0
#endif
#ifndef NEOKEY_KEY_HORN
#define NEOKEY_KEY_HORN 1
#endif
#ifndef NEOKEY_KEY_HEADLIGHT
#define NEOKEY_KEY_HEADLIGHT 2
#endif
#ifndef NEOKEY_KEY_STOP
#define NEOKEY_KEY_STOP 3
#endif

// Key light brightness, 0-255. The colours below are scaled by this.
#ifndef KEY_BRIGHTNESS
#define KEY_BRIGHTNESS 150
#endif
// Key colours as 0xRRGGBB.
#define COLOR_POWER 0x00FF00          // power key while on
#define COLOR_DIRECTION_FWD 0x00FF00  // direction key: green = forward
#define COLOR_DIRECTION_REV 0xFF6000  //                amber = reverse
// HORN and HEADLIGHT show red when off, and their own colour when active.
// STOP lights only while that function is active.
#define COLOR_HORN_OFF 0xFF0000       // horn key: red while silent...
#define COLOR_HORN_ON 0x00FF00        // ...green while the horn sounds
#define COLOR_HEADLIGHT_OFF 0xFF0000  // headlight key: red while off...
#define COLOR_HEADLIGHT_ON 0xFFC000   // ...yellow while the headlight is on
#define COLOR_STOP 0xFF0000           // stop key (flashes until the slider is back at 0)
// Key colours in setup mode (white while held).
#define COLOR_SETUP_PAGE 0x8000FF     // DIRECTION key = PAGE (purple)
#define COLOR_SETUP_MINUS 0xFF2000    // HORN key = minus (orange-red)
#define COLOR_SETUP_PLUS 0x0080FF     // HEADLIGHT key = plus (blue)
#define COLOR_SETUP_NEXT 0x00FF00     // STOP key = NEXT / hold to save (green)

// ----- Pins: Adafruit ESP32-S3 Feather (#5477) ------------------------------
// I2C (STEMMA QT): SDA = GPIO3, SCL = GPIO4. The OLED, the NeoKey 1x4
// and the on-board battery monitor all share this bus.
// The Feather's silkscreen labels "5, 6, 9 ..." are the GPIO numbers.

// Power key. Always on a Feather pin: only a pin can wake the ESP32 from
// deep sleep. Wired between the pin and GND (internal pull-up is used).
// On the NeoKey breakout: pad "A" to this pin, pad "C" to GND.
#define PIN_BTN_POWER 5 // "5"

#if BUTTONS_NEOKEY
// Power key's NeoPixel on the NeoKey breakout: data into pad "I", and power
// into pad "+" from a pin, so the pixel is fully off (no standby drain) while
// the throttle sleeps.
#define PIN_POWER_PIXEL_DATA 12 // "12" -> breakout pad "I"
#define PIN_POWER_PIXEL_VCC 18  // "A0" -> breakout pad "+"
#else
// Original panel buttons, wired between the pin and GND.
#define PIN_BTN_DIRECTION 6  // "6"
#define PIN_BTN_HORN 9       // "9"
#define PIN_BTN_STOP 10      // "10"
#define PIN_BTN_HEADLIGHT 11 // "11" - yellow button
// Button LEDs, driven high to light.
#define PIN_LED_POWER 12     // "12" - green ring on the power button
#define PIN_LED_HEADLIGHT 13 // "13" - yellow button (also lights the on-board red LED)
#define PIN_LED_DIRECTION 18 // "A0"
#define PIN_LED_HORN 17      // "A1"
#define PIN_LED_STOP 16      // "A2"
#endif

#if !SLIDER_NEOSLIDER
// Analog slider wiper. Must be an ADC1 pin: ADC2 can't be read while WiFi is
// on. "A5" is GPIO8, which is on ADC1.
#define PIN_SPEED_SLIDER 8   // "A5"
#endif

// ----- I2C addresses ---------------------------------------------------------
#define OLED_ADDRESS_PRIMARY 0x3D   // Adafruit #938 default
#define OLED_ADDRESS_SECONDARY 0x3C // if the address jumper has been changed
// The NeoKey 1x4 and the NeoSlider both ship at 0x30; close the A0 jumper on
// one of them (0x31). The firmware finds each board at 0x30-0x33 by its
// product ID, so it doesn't matter which one you change.

#define FIRMWARE_VERSION "1.5.0-neokey"
