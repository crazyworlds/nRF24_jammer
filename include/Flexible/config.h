#ifndef CONFIG_H
#define CONFIG_H

// -----------------------------------------------------------------------------
// DISPLAY DISABLE
// Decommenta la riga seguente per compilare SENZA OLED: display completamente
// escluso (nessuna chiamata I2C, nessuna Adafruit_SSD1306, schermo rimosso).
// Tutte le chiamate display.* diventano no-op tramite lo stub NullDisplay.
// -----------------------------------------------------------------------------
#define DISABLE_DISPLAY

#ifndef DISABLE_DISPLAY
#include "Adafruit_GFX.h"
#include "Adafruit_SSD1306.h"
#else
#include "display_stub.h"
#endif
#include "DNSServer.h"
#include "GyverButton.h"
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
inline const char jam_text[]           = "xxxxxxxxxxxxxxxx";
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
// Configurazione pin — compatibile ESP32 classic e ESP32-S3
// ----------------------------------------------------------------------------
// Su ESP32 classic: HSPI/VSPI pin sono FISSI (hardware)
// Su ESP32-S3:      SPI2/SPI3 pin sono MAPPABILI via GPIO Matrix
//
// Definisci i pin nel tuo platformio.ini o qui sotto prima di includere config.h
// Esempio per S3 (personalizza per il tuo cablaggio):
//   #define SPI_BUS_1_SCK   12
//   #define SPI_BUS_1_MISO  13
//   #define SPI_BUS_1_MOSI  11
//   #define SPI_BUS_2_SCK   9
//   #define SPI_BUS_2_MISO  10
//   #define SPI_BUS_2_MOSI  8

#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32S2)
// ESP32-S3/S2: SPI periferiche mappabili
// Default: SPI2 (FSPI) e SPI3 (HSPI) — cambia se necessario
#ifndef SPI_BUS_1_NUM
#define SPI_BUS_1_NUM   2   // SPI2 = FSPI
#endif
#ifndef SPI_BUS_2_NUM
#define SPI_BUS_2_NUM   3   // SPI3 = HSPI
#endif

// Pin SPI bus 1 (primario) — DEVONO essere definiti per S3
#ifndef SPI_BUS_1_SCK
#define SPI_BUS_1_SCK   12
#endif
#ifndef SPI_BUS_1_MISO
#define SPI_BUS_1_MISO  13
#endif
#ifndef SPI_BUS_1_MOSI
#define SPI_BUS_1_MOSI  11
#endif

// Pin SPI bus 2 (secondario, per spi_mode=1) — DEVONO essere definiti per S3
#ifndef SPI_BUS_2_SCK
#define SPI_BUS_2_SCK   9
#endif
#ifndef SPI_BUS_2_MISO
#define SPI_BUS_2_MISO  10
#endif
#ifndef SPI_BUS_2_MOSI
#define SPI_BUS_2_MOSI  8
#endif

// Alias per compatibilità codice esistente
#define HSPI_SCK_PIN   SPI_BUS_1_SCK
#define HSPI_MISO_PIN  SPI_BUS_1_MISO
#define HSPI_MOSI_PIN  SPI_BUS_1_MOSI
#define VSPI_SCK_PIN   SPI_BUS_2_SCK
#define VSPI_MISO_PIN  SPI_BUS_2_MISO
#define VSPI_MOSI_PIN  SPI_BUS_2_MOSI

#else
// ESP32 classic: HSPI/VSPI pin FISSI (non modificabili)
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

// Pin CSN/CE per seconda radio (spi_mode=1) — configurabili
#ifndef VSPI_CSN_PIN
#define VSPI_CSN_PIN  21
#endif
#ifndef VSPI_CE_PIN
#define VSPI_CE_PIN   22
#endif

// Pulsanti
#define BTN_OK_PIN       25
#define BTN_NEXT_PIN     26
#define BTN_PREVIOUS_PIN 27

// Display OLED I2C (Adafruit_SSD1306 su &Wire) — con DISABLE_DISPLAY diventa uno stub no-op
#define OLED_SDA_PIN  21
#define OLED_SCL_PIN  22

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

inline GButton          btnOK(BTN_OK_PIN);
inline GButton          btnNext(BTN_NEXT_PIN);
inline GButton          btnPrevious(BTN_PREVIOUS_PIN);
inline WebServer        server(80);
inline DNSServer        dnsServer;
#if defined(DISABLE_DISPLAY)
inline NullDisplay display;
#else
inline Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT_MAX, &Wire, OLED_RESET);
#endif
inline Preferences      prefs;

// ----------------------------------------------------------------------------
// Helper: verifica pin validi per il target corrente
// ----------------------------------------------------------------------------
inline bool isValidGpio(int pin) {
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32S2)
    // S3/S2: GPIO 0-47 validi (48 GPIO), evita strapping pins
    if (pin < 0 || pin >= GPIO_NUM_MAX) return false;
    // Strapping pins S3: GPIO0, 3, 15, 45, 46
    // Flash/PSRAM pins (se Octal): tipicamente 26-32, dipende dal package
    // USB CDC/JTAG: GPIO19, 20
    static const int strapping[] = {0, 3, 15, 19, 20, 45, 46};
    for (int p : strapping) if (pin == p) return false;
    return true;
#else
    // ESP32 classic: GPIO 0-33, evita strapping e flash SPI
    if (pin < 0 || pin >= 34) return false;
    static const int strapping[] = {0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 16, 17};
    for (int p : strapping) if (pin == p) return false;
    return true;
#endif
}

// Numero massimo GPIO per scansione
inline int getMaxGpio() {
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32S2)
    return GPIO_NUM_MAX;  // 48 su S3
#else
    return 34;  // ESP32 classic
#endif
}

#endif // CONFIG_H