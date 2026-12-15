# Boot Scan Diagnostics

On every boot, the firmware performs a comprehensive **SPI bus scan** to auto-detect nRF24L01+ modules. All scan output is prefixed with `[SCAN]` for easy filtering.

---

## Scan Overview

The scan runs in `handlenRF24Scan()` (`src/Flexible/nRF24_jammer.cpp`) and performs:

1. **Primary bus scan** (always) — tests all valid GPIOs for CSN response, then pairs CE pins
2. **Secondary bus scan** (if `spi_mode == 1`) — tests fixed CSN/CE pins
3. **Results persisted** to Preferences (`nRF24_ce_pins`, `nRF24_csn_pins`, `nRF24_count`)
4. **Radio-to-bus assignment** stored in `radio_spi_bus[]`

---

## Log Format

All scan lines use the `[SCAN]` prefix:

```
[SCAN] <component> <detail>
```

### Primary Bus Scan

```
[SCAN] SPI Bus 1 (primary) SCK=12 MISO=13 MOSI=11
[SCAN] Bus1 CSN=5 responds (RF_CH readback ok)
[SCAN] Bus1 module OK: CE=4 CSN=5
[SCAN] Bus1 FAIL: no radio responds on any CSN - check 3.3V power, GND, SCK=12 MISO=13 MOSI=11 and CSN wires
[SCAN] Bus1 WARN: 2 CSN found but 1 CE paired - check CE wires
```

### Secondary Bus Scan

```
[SCAN] SPI Bus 2 (secondary) SCK=14 MISO=21 MOSI=18 CSN=40 CE=41
[SCAN] Bus2 raw CONFIG=0x08 STATUS=0x0E RF_CH=0x02 readback=0x33 csn_ok=1
[SCAN] Bus2 CE=41 test STATUS=0x2E FIFO before=0x00 after=0x10 ce_ok=1
[SCAN] Bus2 module OK: CE=41 CSN=40
[SCAN] Bus2 FAIL: radio not responding on CSN=40 - check 3.3V power, GND, SCK=14 MISO=21 MOSI=18 CSN=40
[SCAN] Bus2 FAIL: CSN=40 responds but CE=41 does not trigger transmission - check CE wire (GPIO41), GND and radio power
[SCAN] Bus2 FAIL: cannot create SPI interface
```

### Summary

```
[SCAN] nRF24 modules found: 2
[SCAN] module 0: CE=4 CSN=5 bus=0
[SCAN] module 1: CE=41 CSN=40 bus=1
```

---

## Message Reference

### Primary Bus Messages

| Message | Level | Meaning | Action |
|---------|-------|---------|--------|
| `SPI Bus 1 (primary) SCK=X MISO=Y MOSI=Z` | INFO | Primary bus pins configured | Verify matches wiring |
| `Bus1 CSN=N responds (RF_CH readback ok)` | INFO | nRF24 detected at CSN=N | Normal |
| `Bus1 module OK: CE=N CSN=M` | ✅ SUCCESS | Complete radio found (CSN+CE paired) | Normal |
| `Bus1 FAIL: no radio responds...` | ❌ ERROR | No radios on primary bus | Check power, GND, SPI wiring, CSN wires |
| `Bus1 WARN: X CSN found but Y CE paired` | ⚠️ WARN | CSN/CE count mismatch | Check CE wiring for unpaired CSNs |

### Secondary Bus Messages

| Message | Level | Meaning | Action |
|---------|-------|---------|--------|
| `SPI Bus 2 (secondary) SCK=X MISO=Y MOSI=Z CSN=A CE=B` | INFO | Secondary bus pins configured | Verify matches wiring |
| `Bus2 raw CONFIG=0xXX STATUS=0xXX RF_CH=0xXX readback=0xXX csn_ok=1` | DEBUG | Raw register dump + CSN test | Normal if `csn_ok=1` |
| `Bus2 CE=N test STATUS=0xXX FIFO before=0xXX after=0xXX ce_ok=1` | DEBUG | CE pulse test result | Normal if `ce_ok=1` |
| `Bus2 module OK: CE=N CSN=M` | ✅ SUCCESS | Secondary radio fully working | Normal |
| `Bus2 FAIL: radio not responding on CSN=N` | ❌ ERROR | CSN test failed (no SPI comms) | Check power, GND, SCK/MISO/MOSI/CSN wiring |
| `Bus2 FAIL: CSN=N responds but CE=M does not trigger` | ❌ ERROR | SPI works but CE pulse fails | Check CE wire (GPIO M), radio power |
| `Bus2 FAIL: cannot create SPI interface` | ❌ ERROR | `SPIClass` construction failed | Check `SPI_BUS_2_NUM`, pin conflicts |

### Summary Messages

| Message | Meaning |
|---------|---------|
| `nRF24 modules found: N` | Total radios detected |
| `module I: CE=X CSN=Y bus=Z` | Per-radio assignment (bus 0=primary, 1=secondary) |

---

## Diagnostic Flowchart

```
BOOT
  │
  ▼
[SCAN] SPI Bus 1 (primary) SCK=... MISO=... MOSI=...
  │
  ├──► No CSN responds ──► [SCAN] Bus1 FAIL: no radio responds...
  │       │
  │       ▼
  │   CHECK: 3.3V? GND? SCK/MISO/MOSI continuity? CSN wires?
  │       │
  │       ▼
  │   (If fixed) Reboot → should detect
  │
  ├──► CSN responds ──► [SCAN] Bus1 CSN=N responds...
  │       │
  │       ▼
  │   CE pairing test...
  │       │
  │       ├──► CE OK ──► [SCAN] Bus1 module OK: CE=X CSN=Y
  │       │
  │       └──► CE FAIL ──► [SCAN] Bus1 WARN: X CSN ma Y CE...
  │               │
  │               ▼
  │           CHECK: CE wire continuity, correct GPIO?
  │
  ▼
(spi_mode == 1?)
  │
  ├──► NO ──► Summary → Done
  │
  └──► YES ──► [SCAN] SPI Bus 2 (secondary)...
          │
          ├──► CSN test FAIL ──► [SCAN] Bus2 FAIL: radio not responding...
          │       │
          │       ▼
          │   CHECK: Secondary bus power, SPI pins, CSN=40 wire
          │
          ├──► CSN OK, CE FAIL ──► [SCAN] Bus2 FAIL: CSN responds but CE...
          │       │
          │       ▼
          │   CHECK: CE=41 wire, radio power
          │
          └──► ALL OK ──► [SCAN] Bus2 module OK: CE=41 CSN=40
                  │
                  ▼
              Summary → Done
```

---

## Common Scenarios

### Scenario 1: Single Radio on Primary Bus (Classic ESP32)

```
[SCAN] SPI Bus 1 (primary) SCK=14 MISO=12 MOSI=13
[SCAN] Bus1 CSN=5 responds (RF_CH readback ok)
[SCAN] Bus1 module OK: CE=4 CSN=5
[SCAN] nRF24 modules found: 1
[SCAN] module 0: CE=4 CSN=5 bus=0
```
✅ **Normal** — Single radio, `spi_mode` can be 0 or 1.

### Scenario 2: Dual Radio (ESP32-S3, Default Pins)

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
✅ **Optimal** — Dual bus, parallelism ready.

### Scenario 3: Secondary Bus Wiring Error

```
[SCAN] SPI Bus 1 (primary) SCK=12 MISO=13 MOSI=11
[SCAN] Bus1 CSN=5 responds (RF_CH readback ok)
[SCAN] Bus1 module OK: CE=4 CSN=5

[SCAN] SPI Bus 2 (secondary) SCK=14 MISO=21 MOSI=18 CSN=40 CE=41
[SCAN] Bus2 raw CONFIG=0x08 STATUS=0x0E RF_CH=0x02 readback=0xFF csn_ok=0
[SCAN] Bus2 FAIL: radio not responding on CSN=40 - check 3.3V power, GND, SCK=14 MISO=21 MOSI=18 CSN=40
[SCAN] nRF24 modules found: 1
[SCAN] module 0: CE=4 CSN=5 bus=0
```
❌ **Fix**: Check secondary bus wiring — SCK/MISO/MOSI/CSN continuity, 3.3V/GND.

### Scenario 4: CE Wire Disconnected (Secondary)

```
[SCAN] SPI Bus 2 (secondary) SCK=14 MISO=21 MOSI=18 CSN=40 CE=41
[SCAN] Bus2 raw CONFIG=0x08 STATUS=0x0E RF_CH=0x02 readback=0x33 csn_ok=1
[SCAN] Bus2 CE=41 test STATUS=0x0E FIFO before=0x00 after=0x00 ce_ok=0
[SCAN] Bus2 FAIL: CSN=40 responds but CE=41 does not trigger transmission - check CE wire (GPIO41), GND and radio power
```
❌ **Fix**: CE wire (GPIO 41) loose or wrong pin. Radio receives SPI but doesn't transmit.

---

## Register Values Reference

### CONFIG Register (0x00)
| Value | Meaning |
|-------|---------|
| `0x08` | Default: Power up, PRX, CRC 2 bytes |
| `0x0E` | After init: Power up, PTX, CRC 2 bytes |

### STATUS Register (0x07)
| Bit | Name | Meaning |
|-----|------|---------|
| 7 | — | Reserved |
| 6 | RX_DR | RX data ready |
| 5 | TX_DS | TX data sent **(key for CE test)** |
| 4 | MAX_RT | Max retries exceeded |
| 3:1 | RX_P_NO | RX pipe number |
| 0 | TX_FULL | TX FIFO full |

**CE test passes** when `(STATUS & 0x20) != 0` (TX_DS set) after CE pulse.

### FIFO_STATUS Register (0x17)
| Bit | Name |
|-----|------|
| 4 | TX_EMPTY |
| 5 | TX_FULL |

CE test also checks: `FIFO before TX_EMPTY=1` → `FIFO after TX_EMPTY=0` (payload moved to TX).

---

## Filtering Serial Output

### Show Only Scan Logs
```bash
pio device monitor -e Flexible_S3 -b 115200 --filter "SCAN"
```

### grep in Terminal
```bash
pio device monitor -e Flexible_S3 -b 115200 | grep "\[SCAN\]"
```

### Save to File
```bash
pio device monitor -e Flexible_S3 -b 115200 > scan_log.txt
# Then: grep "\[SCAN\]" scan_log.txt
```

---

## Code References

| File | Function | Lines |
|------|----------|-------|
| `src/Flexible/nRF24_jammer.cpp` | `handlenRF24Scan()` | 173–488 |
| `include/Flexible/config.h` | `isValidGpio()`, `getMaxGpio()` | 218–247 |
| `src/Flexible/jam.cpp` | `HSPI_init()`, `HSPI_deinit()` | 31–42, 55–58 |

---

## Related Documentation

- [Dual SPI Bus Configuration](DUAL_SPI_BUS_CONFIG.md) — pin assignments
- [ESP32-S3 Build Guide](ESP32-S3_BUILD_GUIDE.md) — S3 pin constraints
- [Parallelism Mode](PARALLELISM_MODE.md) — bus assignment → task pinning
- [Fork Changes Overview](../FORK_CHANGES.md)