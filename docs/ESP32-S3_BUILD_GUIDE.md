# ESP32-S3 Build Guide

This guide covers building and deploying the firmware on ESP32-S3 boards. The fork adds first-class ESP32-S3 support with configurable SPI pin mapping via the GPIO matrix.

---

## Supported Targets

| Environment | Board | MCU | Notes |
|-------------|-------|-----|-------|
| `Flexible` | ESP32 DevKit (classic) | ESP32-D0WDQ6 | Original target, fixed HSPI/VSPI pins |
| `Flexible_S3` | ESP32-S3-DevKitC-1 | ESP32-S3 | **New in fork** — mappable SPI pins |

---

## PlatformIO Build

```bash
# Build for ESP32-S3
pio run -e Flexible_S3

# Upload to ESP32-S3
pio run -e Flexible_S3 -t upload

# Monitor serial output
pio device monitor -e Flexible_S3 -b 115200
```

### PlatformIO Configuration

The `Flexible_S3` environment is defined in `platformio.ini`:

```ini
[env:Flexible_S3]
board = esp32-s3-devkitc-1
build_src_filter = -<*> +<Flexible/>
build_flags = 
    -std=gnu++17
    -Wl,-z,muldefs
    -Iinclude/Flexible_S3
    -Iinclude/Flexible
    -DCONFIG_IDF_TARGET_ESP32S3
```

Key flags:
- `-DCONFIG_IDF_TARGET_ESP32S3` — tells the ESP-IDF/Arduino core we're targeting S3
- Shared `Flexible/` source tree with the classic build

---

## Pin Mapping on ESP32-S3

Unlike the classic ESP32 where HSPI/VSPI pins are **hardware-fixed**, the ESP32-S3 uses the **GPIO Matrix** to route SPI peripherals to almost any GPIO.

### Default Pin Assignment (include/Flexible_S3/config_s3.h)

```cpp
// Primary SPI bus (SPI2 / FSPI) - nRF #1: CSN=10, CE=9
#define SPI_BUS_1_NUM   2
#define SPI_BUS_1_SCK   12
#define SPI_BUS_1_MISO  13
#define SPI_BUS_1_MOSI  11

// Secondary SPI bus (SPI3 / HSPI) - used when spi_mode == 1
#define SPI_BUS_2_NUM   3
#define SPI_BUS_2_SCK   14
#define SPI_BUS_2_MISO  21
#define SPI_BUS_2_MOSI  18

// Second radio CSN/CE (secondary bus)
#define VSPI_CSN_PIN    40
#define VSPI_CE_PIN     41

// Optional UI (disabled by default in headless builds)
#define BTN_OK_PIN       4
#define BTN_NEXT_PIN     5
#define BTN_PREVIOUS_PIN 6
#define OLED_SDA_PIN     8
#define OLED_SCL_PIN     7

// Status LED (WS2812 on DevKitC-1)
#define LED_PIN          48
#define LED_IS_RGB
```

### Customizing Pins

Override in `platformio.ini` **before** the `build_flags` line, or define before including `config.h`:

```ini
[env:Flexible_S3]
board = esp32-s3-devkitc-1
build_flags = 
    -std=gnu++17
    -Wl,-z,muldefs
    -Iinclude/Flexible_S3
    -Iinclude/Flexible
    -DCONFIG_IDF_TARGET_ESP32S3
    -DSPI_BUS_1_SCK=12
    -DSPI_BUS_1_MISO=13
    -DSPI_BUS_1_MOSI=11
    -DSPI_BUS_2_SCK=14
    -DSPI_BUS_2_MISO=21
    -DSPI_BUS_2_MOSI=18
    -DVSPI_CSN_PIN=40
    -DVSPI_CE_PIN=41
```

### GPIO Constraints on ESP32-S3

| Category | Pins | Notes |
|----------|------|-------|
| **Strapping pins** (avoid) | 0, 3, 15, 45, 46 | Affect boot mode |
| **USB CDC/JTAG** | 19, 20 | Used for USB serial/JTAG |
| **Flash/PSRAM (Octal)** | 26–32 (typical) | Package-dependent |
| **UART0** | 43, 44 | Serial console TX/RX; never drive them |
| **Valid range** | 0–47 | 48 GPIOs total |
| **Input-only** | — | None on S3 (all bidirectional) |

The firmware validates pins at runtime via `isValidGpio()` — invalid pins are skipped during the boot scan.

---

## Wiring Diagram (Default Pins)

```
ESP32-S3 DevKitC-1                    nRF24L01+ (Radio 1 - Primary Bus)
┌─────────────────────┐               ┌──────────────────┐
│ GPIO 12 (SCK)  ─────┼──────────────►│ SCK              │
│ GPIO 13 (MISO) ─────┼──────────────►│ MISO             │
│ GPIO 11 (MOSI) ─────┼──────────────►│ MOSI             │
│ GPIO XX (CSN)  ─────┼──────────────►│ CSN  (auto-scanned)
│ GPIO YY (CE)   ─────┼──────────────►│ CE   (auto-paired)
│ 3.3V           ─────┼──────────────►│ VCC              │
│ GND            ─────┼──────────────►│ GND              │
└─────────────────────┘               └──────────────────┘

ESP32-S3 DevKitC-1                    nRF24L01+ (Radio 2 - Secondary Bus, spi_mode=1)
┌─────────────────────┐               ┌──────────────────┐
│ GPIO 14 (SCK)  ─────┼──────────────►│ SCK              │
│ GPIO 21 (MISO) ─────┼──────────────►│ MISO             │
│ GPIO 18 (MOSI) ─────┼──────────────►│ MOSI             │
│ GPIO 40 (CSN)  ─────┼──────────────►│ CSN  (fixed)     │
│ GPIO 41 (CE)   ─────┼──────────────►│ CE   (fixed)     │
│ 3.3V           ─────┼──────────────►│ VCC              │
│ GND            ─────┼──────────────►│ GND              │
└─────────────────────┘               └──────────────────┘
```

> **Important**: nRF24L01+ modules require 3.3V logic. Do **not** connect to 5V. Use a level shifter if your ESP32-S3 board runs 5V I/O (rare).

---

## Boot Scan Diagnostics

On every boot, the firmware scans both SPI buses for nRF24 modules. Output appears on serial (115200 baud):

```
[SCAN] SPI Bus 1 (primary) SCK=12 MISO=13 MOSI=11
[SCAN] Bus1 CSN=5 responds (RF_CH readback ok)
[SCAN] Bus1 module OK: CE=4 CSN=5

[SCAN] SPI Bus 2 (secondary) SCK=14 MISO=21 MOSI=18 CSN=40 CE=41
[SCAN] Bus2 raw CONFIG=0x08 STATUS=0x0E RF_CH=0x02 readback=0x33 csn_ok=1
[SCAN] Bus2 CE=41 test STATUS=0x2E FIFO before=0x00 after=0x10 ce_ok=1
[SCAN] Bus2 module OK: CE=41 CSN=40

[SCAN] nRF24 modules found: 2
[SCAN] module 0: CE=4 CSN=5 bus=0
[SCAN] module 1: CE=41 CSN=40 bus=1
```

See [BOOT_SCAN_DIAGNOSTICS.md](BOOT_SCAN_DIAGNOSTICS.md) for full log interpretation.

---

## Dual-Bus & Parallelism on S3

The ESP32-S3's dual-core architecture (2× Xtensa LX7 @ 240 MHz) makes it ideal for `parallelism_mode = 1`:

| Mode | `spi_mode` | `parallelism_mode` | Behavior |
|------|------------|-------------------|----------|
| Single bus, single task | 0 | 0 | All radios on primary bus, one FreeRTOS task |
| Dual bus, sequential | 1 | 0 | Radios split across buses, one task switches buses |
| **Dual bus, parallel (recommended)** | **1** | **1** | **One task per bus, pinned to core 0 / core 1** |

With `parallelism_mode = 1`, the HSPI bus (primary) task runs on **core 0**, VSPI bus (secondary) on **core 1**. This doubles aggregate SPI throughput.

---

## Common Issues

| Symptom | Cause | Fix |
|---------|-------|-----|
| `Bus2 FAIL: radio not responding` | Wrong pins / no power / bad wiring | Check SCK/MISO/MOSI/CSN/CE wiring, 3.3V supply |
| `Bus2 FAIL: CE does not trigger` | CE wire loose or wrong GPIO | Verify CE pin (default 41) continuity |
| `strapping pin` warning in logs | Using GPIO 0,3,15,45,46 | Remap SPI pins in `platformio.ini` |
| Upload fails | Boot mode wrong | Hold BOOT, press RST, release BOOT |
| No serial output | USB CDC not enumerated | Use GPIO 19/20 for JTAG, or check `monitor_speed` |

---

## Memory Considerations

ESP32-S3 has **512 KB SRAM** + optional **PSRAM** (2–8 MB on DevKitC-1). The firmware uses:
- ~150 KB for code + static data
- ~80 KB for WiFi/Bluetooth stacks
- ~50 KB for display buffers (if `DISABLE_DISPLAY` not set)
- Remaining for FreeRTOS tasks, heap

If you enable PSRAM (`CONFIG_SPIRAM` in `sdkconfig`), the Arduino core will use it automatically for large allocations.

---

## Vendored NimBLE 2.5.0

The fork includes a vendored NimBLE-Arduino 2.5.0 at `lib/NimBLE-Arduino-2.5.0/`. This ensures:
- Consistent BLE behavior across builds
- No dependency on Library Manager versions
- Compatibility with ESP32-S3's Bluetooth 5.0 controller

No extra configuration needed — it's linked via `lib_deps` in `platformio.ini`.

---

## Quick Start Checklist

- [ ] ESP32-S3 DevKitC-1 (or compatible board)
- [ ] 1–2 × nRF24L01+ modules (with PA/LNA recommended)
- [ ] Wires for SPI + CE/CSN + 3.3V/GND
- [ ] PlatformIO installed (`pip install platformio`)
- [ ] Clone repo, open in VS Code / CLI
- [ ] Customize pins in `platformio.ini` if needed
- [ ] `pio run -e Flexible_S3 -t upload`
- [ ] Open serial monitor at 115200 baud
- [ ] Verify `[SCAN]` logs show radios detected
- [ ] Connect to `jammer` AP (password: `W0rthlessS0ul`) for web UI

---

## Related Documentation

- [Dual SPI Bus Configuration](DUAL_SPI_BUS_CONFIG.md)
- [Parallelism Mode](PARALLELISM_MODE.md)
- [Headless Build (DISABLE_DISPLAY)](HEADLESS_BUILD.md)
- [Boot Scan Diagnostics](BOOT_SCAN_DIAGNOSTICS.md)
- [Fork Changes Overview](../FORK_CHANGES.md)