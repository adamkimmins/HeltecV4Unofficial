# Heltec V4 Unofficial

Unofficial Arduino/PlatformIO support library for the Heltec WiFi LoRa 32 V4.2 (ESP32-S3).

This project provides board definitions, pin mappings, helper utilities, examples, and PlatformIO integration for developers who want to target the Heltec V4 before official board support is available.

## Features

- Complete V4.2 pin definitions
- SX1262 LoRa support
- SSD1306 OLED pin mappings
- GNSS interface definitions
- Power control pin definitions
- External flash definitions
- PlatformIO-compatible board files
- RadioLib convenience helpers
- Example projects

Main components:

- ESP32-S3
- SX1262 LoRa transceiver
- 128x64 SSD1306 OLED
- GNSS module interface
- USB-OTG native USB
- External W25Q128 flash

How it works:
#include <heltec_v4_unofficial.h>

void setup() {
    heltec_setup();

    [...]
}

void loop() {
    heltec_loop();

    [...]
}

## Installation

### PlatformIO

Clone or download this repository.

#### or

add it directly to your platformio.ini:

lib_deps =
    https://github.com/adamkimmins/HeltecV4Unofficial.git


### Example `platformio.ini`:

```ini
[env:ht_u_esp32_lora_v4]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino

board_build.variants_dir = lib/boards/variants
board_build.variant = ht_u_esp32_lora_v4

build_flags =
    -DHELTEC_WIFI_LORA_32_V4
    -DARDUINO_USB_CDC_ON_BOOT=1
```

## Usage

Example:

```cpp
#define POWER_BUTTON
#include <heltec_v4_unofficial.h>

void setup() {
    heltec_setup();

    both.println("System Ready");
}

void loop() {
    heltec_loop();
}
```

## Repository Structure

```
.
├── boards/
├── examples/
├── media/
├── src/
│   ├── heltec_v4_unofficial.h
│   ├── RadioLib_convenience.cpp
│   └── RadioLib_convenience.h
├── library.properties
└── README.md
```

# Added Objects

### Display
display.clear();
display.drawString(0, 0, "Hello");
display.display();
Serial + Display Output

## Print to both USB serial and OLED simultaneously:
both.println("Hello World");
RadioLib

## The SX1262 radio is exposed as:
radio.begin();
radio.transmit("Hello");

Example:
RADIOLIB_OR_HALT(radio.begin());
RADIOLIB_OR_HALT(radio.setDio2AsRfSwitch(true));

## User Button
if(button.pressed()) {
    // do something
}

## White LED
heltec_led(100);
heltec_led(0);

## GNSS
Initialize:
initGNSS();

Enable/disable:
toggleGNSS(true);
toggleGNSS(false);

Read NMEA:
while (Serial1.available()) {
    nmea.process(Serial1.read());
}

## Battery Monitoring
Read battery voltage:
float vbat = heltec_vbat();

Example:
Serial.printf("Battery: %.2fV\n", heltec_vbat());
Power Management

## Enable power-button support:
#define POWER_BUTTON
#include <heltec_v4_unofficial.h>

Long press enters deep sleep.
Button wakeup is configured automatically.

## Notes
- This is an unofficial project and is not affiliated with Heltec Automation.
- Arduino IDE board package support is not yet implemented.
- `pins_arduino.h` is required for the library to work, you must use the correct directory in platformio.ini.
- PlatformIO users should use the minimum supplied board definitions and build flags.

## License
See the LICENSE file for details.

## Credit
ropg - HotButton, RadioLib_convenience, heltec_unofficial for V3
ThingPulse - ESP8266 and ESP32 OLED driver for SSD1306 displays
jgromes - RadioLib
stevemarple - MicroNMEA @ ^2.0.6