#ifndef CONFIG_H
#define CONFIG_H

// -----------------------------------------------------------------------------
// DISPLAY DISABLE
// Comment out the line below to build WITH the OLED: otherwise the display is
// fully excluded (no I2C traffic, no Adafruit_SSD1306, screen removed).
// All display.* calls become no-ops through the NullDisplay stub.
// -----------------------------------------------------------------------------
#define DISABLE_DISPLAY

// -----------------------------------------------------------------------------
// OPTIONAL FEATURES: OLED and buttons.
// Default: with DISABLE_DISPLAY there is no OLED and no buttons (the physical
// menu makes no sense without a screen), so their GPIOs stay free.
// Can be overridden from platformio.ini: -DENABLE_OLED=1 / -DENABLE_BUTTONS=1
// -----------------------------------------------------------------------------
#ifndef ENABLE_OLED
#ifdef DISABLE_DISPLAY
#define ENABLE_OLED 0
#else
#define ENABLE_OLED 1
#endif
#endif

#ifndef ENABLE_BUTTONS
#define ENABLE_BUTTONS ENABLE_OLED
#endif

#if ENABLE_OLED && defined(DISABLE_DISPLAY)
#error "ENABLE_OLED=1 requires DISABLE_DISPLAY to be commented out in config.h"
#endif

#ifndef DISABLE_DISPLAY
#include "Adafruit_GFX.h"
#include "Adafruit_SSD1306.h"
#else
#include "display_stub.h"
#endif
#if ENABLE_BUTTONS
#include "GyverButton.h"
#else
#include "button_stub.h"
#endif
#include "DNSServer.h"
#include "NimBLEDevice.h"
#include "Preferences.h"
#include "RF24.h"
#include "Update.h"
#include "WebServer.h"
#include "WiFi.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "soc/gpio_num.h"
#include "driver/gpio.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT_MAX 64
inline int SCREEN_HEIGHT;
#define OLED_RESET -1

#define default_ssid "jammer"
#define default_password "W0rthlessS0ul"
#define Version_Number "V3.5.0"
#define Version_Name "Flexible"

inline String ssid;
inline String password;

inline int menu_number;
inline int baudrate;
inline int display_setting;
inline int logo;
inline int access_point;
inline int buttons;
inline int Separate_or_together;

inline int bluetooth_jam_method;
inline int drone_jam_method;
inline int wifi_jam_method;
inline int misc_jam_method;
inline int nrf_pa;

inline byte       bluetooth_channels[] = {32, 34, 46, 48, 50, 52, 0, 1, 2, 4, 6, 8, 22, 24, 26, 28, 30, 74, 76, 78, 80};
inline byte       ble_channels[]       = {2, 26, 80};
// 32-byte payload: maximum airtime per packet -> more interference per SPI write
inline const char jam_text[]           = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx";
inline int        jam_delay;

inline String BLE_MAC[100];
inline int    BLE_RSSI[100];
inline String BLE_Name[100];
inline String BLE_ManufacturerData[100];
inline String BLE_Payload[100];

inline int   nrf24_count;
inline int   ce_pins[30];
inline int   csn_pins[30];
inline RF24 *radios[30];
inline int   radio_spi_bus[30];  // 0 = primary SPI bus, 1 = secondary SPI bus

inline bool webServerStarted = false;
inline bool dnsServerStarted = false;
inline volatile bool stopRequested = false; // set by the 'stop' command
inline volatile bool jamRunning    = false; // re-entrancy guard for jamHandler

inline char   SSIDs_Array[100][33];
inline String APs_array[14];
inline int    WiFiScanChannels[14];
inline int    NumberChannels;
inline char   default_SSIDs_Array[100][33] = {
    "0 Never gonna give you up",
    "1 Never gonna let you down",
    "2 Never gonna run around",
    "3 And desert you",
    "4 Never gonna make you cry",
    "5 Never gonna say goodbye",
    "6 Never gonna say a lie",
    "7 And hurt you",
};

inline int  channel1 = 0;
inline int  channel2 = 0;
inline int  flag     = 0;
inline bool hspi     = false;

// ----------------------------------------------------------------------------
// Pin configuration — works for ESP32 classic and ESP32-S3
// ----------------------------------------------------------------------------
// On ESP32 classic: HSPI/VSPI pins are FIXED (hardware)
// On ESP32-S3:      SPI2/SPI3 pins are MAPPABLE through the GPIO Matrix
//
// Define pins in platformio.ini or below before including config.h
// S3 example (customize for your wiring):
//   #define SPI_BUS_1_SCK   12
//   #define SPI_BUS_1_MISO  13
//   #define SPI_BUS_1_MOSI  11
//   #define SPI_BUS_2_SCK   9
//   #define SPI_BUS_2_MISO  10
//   #define SPI_BUS_2_MOSI  8

#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32S2)
// The whole S3 pin map (SPI, CSN/CE, buttons, OLED, GPIO helpers)
// lives in include/Flexible_S3/config_s3.h: this file stays unchanged
// for the ESP32 classic target.
#include "config_s3.h"
#else
// ESP32 classic: FIXED HSPI/VSPI pins (not configurable)
#define SPI_BUS_1_NUM   2   // HSPI
#define SPI_BUS_2_NUM   3   // VSPI

#define HSPI_SCK_PIN   14
#define HSPI_MISO_PIN  12
#define HSPI_MOSI_PIN  13
#define VSPI_SCK_PIN   18
#define VSPI_MISO_PIN  19
#define VSPI_MOSI_PIN  23

#define SPI_BUS_1_SCK   HSPI_SCK_PIN
#define SPI_BUS_1_MISO  HSPI_MISO_PIN
#define SPI_BUS_1_MOSI  HSPI_MOSI_PIN
#define SPI_BUS_2_SCK   VSPI_SCK_PIN
#define SPI_BUS_2_MISO  VSPI_MISO_PIN
#define SPI_BUS_2_MOSI  VSPI_MOSI_PIN

#endif

#if !defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_IDF_TARGET_ESP32S2)
// ESP32 classic configuration (for S3 everything is in config_s3.h)
#ifndef VSPI_CSN_PIN
#define VSPI_CSN_PIN  21
#endif
#ifndef VSPI_CE_PIN
#define VSPI_CE_PIN   22
#endif

// Buttons (only if ENABLE_BUTTONS: otherwise their GPIOs stay free)
#if ENABLE_BUTTONS
#define BTN_OK_PIN       25
#define BTN_NEXT_PIN     26
#define BTN_PREVIOUS_PIN 27
#endif

// OLED I2C display (only if ENABLE_OLED)
#if ENABLE_OLED
#define OLED_SDA_PIN  21
#define OLED_SCL_PIN  22
#endif

// Status LED (ESP32 classic onboard LED)
#ifndef LED_PIN
#define LED_PIN 2
#endif
#endif

// SPI mode configuration: 
// 0 - Primary SPI bus only (supports up to 30 radios)
// 1 - Primary + Secondary SPI bus (supports multiple radios per bus with higher aggregate speed)
inline int spi_mode = 1; // Default to dual-bus mode for dual radio setup

// Parallelism mode configuration:
// 0 - Single task (sequential over all radios, works with both spi_mode values)
// 1 - Dual task: one task per SPI bus pinned to a different core.
//     Requires spi_mode == 1 with at least one radio on each bus.
//     With spi_mode == 0 (or a single bus populated) it automatically falls back to single-task mode.
inline int parallelism_mode = 1;

inline SPIClass        *hp = nullptr;  // Primary SPI bus (SPI_BUS_1_NUM)
inline SPIClass        *vp = nullptr;  // Secondary SPI bus (SPI_BUS_2_NUM, only if spi_mode=1)

#if ENABLE_BUTTONS
inline GButton          btnOK(BTN_OK_PIN);
inline GButton          btnNext(BTN_NEXT_PIN);
inline GButton          btnPrevious(BTN_PREVIOUS_PIN);
#else
inline NullButton       btnOK;
inline NullButton       btnNext;
inline NullButton       btnPrevious;
#endif
inline WebServer        server(80);
inline DNSServer        dnsServer;
#if defined(DISABLE_DISPLAY)
inline NullDisplay display;
#else
inline Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT_MAX, &Wire, OLED_RESET);
#endif
inline Preferences      prefs;

// ----------------------------------------------------------------------------
// GPIO helpers — for S3 they are defined in config_s3.h
// ----------------------------------------------------------------------------
#if !defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_IDF_TARGET_ESP32S2)
inline bool isValidGpio(int pin) {
    // ESP32 classic: GPIO 0-33, skip strapping and SPI flash pins
    if (pin < 0 || pin >= 34) return false;
    static const int strapping[] = {0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 16, 17};
    for (int p : strapping) if (pin == p) return false;
    return true;
}

inline int getMaxGpio() {
    return 34;  // ESP32 classic
}
#endif

// ----------------------------------------------------------------------------
// Status LED (per target: LED_PIN; S3 = WS2812 with LED_IS_RGB)
//   LED_NO_BOARD : amber (no nRF24 module detected)
//   LED_READY    : green (module(s) detected, ready)
//   LED_JAM      : blue  (jamming active)
// ----------------------------------------------------------------------------
enum LedState { LED_OFF = 0, LED_NO_BOARD, LED_READY, LED_JAM };

inline void ledSetState(LedState st)
{
#if defined(LED_IS_RGB)
  switch ( st )
  {
  case LED_NO_BOARD: rgbLedWrite(LED_PIN, 24, 12, 0); break; // amber
  case LED_READY:    rgbLedWrite(LED_PIN, 0, 20, 0);  break; // green
  case LED_JAM:      rgbLedWrite(LED_PIN, 0, 0, 24);  break; // blue
  default:           rgbLedWrite(LED_PIN, 0, 0, 0);   break; // off
  }
#else
  // Single LED (ESP32 classic): on/off only
  switch ( st )
  {
  case LED_JAM:   digitalWrite(LED_PIN, HIGH); break;
  case LED_OFF:   digitalWrite(LED_PIN, LOW);  break;
  default:        digitalWrite(LED_PIN, LOW);  break; // READY/NO_BOARD off
  }
#endif
}

inline void ledInit()
{
#if defined(LED_IS_RGB)
  rgbLedWrite(LED_PIN, 0, 0, 0);
#else
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
#endif
}

// Idle state: green if modules exist, amber if none.
inline void ledIdle()
{
  ledSetState(nrf24_count > 0 ? LED_READY : LED_NO_BOARD);
}

#endif // CONFIG_H