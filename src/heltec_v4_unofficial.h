/**
 * @file heltec_v4_unofficial.h
 * @brief Unofficial library for Heltec WiFi LoRa 32 V4.2 and V4.3 boards.
 *
 * Supports runtime auto-detection of GC1109 (V4.2) vs KCT8103L (V4.3) FEM.
 * If you have a 4.3 board, please consider leaving feedback on the FEM auto detection 
 * and TX/RX switching to help confirm it works across multiple units.
 *
 * Key features:
 *   - Corrected pin definitions for V4.2/V4.3 (e.g. LoRa NSS on GPIO8, not GPIO18)
 *   - USB VID/PID defined for native USB support
 *   - Battery ADC polarity corrected (ADC_CTRL HIGH to enable)
 *   - FEM auto-detect at runtime via GPIO2 pull level
 *   - Proper TX/RX FEM switching via setDio2AsRfSwitch + callbacks
 *   - GNSS init with a much simplified Serial1.begin
 *   - deep sleep pin handling updated for V4 pinout
 * 
 * Based on heltec_unofficial.h
 * Copyright (c) 2024 Rop Gonggrijp
 *
 * Modifications Copyright (c) 2026 Adam Kimmins
 */

#ifndef heltec_v4_unofficial_h
#define heltec_v4_unofficial_h

#if ARDUINO_VERSION_MAJOR >= 3
  #include "driver/temperature_sensor.h"
#else
  #include "driver/temp_sensor.h"
#endif

#include <driver/rtc_io.h>

/**
 *  @brief Check for correct board selection
 * This library is only compatible with the Heltec WiFi LoRa 32 V4.2 and V4.3 boards. 
 * On PlatformIO, make sure:
 *   `board = esp32-s3-devkitc-1
 *    board_build.variants_dir = lib/boards/variants
 *    board_build.variant = ht_u_esp32_lora_v4`
 * And then use build_flags = `-D HELTEC_WIFI_LORA_32_V4`
 * See readme for more details on platformio setup
 */
#ifndef HELTEC_WIFI_LORA_32_V4
  #error "Please select the Heltec V4 variant in the project configuration."
#endif

// LED pin & PWM parameters
#define LED_PIN    GPIO_NUM_35 // WHITE LED
#define LED_FREQ   5000
#define LED_CHAN   0
#define LED_RES    8
// External power control
#define VEXT          GPIO_NUM_36   // Peripheral power (active LOW)

#define RST_OLED      GPIO_NUM_21
#define GNSS_CTRL     GPIO_NUM_34   // GNSS power enable, active LOW

/**
 * @brief FEM type
 * This function will autodetect board fem type (varying from 4.2 to 4.3)
 * 4.2 = FEM_GC1109
 * 4.3 = FEM_KCT8103L
 */
typedef enum {
  FEM_GC1109,     // V4.2
  FEM_KCT8103L,   // V4.3
  FEM_UNKNOWN
} HeltecFEMType;

// Detected at runtime in heltec_setup(), used by TX/RX helpers
static HeltecFEMType _heltec_fem_type = FEM_UNKNOWN;


#ifdef NO_RADIOLIB
  #define NO_RADIO_INSTANCE
#else
  #include "RadioLib.h"
  #define RADIOLIB_DO_DURING_HALT heltec_delay(10)
  #include "RadioLib_convenience.h"
#endif

#ifdef NO_DISPLAY
  #define NO_DISPLAY_INSTANCE
#else
  #include "SSD1306Wire.h"
  #include "OLEDDisplayUi.h"
#endif

#ifdef NO_GNSS
  #define NO_GNSS_INSTANCE
#else
  #include "MicroNMEA.h"
#endif

#include "HotButton.h"

// sample v3 battery averages, for use as a placeholder
const float min_voltage = 3.04;
const float max_voltage = 4.26;
const uint8_t scaled_voltage[100] = {
  254, 242, 230, 227, 223, 219, 215, 213, 210, 207,
  206, 202, 202, 200, 200, 199, 198, 198, 196, 196,
  195, 195, 194, 192, 191, 188, 187, 185, 185, 185,
  183, 182, 180, 179, 178, 175, 175, 174, 172, 171,
  170, 169, 168, 166, 166, 165, 165, 164, 161, 161,
  159, 158, 158, 157, 156, 155, 151, 148, 147, 145,
  143, 142, 140, 140, 136, 132, 130, 130, 129, 126,
  125, 124, 121, 120, 118, 116, 115, 114, 112, 112,
  110, 110, 108, 106, 106, 104, 102, 101, 99, 97,
  94, 90, 81, 80, 76, 73, 66, 52, 32, 7,
};

#ifndef NO_RADIO_INSTANCE
    #include <SPI.h>
    SPIClass* hspi = new SPIClass(HSPI);
    Module* radioModule = new Module(LoRa_NSS, DIO1, LoRa_RST, LoRa_BUSY, *hspi);
    SX1262 radio(radioModule);
#endif


#ifndef NO_DISPLAY_INSTANCE
  /**
   * @class PrintSplitter
   * @brief A class that splits the output of the Print class to two different
   *        Print objects.
   *
   * The PrintSplitter class is used to split the output of the Print class to two
   * different Print objects. It overrides the write() function to write the data
   * to both Print objects.
   */
  class PrintSplitter : public Print {
    public:
      PrintSplitter(Print &_a, Print &_b) : a(_a), b(_b) {}
      size_t write(uint8_t c) {
        a.write(c);
        return b.write(c);
      }
      size_t write(const char* str) {
        a.write(str);
        return b.write(str);
      }
    private:
      Print &a;
      Print &b;
  };

  #define DISPLAY_GEOMETRY GEOMETRY_128_64

  SSD1306Wire display(0x3c, SDA_OLED, SCL_OLED, DISPLAY_GEOMETRY);
  PrintSplitter both(Serial, display); //TODO
#endif

HotButton button(BUTTON);

//*********************************************** FEM DETECTION *************************************************
/**
 * @brief Detect FEM type at runtime.
 *
 * GPIO2 (FEM_EN) has an internal pulldown on GC1109 and internal pullup on
 * KCT8103L. We read it with no external drive; the internal bias determines
 * which chip is present. Must be called before driving the pin as output.
 */
HeltecFEMType _heltec_detect_fem() {
  pinMode(VFEM_Ctrl, OUTPUT);
  digitalWrite(VFEM_Ctrl, HIGH);
  delay(2);

  rtc_gpio_hold_dis((gpio_num_t)FEM_EN);
  pinMode(FEM_EN, INPUT);
  delay(2);

  HeltecFEMType detected = (digitalRead(FEM_EN) == HIGH) ? FEM_KCT8103L : FEM_GC1109;
  return detected;
}

/**
 * @brief Init FEM GPIOs after type has been detected.
 * Leaves FEM in RX mode (safe default after power-on).
 */
void _heltec_fem_init() {
  if (_heltec_fem_type == FEM_GC1109) {
    // GC1109: CSD=GPIO2 (chip enable), CPS=GPIO46 (PA mode: HIGH=TX, LOW=RX/bypass)
    pinMode(FEM_EN, OUTPUT);
    digitalWrite(FEM_EN, HIGH);   // chip enabled
    pinMode(FEM_PA, OUTPUT);
    digitalWrite(FEM_PA, LOW);    // RX / bypass mode
  } else {
    // KCT8103L: CSD=GPIO2 (chip enable), CTX=GPIO46 (HIGH=TX, LOW=RX with LNA)
    // GPIO5 is CTX on KCT8103L per meshtastic (P_LORA_KCT8103L_PA_CTX=5)
    // GPIO46 is only the GC1109 CPS. For KCT8103L CTX use GPIO5.
    pinMode(FEM_EN, OUTPUT);
    digitalWrite(FEM_EN, HIGH);   // chip enabled
    pinMode(GPIO_NUM_5, OUTPUT);
    digitalWrite(GPIO_NUM_5, LOW); // RX mode with LNA
  }
}

/**
 * @brief Switch FEM to TX mode. Call before transmitting.
 */
void heltec_fem_set_tx() {
  if (_heltec_fem_type == FEM_GC1109) {
    digitalWrite(FEM_EN, HIGH);
    digitalWrite(FEM_PA, HIGH);   // full PA mode
  } else {
    digitalWrite(FEM_EN, HIGH);
    digitalWrite(GPIO_NUM_5, HIGH); // TX mode
  }
}

/**
 * @brief Switch FEM to RX mode. Call after transmitting.
 */
void heltec_fem_set_rx() {
  if (_heltec_fem_type == FEM_GC1109) {
    digitalWrite(FEM_EN, HIGH);
    digitalWrite(FEM_PA, LOW);    // bypass / RX
  } else {
    digitalWrite(FEM_EN, HIGH);
    digitalWrite(GPIO_NUM_5, LOW); // RX with LNA
  }
}

/**
 * @brief Put FEM into low-power sleep mode.
 */
void heltec_fem_sleep() {
  if (_heltec_fem_type == FEM_GC1109) {
    digitalWrite(FEM_EN, LOW);
    digitalWrite(FEM_PA, LOW);
  } else {
    digitalWrite(FEM_EN, LOW);    // shutdown
  }
}

//*********************************************** CORE FUNCTIONS *************************************************
/**
 * @brief Controls the LED brightness based on the given percentage.
 *
 * This function sets up the LED channel, frequency, and resolution, and then
 * adjusts the LED brightness based on the given percentage. If the percentage
 * is 0 or less, the LED pin is set as an input pin.
 *
 * @param percent The brightness percentage of the LED (0-100).
 */
void heltec_led(int percent) {
  if (percent > 0) {
    #if ESP_ARDUINO_VERSION_MAJOR >= 3
      ledcAttach(LED_PIN, LED_FREQ, LED_RES);
      ledcWrite(LED_PIN, percent * 255 / 100);
    #else
      ledcSetup(LED_CHAN, LED_FREQ, LED_RES);
      ledcAttachPin(LED_PIN, LED_CHAN);
      ledcWrite(LED_CHAN, percent * 255 / 100);
    #endif
  } else {
    #if ESP_ARDUINO_VERSION_MAJOR >= 3
      ledcDetach(LED_PIN);
    #else
      ledcDetachPin(LED_PIN);
    #endif
    pinMode(LED_PIN, INPUT);
  }
}

/**
 * @brief Controls the VEXT pin to enable or disable external power.
 *
 * This function sets the VEXT pin as an output pin and sets its state based on
 * the given parameter. If the state is true, the VEXT pin is set to LOW to
 * enable external power. If the state is false, the VEXT pin is set to INPUT to
 * disable external power.
 *
 * @param state The state of the VEXT pin
 */
void heltec_ve(bool state) {
  if (state) {
    pinMode(VEXT, OUTPUT);
    digitalWrite(VEXT, LOW);
  } else {
    // pulled up, no need to drive it
    pinMode(VEXT, INPUT);
  }
}

/**
 * @brief Read battery voltage.
 *
 * ADC_CTRL must be driven HIGH to connect the divider.
 *
 * @return Battery voltage in volts.
 */
float heltec_vbat() {
  analogReadResolution(10);
  pinMode(ADC_CTRL, OUTPUT);
  digitalWrite(ADC_CTRL, HIGH);   // enable divider (active HIGH, changed from V3)
  delay(10);
  uint32_t raw = 0;
  for (int i = 0; i < 8; i++) {
    raw += analogRead(VBAT_ADC);
  }
  raw /= 8;
  digitalWrite(ADC_CTRL, LOW);
  pinMode(ADC_CTRL, INPUT);
  // 5.42 * (3.3V / 1024 counts) * raw counts = voltage
  return (5.42f * (3.3f / 1024.0f) * raw);
}

int heltec_battery_percent(float vbat = -1) {
  if (vbat == -1) vbat = heltec_vbat();
  for (int n = 0; n < (int)sizeof(scaled_voltage); n++) {
    float step = (max_voltage - min_voltage) / 256.0f;
    if (vbat > min_voltage + (step * scaled_voltage[n])) {
      return 100 - n;
    }
  }
  return 0;
}

//************************************************ GNSS *************************************************
/**
 * @brief Enable or disable GNSS module power.
 *
 * GNSS_CTRL (GPIO34) is active LOW. So call with true before
 * gnss_begin(). Call with false to cut power and save around 20mA
 */
void gnss_power(bool on) {
  pinMode(GNSS_CTRL, OUTPUT);
  digitalWrite(GNSS_CTRL, on ? LOW : HIGH);
  if (!on) Serial1.end();
}

/**
 * @brief Hardware reset the GNSS module.
 *
 * Pulls GNSS_RST low for 100ms then releases. Requires power already on.
 * After reset, module typically needs ~1s before it responds.
 */
void gnss_reset() {
  pinMode(GNSS_RST, OUTPUT);
  digitalWrite(GNSS_RST, LOW);
  delay(100);
  pinMode(GNSS_RST, INPUT);
  delay(1000);
}

/**
 * @brief Set UART communication with GNSS module.
 *
 * This function initializes Serial1 with the specified baudrate 
 * and sets the appropriate pins for GNSS communication. 
 * It's called automatically in initGNSS() after powering on the module,
 * but you can change the baudrate or re-init if needed.'
 */
void gnss_set(uint32_t baudrate = 9600) {
  Serial1.setPins(GNSS_TX, GNSS_RX);
  Serial1.begin(baudrate);
  delay(500);
}

/**
 * @brief Initialize GNSS module.
 *
 * This function initializes the GNSS module by setting the appropriate pins
 * and calling gnss_set() to configure UART communication.
 */
void initGNSS() {
  pinMode(GNSS_RST, OUTPUT);
  digitalWrite(GNSS_RST, LOW);   // hold in reset
  pinMode(GNSS_CTRL, OUTPUT);
  digitalWrite(GNSS_CTRL, HIGH); // enable off (active LOW)
  delay(500);
  gnss_set();
}

/**
 * @brief start and stop GNSS module power with a single function.
 *
 * This function toggles the GNSS module power based on the given toggle state. 
 * If the toggle is true, it turns on the GNSS module by setting GNSS_CTRL LOW and releasing
 * GNSS_RST after a short delay. If the toggle is false, it turns off the GNSS module 
 * by setting GNSS_CTRL HIGH and holding GNSS_RST low. The function returns the current toggle state.
 */
void toggleGNSS(bool& toggle) {
  if (toggle){
  digitalWrite(GNSS_CTRL, LOW);  // on
  delay(5);
  digitalWrite(GNSS_RST, HIGH);
  delay(1000);
  }
  else if (!toggle){
  digitalWrite(GNSS_CTRL, HIGH); // off
  delay(5);
  digitalWrite(GNSS_RST, LOW);   // hold in reset
  }
}

//*********************************************** SLEEP MODE *************************************************
/**
 * @brief Puts the device into deep sleep mode.
 *
 * This function prepares the device for deep sleep mode by disconnecting from
 * WiFi, turning off the display, disabling external power, and turning off the
 * LED. It can also be configured to wake up after a certain number of seconds
 * using the optional parameter.
 *
 * @param seconds The number of seconds to sleep before waking up (default = 0).
 */
void heltec_deep_sleep(int seconds = 0) {
  #ifdef WiFi_h
    WiFi.disconnect(true);
  #endif
  #ifndef NO_DISPLAY_INSTANCE
    display.displayOff();
  #endif
  #ifndef NO_RADIO_INSTANCE
    // Radio needs to be set before responding to a sleep command
    radio.begin();
    // false avoids a warm start, re-init on wakeup
    radio.sleep(false);
  #endif
  heltec_fem_sleep();
  // Turn off external power
  heltec_ve(false);
  // Turn off LED
  heltec_led(0);
  gnss_power(false);
  // Set all pins to input to save power

  pinMode(ADC_CTRL, INPUT);
  pinMode(VBAT_ADC, INPUT);
  pinMode(DIO1, INPUT);
  pinMode(LoRa_RST, INPUT);
  pinMode(LoRa_BUSY, INPUT);
  pinMode(LoRa_NSS, INPUT);
  pinMode(SS, INPUT);
  pinMode(MISO, INPUT);
  pinMode(MOSI, INPUT);
  pinMode(SCK, INPUT);
  pinMode(SDA_OLED, INPUT);
  pinMode(SCL_OLED, INPUT);
  pinMode(RST_OLED, INPUT);
  pinMode(GNSS_TX, INPUT);
  pinMode(GNSS_RX, INPUT);
  pinMode(GNSS_RST, INPUT);
  pinMode(GNSS_PPS, INPUT);
  pinMode(GNSS_WAKE, INPUT);
  pinMode(GNSS_CTRL, INPUT);
  // FEM control pins
  pinMode(FEM_EN, INPUT);
  pinMode(VFEM_Ctrl, INPUT);
  pinMode(FEM_PA, INPUT);
  // SPICS1 (external flash)
  pinMode(SPICS1, INPUT);
  // Set BUTTON button "switch" wakeup if applicable

  #ifdef POWER_BUTTON
    esp_sleep_enable_ext0_wakeup((gpio_num_t)BUTTON, LOW);
    button.waitForRelease();
  #endif
  // Set timer wakeup below
  if (seconds > 0) {
    esp_sleep_enable_timer_wakeup((int64_t)seconds * 1000000);
  }
  esp_deep_sleep_start();
}

bool heltec_wakeup_was_button() {
  return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
}

bool heltec_wakeup_was_timer() {
  return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER;
}

float heltec_temperature() {
  float result = 0;

  // If temperature for given n below this value,
  // then this is the best measurement we have.
  int cutoffs[5] = { -30, -10, 80, 100, 2500 };
  
  #if ESP_ARDUINO_VERSION_MAJOR >= 3

    int range_start[] = { -40, -30, -10,  20,  50 };
    int range_end[]   = {  20,  50,  80, 100, 125 };
    temperature_sensor_handle_t temp_handle = NULL;
    for (int n = 0; n < 5; n++) {
      temperature_sensor_config_t temp_sensor_config = TEMPERATURE_SENSOR_CONFIG_DEFAULT(range_start[n], range_end[n]);
      ESP_ERROR_CHECK(temperature_sensor_install(&temp_sensor_config, &temp_handle));
      ESP_ERROR_CHECK(temperature_sensor_enable(temp_handle));
      ESP_ERROR_CHECK(temperature_sensor_get_celsius(temp_handle, &result));
      ESP_ERROR_CHECK(temperature_sensor_disable(temp_handle));
      ESP_ERROR_CHECK(temperature_sensor_uninstall(temp_handle));
      if (result <= cutoffs[n]) break;
    }

  #else

    // We start with the coldest range, because those temps get spoiled 
    // the quickest by heat of processor waking up. 
    temp_sensor_dac_offset_t offsets[5] = {
      TSENS_DAC_L4,   // (-40°C ~  20°C, err <3°C)
      TSENS_DAC_L3,   // (-30°C ~  50°C, err <2°C)
      TSENS_DAC_L2,   // (-10°C ~  80°C, err <1°C)
      TSENS_DAC_L1,   // ( 20°C ~ 100°C, err <2°C)
      TSENS_DAC_L0    // ( 50°C ~ 125°C, err <3°C)
    };
    for (int n = 0; n < 5; n++) {
      temp_sensor_config_t temp_sensor = TSENS_CONFIG_DEFAULT();
      temp_sensor.dac_offset = offsets[n];
      temp_sensor_set_config(temp_sensor);
      temp_sensor_start();
      temp_sensor_read_celsius(&result);
      temp_sensor_stop();
      if (result <= cutoffs[n]) break;
    }

  #endif

  return result;
}

void heltec_display_power(bool on) {
  #ifndef NO_DISPLAY_INSTANCE
    if (on) {
      pinMode(RST_OLED, OUTPUT);
      digitalWrite(RST_OLED, HIGH);
      delay(1);
      digitalWrite(RST_OLED, LOW);
      delay(20);
      digitalWrite(RST_OLED, HIGH);
    } else {
      display.displayOff();
    }
  #endif
}

// Setup and loop for the heltec library. Call these from your sketch's setup() and loop() functions.

/**
 * @brief Initializes the Heltec library.
 *
 * Sequence:
 *   1. Serial
 *   2. FEM auto-detect and init (must happen before radio.begin())
 *   3. GNSS power off (safe default)
 *   4. SPI (if not using official board definition)
 *   5. Display power + init
 *
 * After heltec_setup(), call radio.begin() yourself, then:
 *   radio.setDio2AsRfSwitch(true)   <- required for GC1109 TX path
 *   radio.setDio3TcxoVoltage(1.8)   <- required for TCXO
 * before any radio operations.
 */
void heltec_setup() {
  Serial.begin(115200);
  delay(1000);

  _heltec_fem_type = _heltec_detect_fem();
  _heltec_fem_init();

  #ifndef NO_GNSS_INSTANCE
    gnss_power(false);
    pinMode(GNSS_WAKE, INPUT);
    pinMode(GNSS_RST, INPUT);
  #endif
  
  hspi->begin(SCK, MISO, MOSI, SS);


  #ifndef NO_DISPLAY_INSTANCE

    heltec_ve(true);
    delay(100);

    Wire.begin(SDA_OLED, SCL_OLED);
    delay(50);

    heltec_display_power(true);
    delay(100);

    display.init();
    display.setContrast(255);
    display.flipScreenVertically();
    display.clear();
  #endif
}

/**
 * @brief The main loop function for the Heltec library.
 *
 * This function should be called in loop() of the Arduino sketch. It updates
 * the state of the power button and implements long-press power off if used.
 */
void heltec_loop() {
  button.update();
  #ifdef POWER_BUTTON
    // Power off BUTTON checking
    if (button.pressedFor(4000)) {
      #ifndef NO_DISPLAY_INSTANCE
        display.displayOff();
      #endif
      heltec_deep_sleep();
    }
  #endif
}

/**
 * @brief Delays the execution of the program for the specified number of
 *        milliseconds.
 *
 * This function delays the execution of the program for the specified number of
 * milliseconds. During the delay, it also calls the heltec_loop() function to
 * allow for the power off BUTTON to be checked.
 *
 * @param ms The number of milliseconds to delay.
 */
void heltec_delay(int ms) {
  uint64_t start = millis();
  while (true) {
    heltec_loop();
    delay(1);
    if (millis() - start >= ms) {
      break;
    }
  }
}
#endif