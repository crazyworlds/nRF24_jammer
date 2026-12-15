#ifndef CONFIG_S3_H
#define CONFIG_S3_H

// -----------------------------------------------------------------------------
// ESP32-S3 ONLY. Included by include/Flexible/config.h only for S3/S2 targets.
// The "Flexible" target (ESP32 classic) never includes this file: its pins
// stay the upstream ones in include/Flexible/config.h.
//
// Reserved GPIOs on DevKitC-1 (Octal flash/PSRAM N8R8):
//   26..32          Octal PSRAM/flash
//   19, 20          USB Serial/JTAG
//   0, 3, 15, 45, 46 strapping
//   43, 44          UART0 TX/RX -> NEVER touch (neither as pins nor in the scan)
// -----------------------------------------------------------------------------

// SPI bus periferiche (mappabili via GPIO matrix)
#ifndef SPI_BUS_1_NUM
#define SPI_BUS_1_NUM   2   // SPI2 = FSPI
#endif
#ifndef SPI_BUS_2_NUM
#define SPI_BUS_2_NUM   3   // SPI3 = HSPI
#endif

// Bus 1 (primary): nRF #1 CSN=10 CE=9 (CSN/CE are detected by the boot scan)
#ifndef SPI_BUS_1_SCK
#define SPI_BUS_1_SCK   12
#endif
#ifndef SPI_BUS_1_MISO
#define SPI_BUS_1_MISO  13
#endif
#ifndef SPI_BUS_1_MOSI
#define SPI_BUS_1_MOSI  11
#endif

// Bus 2 (secondary, spi_mode=1)
#ifndef SPI_BUS_2_SCK
#define SPI_BUS_2_SCK   14
#endif
#ifndef SPI_BUS_2_MISO
#define SPI_BUS_2_MISO  21
#endif
#ifndef SPI_BUS_2_MOSI
#define SPI_BUS_2_MOSI  18
#endif

// Aliases kept for compatibility with existing code
#define HSPI_SCK_PIN   SPI_BUS_1_SCK
#define HSPI_MISO_PIN  SPI_BUS_1_MISO
#define HSPI_MOSI_PIN  SPI_BUS_1_MOSI
#define VSPI_SCK_PIN   SPI_BUS_2_SCK
#define VSPI_MISO_PIN  SPI_BUS_2_MISO
#define VSPI_MOSI_PIN  SPI_BUS_2_MOSI

// Second radio (spi_mode=1)
#ifndef VSPI_CSN_PIN
#define VSPI_CSN_PIN  40
#endif
#ifndef VSPI_CE_PIN
#define VSPI_CE_PIN   41
#endif

// Buttons (only if ENABLE_BUTTONS: defaults to 0 without OLED -> GPIOs stay free)
#if ENABLE_BUTTONS
#define BTN_OK_PIN       4
#define BTN_NEXT_PIN     5
#define BTN_PREVIOUS_PIN 6
#endif

// OLED I2C display (only if ENABLE_OLED)
#if ENABLE_OLED
#define OLED_SDA_PIN  8
#define OLED_SCL_PIN  7
#endif

// Status LED: official DevKitC-1 = WS2812 (RGB) on GPIO48.
// If your board has a plain LED on another GPIO, redefine LED_PIN and
// comment out LED_IS_RGB.
#ifndef LED_PIN
#define LED_PIN 48
#endif
#define LED_IS_RGB

// Pins safe to drive/use on S3: excludes strapping, PSRAM/flash, USB, UART0.
inline bool isValidGpio(int pin) {
    if (pin < 0 || pin >= GPIO_NUM_MAX) return false;
    static const int reserved[] = {0, 3, 15, 19, 20,
                                   26, 27, 28, 29, 30, 31, 32,
                                   43, 44, 45, 46};
    for (int p : reserved) if (pin == p) return false;
    return true;
}

inline int getMaxGpio() {
    return GPIO_NUM_MAX;  // 48 su S3
}

#endif // CONFIG_S3_H
