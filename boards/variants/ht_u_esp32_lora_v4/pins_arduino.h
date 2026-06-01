// Board package for Arduino IDE not yet published.
// For PlatformIO usage, pin definitions are set via build_flags.
// This file is provided for reference and future Arduino IDE support.

#ifndef Pins_Arduino_h
#define Pins_Arduino_h
#include <stdint.h>
#include "soc/soc_caps.h"

#define WIFI_LoRa_32_V4 true

#define DISPLAY_HEIGHT 64
#define DISPLAY_WIDTH  128

#define USB_VID 0x303a
#define USB_PID 0x1001

static const uint8_t LED_BUILTIN = 35;

static const uint8_t TX   = 43;
static const uint8_t RX   = 44;

static const uint8_t SDA  = 17;
static const uint8_t SCL  = 18;

static const uint8_t SS   = 8;
static const uint8_t MOSI = 10;
static const uint8_t MISO = 11;
static const uint8_t SCK  = 9;

static const uint8_t A0  = 1;
static const uint8_t A1  = 2;
static const uint8_t A2  = 3;
static const uint8_t A3  = 4;
static const uint8_t A4  = 5;
static const uint8_t A5  = 6;
static const uint8_t A6  = 7;
static const uint8_t A7  = 8;
static const uint8_t A8  = 9;
static const uint8_t A9  = 10;
static const uint8_t A10 = 11;
static const uint8_t A11 = 12;
static const uint8_t A12 = 13;
static const uint8_t A13 = 14;
static const uint8_t A14 = 15;
static const uint8_t A15 = 16;
static const uint8_t A16 = 17;
static const uint8_t A17 = 18;
static const uint8_t A18 = 19;
static const uint8_t A19 = 20;

static const uint8_t T1  = 1;
static const uint8_t T2  = 2;
static const uint8_t T3  = 3;
static const uint8_t T4  = 4;
static const uint8_t T5  = 5;
static const uint8_t T6  = 6;
static const uint8_t T7  = 7;
static const uint8_t T8  = 8;
static const uint8_t T9  = 9;
static const uint8_t T10 = 10;
static const uint8_t T11 = 11;
static const uint8_t T12 = 12;
static const uint8_t T13 = 13;
static const uint8_t T14 = 14;

// Power control pins
static const uint8_t Vext       = 36;
static const uint8_t ADC_CTRL   = 37;
static const uint8_t VBAT_ADC   = 1;     // ADC1_CH0, shared with A0

// LED
static const uint8_t LED        = 35;

// User Button
static const uint8_t BUTTON    = 0;

// OLED display (SSD1306, I2C)
static const uint8_t SDA_OLED   = 17;
static const uint8_t SCL_OLED   = 18;
static const uint8_t OLED_RST   = 21;

// LoRa (SX1262, SPI)
static const uint8_t LoRa_NSS   = 8; //same as SS, but defined here for clarity in LoRa code
static const uint8_t LoRa_SCK   = 9;
static const uint8_t LoRa_MOSI  = 10;
static const uint8_t LoRa_MISO  = 11;
static const uint8_t LoRa_RST   = 12;
static const uint8_t LoRa_BUSY  = 13;
static const uint8_t DIO1       = 14;


// GNSS interface
static const uint8_t GNSS_TX    = 39;
static const uint8_t GNSS_RX    = 38;
static const uint8_t GNSS_RST   = 42;
static const uint8_t GNSS_PPS   = 41;
static const uint8_t GNSS_WAKE  = 40;
static const uint8_t VGNSS_CTRL = 34;     // power control for GNSS

// Uses default native USB-OTG, unlike the V33 with CP2102 USB-serial chip, 
// so these pins are not used for GPIO but are reserved for USB functionality
static const uint8_t USB_DN     = 19;
static const uint8_t USB_DP     = 20;

// PA selection, determines which front-end module is present
// V4.2 uses GC1109, V4.3 uses KCT8103L
// this lets user code or the library branch at compile time
static const uint8_t FEM_EN     = 2;
static const uint8_t VFEM_Ctrl  = 7;
static const uint8_t FEM_PA     = 46;

static const uint8_t SPICS1     = 26;   // external flash W25Q128

#endif /* Pins_Arduino_h */
