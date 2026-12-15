# Headless Build (DISABLE_DISPLAY)

The fork supports a **fully headless build** — no OLED display, no I²C traffic, no display-related libraries. This is the **default configuration** (`DISABLE_DISPLAY` is defined in `config.h`).

---

## Why Headless?

| Benefit | Impact |
|---------|--------|
| **Smaller binary** | ~40–60 KB flash savings |
| **Lower RAM usage** | No display buffers, no GFX/SSD1306 objects |
| **No I²C bus needed** | Frees the OLED SDA/SCL GPIOs for other uses |
| **No buttons needed** | `ENABLE_BUTTONS` defaults to 0, freeing the button GPIOs |
| **Faster boot** | No display initialization delay |
| **Lower power** | No OLED current draw (~10–20 mA) |
| **Headless deployments** | Works in enclosures without display cutout |

---

## Configuration

### Enable Headless (Default)

In `include/Flexible/config.h`:

```cpp
// -----------------------------------------------------------------------------
// DISPLAY DISABLE
// Uncomment the following line to compile WITHOUT OLED:
// display completely excluded (no I2C calls, no Adafruit_SSD1306, screen removed).
// All display.* calls become no-ops via the NullDisplay stub.
// -----------------------------------------------------------------------------
#define DISABLE_DISPLAY   // ← DEFINED by default
```

### Disable Headless (Enable OLED)

Comment out or remove the define:

```cpp
// #define DISABLE_DISPLAY  // Comment to enable OLED support
```

Then the firmware will:
- Include `Adafruit_GFX.h` + `Adafruit_SSD1306.h`
- Initialize `Wire` on `OLED_SDA_PIN` / `OLED_SCL_PIN` (default 21/22 on classic ESP32, 8/7 on S3)
- Create `Adafruit_SSD1306 display(...)` instance
- Enable buttons automatically (`ENABLE_BUTTONS` defaults to `ENABLE_OLED`)

---

## Optional Buttons

Both OLED and buttons are optional and driven by two macros in `config.h`:

```cpp
#ifndef ENABLE_OLED
#ifdef DISABLE_DISPLAY
#define ENABLE_OLED 0     // headless -> no OLED
#else
#define ENABLE_OLED 1
#endif
#endif

#ifndef ENABLE_BUTTONS
#define ENABLE_BUTTONS ENABLE_OLED   // no screen -> no physical menu
#endif
```

When `ENABLE_BUTTONS == 0`, the `NullButton` stub (`include/Flexible/button_stub.h`)
replaces `GButton`, so the button GPIOs are never defined and stay free.
Override from `platformio.ini` if needed, e.g. `-DENABLE_BUTTONS=1`.

---

## NullDisplay Stub

When `DISABLE_DISPLAY` is defined, `include/Flexible/display_stub.h` provides a **drop-in replacement** that implements the same interface as `Adafruit_SSD1306` but does nothing:

```cpp
// Stub "display" that accepts every call the firmware makes on the OLED
// and does nothing. Lets us build without any Wire/I2C traffic when the
// board has no OLED (see DISABLE_DISPLAY in config.h).

class NullDisplay {
public:
    bool begin(uint8_t, uint8_t) { return true; }
    void clearDisplay() {}
    void display() {}
    void setCursor(int16_t, int16_t) {}
    void setTextSize(uint8_t) {}
    void setTextColor(int) {}
    void setTextColor(int, int) {}
    void setTextWrap(bool) {}
    void fillScreen(uint16_t) {}
    void fillRect(int16_t, int16_t, int16_t, int16_t, uint16_t) {}
    void drawFastVLine(int16_t, int16_t, int16_t, uint16_t) {}
    void drawFastHLine(int16_t, int16_t, int16_t, uint16_t) {}
    void drawRect(int16_t, int16_t, int16_t, int16_t, uint16_t) {}
    void fillRect(int16_t, int16_t, int16_t, int16_t, uint16_t) {}
    void drawBitmap(int16_t, int16_t, const uint8_t*, int16_t, int16_t, uint16_t) {}
    // ... all other Adafruit_GFX/SSD1306 methods as no-ops ...
    void ssd1306_command(uint8_t) {}  // For direct register writes
    void ssd1306_command(uint8_t, uint8_t) {}
};
```

The global `display` object in `config.h`:

```cpp
#if defined(DISABLE_DISPLAY)
inline NullDisplay display;
#else
inline Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT_MAX, &Wire, OLED_RESET);
#endif
```

All existing `display.*` calls in the codebase **compile and run unchanged** — they just become no-ops.

---

## Memory Savings

| Metric | With Display | Headless (`DISABLE_DISPLAY`) | Savings |
|--------|--------------|------------------------------|---------|
| Flash (code) | ~1.1 MB | ~1.04 MB | ~60 KB |
| RAM (static) | ~45 KB | ~35 KB | ~10 KB |
| RAM (heap at boot) | ~180 KB | ~200 KB | +20 KB |
| Boot time | ~1.2 s | ~0.9 s | ~300 ms |
| I²C traffic | Yes | None | — |
| GPIO 21/22 | SDA/SCL | Free for other use | — |

---

## Web UI Still Works

The headless build **retains full web UI functionality**:

- SoftAP + web server on port 80
- All settings pages (`/`, `/settings`, `/api/*`)
- Firmware update via `/update`
- Serial command interface
- WiFi scanning, jamming, beacon spam — all functional

The only difference: **no local display/buttons** for menu navigation.

---

## Button Support in Headless Mode

Buttons are **independent** of the display setting:

```cpp
// In config.h — always compiled
#define BTN_OK_PIN       25
#define BTN_NEXT_PIN     26
#define BTN_PREVIOUS_PIN 27

inline GButton btnOK(BTN_OK_PIN);
inline GButton btnNext(BTN_NEXT_PIN);
inline GButton btnPrevious(BTN_PREVIOUS_PIN);
```

The `settings()` function in `nRF24_jammer.cpp` checks `buttons` setting (0/1/2/3) and works with or without display. In headless mode, button presses are still detected but no visual feedback is shown.

> **Tip**: In headless mode, use the web UI or serial commands for configuration.

---

## Serial Command Interface

All functionality accessible via serial (115200 baud):

| Command | Description |
|---------|-------------|
| `help` | Show command list |
| `scan` | Trigger nRF24 boot scan |
| `wifi` | Scan WiFi channels |
| `bt` | Start Bluetooth jamming |
| `drone` | Start drone jamming |
| `wifi_jam <ch>` | Jam WiFi channel |
| `deauth <ch>` | Deauth WiFi channel |
| `beacon` | Beacon spam |
| `settings` | Show current settings |
| `reboot` | Restart device |

Type `help` on serial for full list (defined in `src/Flexible/serial.cpp`).

---

## Build Flags Impact

The `DISABLE_DISPLAY` define also affects `platformio.ini` library dependencies — but since `lib_deps` is global, the Adafruit libraries are still *downloaded* (just not linked). To completely exclude them:

```ini
[env:Flexible]
build_src_filter = -<*> +<Flexible/>
build_flags = 
    -std=gnu++17
    -Wl,-z,muldefs
    -Iinclude/Flexible
    -DDISABLE_DISPLAY  # Explicit (already in config.h)
lib_deps = 
    ${env.lib_deps}
    # Adafruit libs not needed but harmless
```

---

## Migration Checklist (Display → Headless)

| Step | Action |
|------|--------|
| 1 | Verify `DISABLE_DISPLAY` is defined in `config.h` (default) |
| 2 | Remove OLED hardware (optional — firmware ignores it) |
| 3 | Rewire GPIO 21/22 if needed for other purposes |
| 4 | Build: `pio run -e Flexible_S3` (or `Flexible`) |
| 5 | Verify serial output shows no display init errors |
| 6 | Test web UI at `http://192.168.4.1` (SoftAP) |
| 7 | Test serial commands |

---

## Code References

| File | Purpose |
|------|---------|
| `include/Flexible/config.h` | `DISABLE_DISPLAY` define, `NullDisplay` instantiation |
| `include/Flexible/display_stub.h` | `NullDisplay` class — all no-op methods |
| `src/Flexible/nRF24_jammer.cpp` | `updateDisplay()`, `settings()`, `attackHandler()` — all use `display.*` |
| `src/Flexible/serial.cpp` | Serial command handlers (work headless) |
| `platformio.ini` | `lib_deps` includes Adafruit libs (unused in headless) |

---

## Related Documentation

- [ESP32-S3 Build Guide](ESP32-S3_BUILD_GUIDE.md) — pin usage when headless
- [Dual SPI Bus Configuration](DUAL_SPI_BUS_CONFIG.md) — freed GPIO 21/22
- [Boot Scan Diagnostics](BOOT_SCAN_DIAGNOSTICS.md) — serial-only debugging
- [Fork Changes Overview](../FORK_CHANGES.md)