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
// set with the hidden encoder is stored in flash and survives power-off.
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
// Raw ADC readings (0-4095) treated as the ends of travel. Readings beyond
// these are clamped, which gives a small dead zone at each end so "zero" and
// "full" are easy to hit. Adjust if your slider doesn't reach 0 or 126.
#ifndef SLIDER_RAW_MIN
#define SLIDER_RAW_MIN 120
#endif
#ifndef SLIDER_RAW_MAX
#define SLIDER_RAW_MAX 3950
#endif
// Set true if pushing the slider away from the user reads lower.
#ifndef SLIDER_INVERT
#define SLIDER_INVERT false
#endif
#define MAX_DCC_SPEED 126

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

// ----- Setup mode (hidden encoder) -------------------------------------------
#define SETUP_HOLD_MS 3000UL      // hold centre button this long to enter setup
#define SETUP_TIMEOUT_MS 60000UL  // leave setup without saving after inactivity

// ----- Pins: Adafruit ESP32-S3 Feather (#5477) ------------------------------
// I2C (STEMMA QT): SDA = GPIO3, SCL = GPIO4. The OLED, the ANO encoder and the
// on-board battery monitor all share this bus.
//
// Buttons are wired between the pin and GND (internal pull-ups are used).
// The Feather's silkscreen labels "5, 6, 9 ..." are the GPIO numbers.
#define PIN_BTN_POWER 5      // "5"  - rugged metal button (also wakes from sleep)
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

// Slider wiper. Must be an ADC1 pin: ADC2 can't be read while WiFi is on.
// "A5" is GPIO8, which is on ADC1.
#define PIN_SPEED_SLIDER 8   // "A5"

// ----- I2C addresses ---------------------------------------------------------
#define OLED_ADDRESS_PRIMARY 0x3D   // Adafruit #938 default
#define OLED_ADDRESS_SECONDARY 0x3C // if the address jumper has been changed
#define ANO_ADDRESS 0x49            // Adafruit #6310 default

#define FIRMWARE_VERSION "1.2.0"
