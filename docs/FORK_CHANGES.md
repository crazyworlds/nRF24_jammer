# Fork Changes — nRF24_jammer (crazyworlds fork)

This document describes **only** the differences between this fork and the
upstream project ([W0rthlessS0ul/nRF24_jammer](https://github.com/W0rthlessS0ul/nRF24_jammer)),
verified against the actual code diff (`7ee64ac` "Add @kritos77 to Project
Supporters" → fork HEAD). The original upstream documentation is preserved
unchanged in [`../README.md`](../README.md); this fork adds one section there
pointing here, and nothing else was removed from it.

> Earlier revisions of this repository contained documentation claiming
> ESP8266 / Arduino Uno / ATmega support, a `Jammer.h`, `ConfigManager`,
> `PowerManager`, custom pattern programming and battery power management.
> **None of that was ever implemented.** Those files were removed when this
> document was rewritten. The real fork changes are listed below.

## Summary

1. **ESP32-S3 build target** (`Flexible_S3`) alongside the classic ESP32 (`Flexible`).
2. **Dual-SPI operation**: primary + secondary SPI bus (HSPI+VSPI on ESP32
   classic, SPI2+SPI3 on ESP32-S3), selectable at runtime with `spi_mode`.
3. **Optional dual-core parallelism**: one jam task per SPI bus, pinned to a
   different core, with `parallelism_mode`.
4. **Headless build option**: `DISABLE_DISPLAY` compiles the whole OLED path
   out behind a no-op `NullDisplay` stub.
5. **Boot wiring scan** of both SPI buses with `[SCAN]` serial diagnostics.
6. **SoftAP restore fix** after Wi-Fi STA scans (`startAccessPoint()`).
7. **Vendored, patched NimBLE-Arduino 2.5.0** used instead of the registry package.

No other microcontrollers are supported: there is no ESP8266, Arduino Uno /
ATmega, or other-MCU port in this fork. Targets remain ESP32 (classic) and
ESP32-S3 only.

## 1. ESP32-S3 target (`platformio.ini`)

```ini
[env:Flexible_S3]
board = esp32-s3-devkitc-1
build_src_filter = -<*> +<Flexible/>
build_flags =
    -std=gnu++17
    -Wl,-z,muldefs
    -Iinclude/Flexible
    -DCONFIG_IDF_TARGET_ESP32S3
```

The S3 environment reuses the same `src/Flexible/` sources and the same
`include/Flexible/` headers as `[env:Flexible]`; the only differences are the
board definition and `-DCONFIG_IDF_TARGET_ESP32S3`, which selects the S3 pin
layout and GPIO validation rules in `include/Flexible/config.h`.

Build:

```sh
pio run -e Flexible      # ESP32 classic (esp32dev)
pio run -e Flexible_S3   # ESP32-S3 (esp32-s3-devkitc-1)
```

## 2. Dual SPI bus (HSPI + VSPI / SPI2 + SPI3)

Original firmware drives every nRF24 from the single HSPI bus.
The fork adds a second, independent SPI bus so radios can be spread across
two buses (each radio still needs its own CE/CSN pair):

- `inline int spi_mode = 1;` in `config.h` — `0` = primary bus only,
  `1` = primary + secondary bus. **Default is `1`.**
- `inline int radio_spi_bus[30];` records, per radio, which bus it is on
  (`0` = primary, `1` = secondary).
- `inline SPIClass *vp` is the secondary-bus instance, next to the existing
  primary `hp`.
- `src/Flexible/jam.cpp`: shared `initSpiBus()` / `initRadio()` helpers;
  `HSPI_init()` brings up the primary bus and, when `spi_mode == 1`, also the
  secondary bus and assigns each radio via `radio_spi_bus[i]`.
  `HSPI_only_init()` remains for scanning use.

### Pin assignments (`include/Flexible/config.h`)

On **ESP32 classic** the HSPI/VSPI pins are fixed by hardware:

| Bus | Role | SCK | MISO | MOSI | Bus num |
|-----|------|-----|------|------|---------|
| Primary (HSPI) | `SPI_BUS_1_*` / `HSPI_*_PIN` | 14 | 12 | 13 | 2 |
| Secondary (VSPI) | `SPI_BUS_2_*` / `VSPI_*_PIN` | 18 | 19 | 23 | 3 |

On **ESP32-S3/S2** SPI2/SPI3 pins are routed through the GPIO matrix, so they
are configurable. The defaults in `config.h` are **examples to adapt to your
own wiring**, not a confirmed board layout:

| Bus | Role | SCK | MISO | MOSI | Bus num |
|-----|------|-----|------|------|---------|
| Primary (SPI2/FSPI) | `SPI_BUS_1_*` | 12 | 13 | 11 | 2 |
| Secondary (SPI3/HSPI) | `SPI_BUS_2_*` | 9 | 10 | 8 | 3 |

Override them before `config.h` is included, e.g. via `build_flags`:

```ini
build_flags =
    -DSPI_BUS_1_SCK=12 -DSPI_BUS_1_MISO=13 -DSPI_BUS_1_MOSI=11
    -DSPI_BUS_2_SCK=9  -DSPI_BUS_2_MISO=10 -DSPI_BUS_2_MOSI=8
```

`VSPI_CSN_PIN` (default 21) and `VSPI_CE_PIN` (default 22) define the CE/CSN
pair for the radio on the secondary bus and are likewise overridable.
`config.h` also provides `isValidGpio()` / `getMaxGpio()` helpers that apply
the correct GPIO range and strapping-pin exclusions per target
(S3: `0..GPIO_NUM_MAX`, strapping 0/3/15/19/20/45/46 excluded;
classic: `< 34`, strapping/flash pins excluded).

## 3. Optional parallelism (`parallelism_mode`)

`inline int parallelism_mode = 1;` in `config.h`. Attack functions now take a
`void *` parameter carrying a `RadioGroup` (declared in `include/Flexible/jam.h`):
the set of radio indices a task is allowed to drive.

`jamHandler()` builds three groups from `radio_spi_bus[]` — all radios,
primary-bus radios, secondary-bus radios — and then:

- if `parallelism_mode == 1 && spi_mode == 1`, at least one radio is present
  on **each** bus, and the action is not `wifi_scan_jam`: two tasks are
  created, `JamHSPI` pinned to core 0 and `JamVSPI` pinned to core 1, each
  driving only its own bus;
- otherwise (including `parallelism_mode == 0` or `spi_mode == 0`): a single
  sequential task over all radios, as in the original firmware.

## 4. No-display build (`DISABLE_DISPLAY`)

`config.h` defines `DISABLE_DISPLAY` by default. With it set, no
`Adafruit_SSD1306`/`Wire` traffic happens at all: every `display.*` call in
the firmware becomes a no-op through the `NullDisplay` stub in the new
`include/Flexible/display_stub.h`. Comment out the `#define` in `config.h` to
build with a real 128×64 OLED again (default I2C pins: SDA 21, SCL 22 in
`config.h`).

Note the default-on state: a fresh build of this fork produces a **headless**
firmware unless you remove that line.

## 5. Boot SPI scan (`src/Flexible/nRF24_jammer.cpp`)

`handlenRF24Scan()` now scans both buses on every boot instead of assuming
the wiring: it initialises the primary bus (and the secondary one when
`spi_mode == 1`), probes CE/CSN candidates, and logs progress with a `[SCAN]`
prefix on serial so you can see which bus/pin worked or failed. The scan
loops call `yield()` throughout. `setup()` deliberately does **not** call
`disableCore0WDT()`/`disableCore1WDT()`: the code documents that removing the
idle tasks from the Task WDT floods UART0 with
`esp_task_wdt_reset(...): task not found` and stalls boot output.

## 6. SoftAP restore fix (`src/Flexible/scan.cpp`, `scan.h`)

The Wi-Fi scan switches the radio to `WIFI_STA`, tearing the SoftAP down.
Previously the AP was restored with a plain `WiFi.softAP()`, which could
report success while the AP never actually beaconed again after the boot
scan. The fork adds `startAccessPoint()` (declared in `scan.h`), which:

- heals empty SSIDs and 1–7 character passwords persisted from the web form
  back to the defaults (`jammer` / `W0rthlessS0ul`);
- performs a clean restart — `softAPdisconnect(true)`, `WIFI_AP_STA`,
  `softAP(ch=1, max=4)`, `setSleep(false)` — and logs the result (`[AP] ...`)
  including STA/AP channels.

`scan_wifi_APs()` calls it whenever `access_point == 0` (AP enabled).

## 7. Vendored NimBLE (`platformio.ini`, `lib/NimBLE-Arduino-2.5.0`)

`lib_deps` now uses `file://lib/NimBLE-Arduino-2.5.0` instead of the registry
package. The vendored copy carries a small FreeRTOS-port patch: a
`void *event;` field added to `struct ble_npl_event` (`nimble_npl_os.h`) and
`struct ble_npl_event_freertos` (`npl_freertos.h`).

## 8. Miscellaneous

- `.gitignore` additionally ignores `.codebase-memory/`, `.kilo/` and
  `firebase-debug.log`.
- Generated `html.h`/`bitmap.h` headers are produced at build time by
  `scripts/generate_html.py` / `scripts/generate_bitmap.py` (into
  `include/<env_name>/`). Stale committed copies under `include/Flexible_S3/`
  were removed in this rewrite: no environment references that directory
  (both envs use `-Iinclude/Flexible`), so they were dead weight, and the
  files are regenerable.
- Working notes from the dual-SPI bring-up (root-level `*.md` scratch files)
  and the previously invented documentation files were removed; this file is
  the single fork document.

## Files changed vs upstream

| File | Change |
|------|--------|
| `platformio.ini` | new `[env:Flexible_S3]`; NimBLE from `file://lib/...` |
| `include/Flexible/config.h` | dual-bus pins/modes, `radio_spi_bus[]`, `vp`, `DISABLE_DISPLAY`, GPIO helpers, button/display pin macros |
| `include/Flexible/display_stub.h` | new `NullDisplay` no-op stub |
| `include/Flexible/jam.h` | `RadioGroup`, `void f(void *)` attack signatures, `HSPI_only_init()` |
| `src/Flexible/jam.cpp` | `initSpiBus()`/`initRadio()`, dual-bus init, dual-task `jamHandler()` |
| `src/Flexible/nRF24_jammer.cpp` | `[SCAN]` dual-bus boot scan, `yield()`s, no WDT disabling |
| `include/Flexible/scan.h`, `src/Flexible/scan.cpp` | `startAccessPoint()` SoftAP restore fix |
| `lib/NimBLE-Arduino-2.5.0/...` | FreeRTOS NPL `event` field patch (2 headers) |
| `.gitignore` | ignore `.codebase-memory/`, `.kilo/`, `firebase-debug.log` |
| `README.md` | upstream README restored verbatim + fork section |
| `docs/FORK_CHANGES.md` | this document |
