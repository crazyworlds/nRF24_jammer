# Dual SPI Bus Configuration

The fork adds support for **two independent SPI buses** (primary + secondary), enabling concurrent operation of multiple nRF24L01+ radios with higher aggregate throughput.

---

## Overview

| Bus | Name | SPI Peripheral | Default Pins (Classic ESP32) | Default Pins (ESP32-S3) |
|-----|------|----------------|------------------------------|-------------------------|
| **Primary** | HSPI / SPI2 | `SPI_BUS_1_NUM` (2) | SCK=14, MISO=12, MOSI=13 | SCK=12, MISO=13, MOSI=11 |
| **Secondary** | VSPI / SPI3 | `SPI_BUS_2_NUM` (3) | SCK=18, MISO=19, MOSI=23 | SCK=9, MISO=10, MOSI=8 |

The secondary bus is **only active when `spi_mode == 1`** (set in `config.h` or via web UI).

---

## Configuration

### Enable Dual-Bus Mode

In `include/Flexible/config.h`:

```cpp
// SPI mode configuration:
// 0 - Primary SPI bus only (supports up to 30 radios on one bus)
// 1 - Primary + Secondary SPI bus (supports multiple radios per bus with higher aggregate speed)
inline int spi_mode = 1;  // Default: dual-bus enabled
```

### Pin Definitions

#### ESP32 Classic (Fixed Pins)

```cpp
// Hardware-fixed — cannot be changed
#define HSPI_SCK_PIN   14
#define HSPI_MISO_PIN  12
#define HSPI_MOSI_PIN  13
#define VSPI_SCK_PIN   18
#define VSPI_MISO_PIN  19
#define VSPI_MOSI_PIN  23

// Second radio CSN/CE (configurable)
#ifndef VSPI_CSN_PIN
#define VSPI_CSN_PIN  21
#endif
#ifndef VSPI_CE_PIN
#define VSPI_CE_PIN   22
#endif
```

#### ESP32-S3 (Mappable via GPIO Matrix)

```cpp
// Primary bus (SPI2 / FSPI)
#define SPI_BUS_1_NUM   2
#define SPI_BUS_1_SCK   12
#define SPI_BUS_1_MISO  13
#define SPI_BUS_1_MOSI  11

// Secondary bus (SPI3 / HSPI)
#define SPI_BUS_2_NUM   3
#define SPI_BUS_2_SCK   9
#define SPI_BUS_2_MISO  10
#define SPI_BUS_2_MOSI  8

// Second radio CSN/CE
#define VSPI_CSN_PIN    21
#define VSPI_CE_PIN     22
```

**Override in `platformio.ini`:**
```ini
build_flags = 
    ...
    -DSPI_BUS_1_SCK=6
    -DSPI_BUS_1_MISO=7
    -DSPI_BUS_1_MOSI=5
    -DSPI_BUS_2_SCK=18
    -DSPI_BUS_2_MISO=17
    -DSPI_BUS_2_MOSI=16
    -DVSPI_CSN_PIN=4
    -DVSPI_CE_PIN=3
```

---

## Wiring Diagrams

### ESP32 Classic (DevKit V1)

```
                    nRF24L01+ #1 (Primary Bus - HSPI)
              ┌──────────────────────────────────────┐
              │  ESP32          nRF24L01+            │
              │  ────────     ──────────             │
              │  GPIO 14 (SCK) ──► SCK               │
              │  GPIO 12 (MISO) ──► MISO             │
              │  GPIO 13 (MOSI) ──► MOSI             │
              │  GPIO XX (CSN)  ──► CSN  (auto-scan) │
              │  GPIO YY (CE)   ──► CE   (auto-pair) │
              │  3.3V ────────────► VCC              │
              │  GND  ────────────► GND              │
              └──────────────────────────────────────┘

                    nRF24L01+ #2 (Secondary Bus - VSPI)
              ┌──────────────────────────────────────┐
              │  ESP32          nRF24L01+            │
              │  ────────     ──────────             │
              │  GPIO 18 (SCK) ──► SCK               │
              │  GPIO 19 (MISO) ──► MISO             │
              │  GPIO 23 (MOSI) ──► MOSI             │
              │  GPIO 21 (CSN)  ──► CSN  (fixed)     │
              │  GPIO 22 (CE)   ──► CE   (fixed)     │
              │  3.3V ────────────► VCC              │
              │  GND  ────────────► GND              │
              └──────────────────────────────────────┘
```

### ESP32-S3 (DevKitC-1) — Default Pins

```
                    nRF24L01+ #1 (Primary Bus - SPI2/FSPI)
              ┌──────────────────────────────────────┐
              │  ESP32-S3       nRF24L01+            │
              │  ──────────    ──────────             │
              │  GPIO 12 (SCK) ──► SCK               │
              │  GPIO 13 (MISO) ──► MISO             │
              │  GPIO 11 (MOSI) ──► MOSI             │
              │  GPIO XX (CSN)  ──► CSN  (auto-scan) │
              │  GPIO YY (CE)   ──► CE   (auto-pair) │
              │  3.3V ────────────► VCC              │
              │  GND  ────────────► GND              │
              └──────────────────────────────────────┘

                    nRF24L01+ #2 (Secondary Bus - SPI3/HSPI)
              ┌──────────────────────────────────────┐
              │  ESP32-S3       nRF24L01+            │
              │  ──────────    ──────────             │
              │  GPIO 9  (SCK) ──► SCK               │
              │  GPIO 10 (MISO) ──► MISO             │
              │  GPIO 8  (MOSI) ──► MOSI             │
              │  GPIO 21 (CSN)  ──► CSN  (fixed)     │
              │  GPIO 22 (CE)   ──► CE   (fixed)     │
              │  3.3V ────────────► VCC              │
              │  GND ──────────────► GND             │
              └──────────────────────────────────────┘
```

> **Note**: On ESP32-S3, avoid strapping pins (0, 3, 15, 45, 46) and USB pins (19, 20). The firmware's `isValidGpio()` skips these during boot scan.

---

## How Radio Assignment Works

During boot scan (`handlenRF24Scan()`):

1. **Primary bus scanned first** — all GPIOs tested for CSN response, then CE pairing
2. **Secondary bus scanned** (if `spi_mode == 1`) — fixed CSN/CE pins tested
3. **`radio_spi_bus[]` array populated**:
   - Radios found on primary bus → `radio_spi_bus[i] = 0`
   - Radio found on secondary bus → `radio_spi_bus[i] = 1`

```cpp
// In config.h
inline int   radio_spi_bus[30];  // 0 = primary, 1 = secondary
```

### Jam Handler Routing

In `src/Flexible/jam.cpp`, `jamHandler()` creates `RadioGroup` structs:

```cpp
// Sequential mode (spi_mode=0 OR parallelism_mode=0): single group with ALL radios
// Parallel mode (spi_mode=1 AND parallelism_mode=1): two groups
struct RadioGroup {
    int indices[30];  // indices into global radios[]/ce_pins[]/csn_pins[]
    int count;
};
```

- **Group 0** (primary bus radios) → task pinned to **core 0**
- **Group 1** (secondary bus radios) → task pinned to **core 1**

Each jam function (`bluetooth_jam`, `drone_jam`, etc.) receives its `RadioGroup*` and only drives radios in that group.

---

## Web UI Configuration

The web settings page (`/settings`) exposes:

| Setting | Parameter | Values |
|---------|-----------|--------|
| **SPI Mode** | `spi_mode` | 0 (single) / 1 (dual) |
| **Parallelism** | `parallelism_mode` | 0 (sequential) / 1 (parallel) |

These are stored in Preferences and persist across reboots.

---

## Performance Impact

| Configuration | Max Radios | Aggregate SPI Throughput | CPU Usage |
|---------------|------------|-------------------------|-----------|
| `spi_mode=0` | 30 on 1 bus | ~16 Mbps (shared) | 1 core |
| `spi_mode=1, parallelism=0` | ~15 per bus | ~16 Mbps (shared, bus-switched) | 1 core |
| **`spi_mode=1, parallelism=1`** | ~15 per bus | **~32 Mbps (2× concurrent)** | **2 cores** |

> **Recommendation**: Use `spi_mode=1` + `parallelism_mode=1` for dual-radio setups on ESP32-S3 for maximum jamming bandwidth.

---

## Troubleshooting

| Log Message | Meaning | Action |
|-------------|---------|--------|
| `[SCAN] Bus2 FAIL: radio non risponde su CSN=21` | Secondary radio not detected | Check wiring, 3.3V, GND, CSN pin |
| `[SCAN] Bus2 FAIL: CE non innesca` | CSN works but CE fails | Check CE wire (GPIO 22), radio power |
| `[SCAN] Bus2 FAIL: impossibile creare l'interfaccia SPI` | SPIClass init failed | Check `SPI_BUS_2_NUM` (3), pin conflicts |
| `spi_mode=1` but only 1 radio found | Second radio missing or miswired | Verify secondary bus wiring |

### Debug Steps

1. Open serial monitor (115200 baud)
2. Reset board — watch `[SCAN]` output
3. Verify both buses show `modulo OK`
4. If secondary fails, test with `spi_mode=0` to isolate primary bus
5. Check `radio_spi_bus[]` assignment in final scan summary

---

## Code References

| File | Purpose |
|------|---------|
| `include/Flexible/config.h` | Pin definitions, `spi_mode`, `parallelism_mode`, `radio_spi_bus[]` |
| `src/Flexible/nRF24_jammer.cpp` | `handlenRF24Scan()` — dual-bus boot scan logic |
| `src/Flexible/jam.cpp` | `jamHandler()` — RadioGroup creation, task pinning |
| `include/Flexible/jam.h` | `RadioGroup` struct, `HSPI_init()`, `HSPI_deinit()` |
| `src/Flexible/scan.cpp` | `startAccessPoint()` — SoftAP restore (runs after WiFi scan) |

---

## Related Documentation

- [ESP32-S3 Build Guide](ESP32-S3_BUILD_GUIDE.md)
- [Parallelism Mode](PARALLELISM_MODE.md)
- [Boot Scan Diagnostics](BOOT_SCAN_DIAGNOSTICS.md)
- [Fork Changes Overview](../FORK_CHANGES.md)