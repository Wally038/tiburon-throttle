# Tiburon Railroad Museum DCC-EX Throttle

A simple, guest-friendly WiFi throttle for a DCC-EX EX-CommandStation. Each
throttle runs **one locomotive**. Guests get a speed slider and four buttons.
Museum staff can change the locomotive's cab number with a covered
navigation wheel.

Inspired by [DCCEXSimpleThrottle](https://github.com/peteGSX-Projects/DCCEXSimpleThrottle).
It uses the same [DCCEXProtocol](https://github.com/DCC-EX/DCCEXProtocol)
library but is written from scratch around physical controls instead of menus.

## Features

- **Screen:** cab number, speed (percent and bar), direction (arrow plus FWD/REV),
  battery level, and headlight state.
- **Slider sets speed.** After power-on, reconnecting, a STOP press or an
  address change, the train won't move until the slider has gone back to 0.
- **Direction button** works only while stopped. Otherwise the screen shows "Stop train first".
- **Horn** (F2) sounds while held. **Yellow headlight button** toggles F0.
- **STOP** emergency-stops this throttle's loco only (`<t cab -1 dir>`). The other
  four lines keep running.
- **Power button** lights up while the throttle is on. Hold it 1.5 s to switch off.
- **Idle shutdown:** after 5 minutes with no input, a 30-second countdown shows,
  then the loco is stopped and the throttle switches itself off (deep sleep,
  with the screen and encoder unpowered).
- **Low battery:** "BATTERY LOW" flashes at 15%. When the AA pack is flat
  (below 3.3 V) the throttle stops the loco and switches itself off.
- **Staff setup:** the loco address is set with the covered ANO wheel and stored in flash.

## Parts (per throttle)

| Qty | Part | Adafruit # |
|---|---|---|
| 1 | ESP32-S3 Feather, 4MB Flash / 2MB PSRAM, STEMMA QT | 5477 |
| 1 | 3 x AA battery holder with on/off switch and JST-PH plug | 4779 (or 3287 with belt clip) |
| 3 | Rechargeable NiMH AA cells (low self-discharge, e.g. Eneloop) | |
| 1 | Monochrome 1.3" 128x64 OLED, STEMMA QT | 938 |
| 1 | ANO rotary navigation encoder to I2C adapter (assembled) | 6310 |
| 1 | Rugged metal pushbutton, green LED ring, momentary (POWER) | 560 |
| 1 | 16 mm illuminated pushbutton, momentary (DIRECTION) | 1440 |
| 1 | 16 mm illuminated pushbutton, momentary (HORN) | 1441 |
| 1 | 16 mm illuminated pushbutton, red, momentary (STOP) | 1439 |
| 1 | 16 mm illuminated pushbutton, **yellow**, momentary (HEADLIGHT) | choose the yellow version |
| 1 | Slide potentiometer, 75 mm, 10 kΩ | 4219 |
| 2 | STEMMA QT / Qwiic cables | e.g. 4210 |

Some early ESP32-S3 Feathers have an LC709203F battery monitor instead of a
MAX17048. The firmware detects either one.

## Wiring

All buttons connect between the listed pin and **GND**; the firmware turns on
the internal pull-ups. The Feather's pin labels are shown in quotes.

| Function | Feather pin | GPIO | Notes |
|---|---|---|---|
| OLED + ANO encoder | STEMMA QT port | SDA 3 / SCL 4 | Chain the OLED and ANO adapter with STEMMA QT cables |
| Power button switch | "5" | 5 | Also wakes the throttle from sleep |
| Direction button switch | "6" | 6 | |
| Horn button switch | "9" | 9 | |
| Stop button switch | "10" | 10 | |
| Headlight button switch | "11" | 11 | |
| Power button LED + | "12" | 12 | LED − to GND |
| Headlight button LED + | "13" | 13 | Also lights the Feather's red LED |
| Direction button LED + | "A0" | 18 | |
| Horn button LED + | "A1" | 17 | |
| Stop button LED + | "A2" | 16 | |
| Slider wiper (middle pin) | "A5" | 8 | Slider ends go to **3V** and **GND** |
| 3 x AA pack | JST battery port | | See the warnings under Power |

Pins "A3", "A4", TX, RX, SCK, MOSI and MISO are left free for later.

**Button LEDs:** the firmware drives each LED directly from a 3.3 V pin.
Before final assembly, check on the bench that each button's LED is bright
enough at 3.3 V and draws no more than about 20 mA. If an LED is too dim
(for example, one meant for 5–12 V), power it from the Feather's **BAT** pin
through a small N-channel MOSFET (such as a 2N7000 or AO3400), with the gate
on the pin listed above.

**Slider direction:** if pushing the slider "up" makes the speed go down,
swap the two end wires or set `SLIDER_INVERT true` in `myConfig.h`.

### Power

The throttle runs on **three rechargeable NiMH AA cells** in a holder
plugged into the Feather's JST battery connector (3.6 V nominal, up to about
4.2 V fresh off the charger). The Feather's 3.3 V regulator runs from that
directly.

> **Important: switch the AA pack off (or unplug it) before connecting USB.**
> The Feather's built-in charger is designed only for LiPo cells. If USB is
> plugged in while the AA pack is connected, it will try to charge the AAs as if
> they were a LiPo. That isn't safe for NiMH cells, and alkaline cells must
> never be charged. Charge the AAs in an external NiMH charger. When
> programming the throttle, turn the holder's switch to OFF first; the Feather
> runs from USB alone.

> **Check the plug polarity before connecting.** Adafruit's 3 x AA holders
> (#4779, #3287) use the same polarity as their LiPo batteries and plug straight
> in. Many other AA holders with JST plugs are wired the other way round, and
> reversed polarity will destroy the Feather. With any other holder, check the
> red (+) wire lines up with the **+** mark printed beside the Feather's battery
> connector before plugging in.

**Battery level:** the Feather's battery monitor chip estimates percentage
for a LiPo, which is wrong for NiMH. The firmware therefore works out the
percentage from the pack voltage, using a typical NiMH discharge curve
(`src/Battery.cpp`). NiMH holds about 1.2 V per cell for most of its life and
then drops fast, so expect the reading to sit in the middle for a long time
and then fall quickly near the end. It reaches 0% at 3.3 V (1.1 V per
cell), where the throttle switches off. Below that, the regulator can't
reliably keep WiFi running.

Non-rechargeable alkaline AAs will also run the throttle (they start higher,
around 4.5–4.8 V, which the Feather tolerates), but the percentage shown will
be less accurate. **Never plug in USB with alkalines connected.**

**Off and standby:** when "off", the ESP32 is in deep sleep and the I2C power
rail (OLED and encoder) and button LEDs are switched off. The standby drain
is small next to the cells' own self-discharge, so a throttle left "off"
overnight is fine. For storage, or when swapping cells, use the holder's
on/off switch.

To go back to a LiPo battery instead, set `BATTERY_TYPE BATTERY_LIPO` in
`include/myConfig.h`. The Feather will then charge it over USB-C.

## Building and flashing

1. Install [VS Code](https://code.visualstudio.com/) with the
   [PlatformIO extension](https://platformio.org/install/ide?install=vscode).
2. Copy `include/myConfig.example.h` to `include/myConfig.h` and enter the
   command station's WiFi name, password and IP address (an EX-CommandStation
   in access-point mode is usually `192.168.4.1`, port `2560`).
3. Plug the Feather in by USB-C, then choose **PlatformIO: Upload**.
   If the upload doesn't start, hold **BOOT**, tap **RESET**, release **BOOT**,
   then upload again.
4. Open **PlatformIO: Serial Monitor** (115200 baud) to see connection logs.

All five throttles use the same firmware. Each one gets its loco address
from setup mode (below), so the address isn't built into the firmware.

## Operation (guests)

1. Press the **green power button**. It lights up and the screen shows
   "Joining WiFi..." and then "Finding trains...".
2. When the cab screen appears, slide the speed control to **0**. The train
   won't move until you do.
3. Push the slider up to go faster.
4. Press **DIRECTION** to change direction (only when the train is stopped).
5. Hold **HORN** to blow the horn. Press **HEADLIGHT** to switch the light on or off.
6. **STOP** stops the train immediately. Slide back to 0 to drive again.

## Setup (staff only)

The ANO wheel sits under a cover. To change the loco address:

1. Lift the cover and **hold the centre button for 3 seconds**. The train is
   brought to a stop and the "SETUP: LOCO ADDRESS" screen opens.
2. **Left/Right** choose a digit (it's underlined). **Turn the wheel** or press **Up/Down**
   to change it. Addresses can be 1–10239.
3. Press **centre** to save. The old loco is stopped and the throttle takes
   over the new one.
   After 60 seconds without input, setup closes without saving.

The setup screen also shows the throttle's IP address, which helps when
fixing WiFi problems.

## Configuration reference

Every setting is in `include/config.h`. Put changes in `include/myConfig.h`
so they survive updates. Settings you might change:

| Setting | Default | Meaning |
|---|---|---|
| `DEFAULT_LOCO_ADDRESS` | 3 | Address on the very first boot |
| `HORN_FUNCTION` | 2 | Horn function number |
| `HEADLIGHT_FUNCTION` | 0 | Headlight function number |
| `HEADLIGHT_ON_AT_CONNECT` | true | Turn the headlight on when connecting |
| `IDLE_TIMEOUT_MS` | 5 min | Idle time before switching off |
| `SLIDER_RAW_MIN` / `SLIDER_RAW_MAX` | 120 / 3950 | ADC readings treated as the ends of slider travel |
| `SLIDER_INVERT` | false | Reverse the slider direction |

## Things to check at the museum

- **How many WiFi clients the command station allows:** five throttles plus
  any phones running EX-Toolbox or Engine Driver all need connections at once.
  Check that your EX-CommandStation's WiFi setup can handle that many. If it
  can't, run the command station in station mode on a dedicated router.
- **WiFi range** across the whole layout room.
- **Horn function number** on each loco's decoder (F2 is assumed).

## Code layout

| File | Purpose |
|---|---|
| `src/main.cpp` | State machine (connecting / running / setup), guest controls, power-off |
| `src/Display.*` | Screen layouts (U8g2, SSD1306) |
| `src/SpeedSlider.*` | Filtered, jitter-free slider reading |
| `src/NavWheel.*` | ANO wheel over I2C (Adafruit seesaw) |
| `src/Battery.*` | Pack voltage and percentage (NiMH curve; MAX17048 / LC709203F) |
| `src/Button.h` | Debounced buttons with hold detection |
| `include/config.h` | Pins and tunable settings |
