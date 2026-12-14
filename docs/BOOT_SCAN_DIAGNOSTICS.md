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
[SCAN] SPI Bus 1 (primario) SCK=12 MISO=13 MOSI=11
[SCAN] Bus1 CSN=5 risponde (RF_CH readback ok)
[SCAN] Bus1 modulo OK: CE=4 CSN=5
[SCAN] Bus1 FAIL: nessuna radio risponde su nessun CSN - controllare alimentazione 3.3V, GND, SCK=12 MISO=13 MOSI=11 e i fili CSN
[SCAN] Bus1 WARN: 2 CSN trovati ma 1 CE abbinati - verificare i fili CE
```

### Secondary Bus Scan

```
[SCAN] SPI Bus 2 (secondario) SCK=9 MISO=10 MOSI=8 CSN=21 CE=22
[SCAN] Bus2 raw CONFIG=0x08 STATUS=0x0E RF_CH=0x02 readback=0x33 csn_ok=1
[SCAN] Bus2 CE=22 test STATUS=0x2E FIFO prima=0x00 dopo=0x10 ce_ok=1
[SCAN] Bus2 modulo OK: CE=22 CSN=21
[SCAN] Bus2 FAIL: radio non risponde su CSN=21 - controllare alimentazione 3.3V, GND, SCK=9 MISO=10 MOSI=8 CSN=21
[SCAN] Bus2 FAIL: CSN=21 risponde ma CE=22 non innesca la trasmissione - controllare filo CE (GPIO22), GND e alimentazione radio
[SCAN] Bus2 FAIL: impossibile creare l'interfaccia SPI
```

### Summary

```
[SCAN] moduli nRF24 trovati: 2
[SCAN] modulo 0: CE=4 CSN=5 bus=0
[SCAN] modulo 1: CE=22 CSN=21 bus=1
```

---

## Message Reference

### Primary Bus Messages

| Message | Level | Meaning | Action |
|---------|-------|---------|--------|
| `SPI Bus 1 (primario) SCK=X MISO=Y MOSI=Z` | INFO | Primary bus pins configured | Verify matches wiring |
| `Bus1 CSN=N risponde (RF_CH readback ok)` | INFO | nRF24 detected at CSN=N | Normal |
| `Bus1 modulo OK: CE=N CSN=M` | ✅ SUCCESS | Complete radio found (CSN+CE paired) | Normal |
| `Bus1 FAIL: nessuna radio risponde...` | ❌ ERROR | No radios on primary bus | Check power, GND, SPI wiring, CSN wires |
| `Bus1 WARN: X CSN trovati ma Y CE abbinati` | ⚠️ WARN | CSN/CE count mismatch | Check CE wiring for unpaired CSNs |

### Secondary Bus Messages

| Message | Level | Meaning | Action |
|---------|-------|---------|--------|
| `SPI Bus 2 (secondario) SCK=X MISO=Y MOSI=Z CSN=A CE=B` | INFO | Secondary bus pins configured | Verify matches wiring |
| `Bus2 raw CONFIG=0xXX STATUS=0xXX RF_CH=0xXX readback=0xXX csn_ok=1` | DEBUG | Raw register dump + CSN test | Normal if `csn_ok=1` |
| `Bus2 CE=N test STATUS=0xXX FIFO prima=0xXX dopo=0xXX ce_ok=1` | DEBUG | CE pulse test result | Normal if `ce_ok=1` |
| `Bus2 modulo OK: CE=N CSN=M` | ✅ SUCCESS | Secondary radio fully working | Normal |
| `Bus2 FAIL: radio non risponde su CSN=N` | ❌ ERROR | CSN test failed (no SPI comms) | Check power, GND, SCK/MISO/MOSI/CSN wiring |
| `Bus2 FAIL: CSN=N risponde ma CE=M non innesca` | ❌ ERROR | SPI works but CE pulse fails | Check CE wire (GPIO M), radio power |
| `Bus2 FAIL: impossibile creare l'interfaccia SPI` | ❌ ERROR | `SPIClass` construction failed | Check `SPI_BUS_2_NUM`, pin conflicts |

### Summary Messages

| Message | Meaning |
|---------|---------|
| `moduli nRF24 trovati: N` | Total radios detected |
| `modulo I: CE=X CSN=Y bus=Z` | Per-radio assignment (bus 0=primary, 1=secondary) |

---

## Diagnostic Flowchart

```
BOOT
  │
  ▼
[SCAN] SPI Bus 1 (primario) SCK=... MISO=... MOSI=...
  │
  ├──► No CSN responds ──► [SCAN] Bus1 FAIL: nessuna radio...
  │       │
  │       ▼
  │   CHECK: 3.3V? GND? SCK/MISO/MOSI continuity? CSN wires?
  │       │
  │       ▼
  │   (If fixed) Reboot → should detect
  │
  ├──► CSN responds ──► [SCAN] Bus1 CSN=N risponde...
  │       │
  │       ▼
  │   CE pairing test...
  │       │
  │       ├──► CE OK ──► [SCAN] Bus1 modulo OK: CE=X CSN=Y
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
  └──► YES ──► [SCAN] SPI Bus 2 (secondario)...
          │
          ├──► CSN test FAIL ──► [SCAN] Bus2 FAIL: radio non risponde...
          │       │
          │       ▼
          │   CHECK: Secondary bus power, SPI pins, CSN=21 wire
          │
          ├──► CSN OK, CE FAIL ──► [SCAN] Bus2 FAIL: CSN risponde ma CE...
          │       │
          │       ▼
          │   CHECK: CE=22 wire, radio power
          │
          └──► ALL OK ──► [SCAN] Bus2 modulo OK: CE=22 CSN=21
                  │
                  ▼
              Summary → Done
```

---

## Common Scenarios

### Scenario 1: Single Radio on Primary Bus (Classic ESP32)

```
[SCAN] SPI Bus 1 (primario) SCK=14 MISO=12 MOSI=13
[SCAN] Bus1 CSN=5 risponde (RF_CH readback ok)
[SCAN] Bus1 modulo OK: CE=4 CSN=5
[SCAN] moduli nRF24 trovati: 1
[SCAN] modulo 0: CE=4 CSN=5 bus=0
```
✅ **Normal** — Single radio, `spi_mode` can be 0 or 1.

### Scenario 2: Dual Radio (ESP32-S3, Default Pins)

```
[SCAN] SPI Bus 1 (primario) SCK=12 MISO=13 MOSI=11
[SCAN] Bus1 CSN=5 risponde (RF_CH readback ok)
[SCAN] Bus1 modulo OK: CE=4 CSN=5

[SCAN] SPI Bus 2 (secondario) SCK=9 MISO=10 MOSI=8 CSN=21 CE=22
[SCN] Bus2 raw CONFIG=0x08 STATUS=0x0E RF_CH=0x02 readback=0x33 csn_ok=1
[SCN] Bus2 CE=22 test STATUS=0x2E FIFO prima=0x00 dopo=0x10 ce_ok=1
[SCN] Bus2 modulo OK: CE=22 CSN=21

[SCN] moduli nRF24 trovati: 2
[SCN] modulo 0: CE=4 CSN=5 bus=0
[SCN] modulo 1: CE=22 CSN=21 bus=1
```
✅ **Optimal** — Dual bus, parallelism ready.

### Scenario 3: Secondary Bus Wiring Error

```
[SCN] SPI Bus 1 (primario) SCK=12 MISO=13 MOSI=11
[SCN] Bus1 CSN=5 risponde (RF_CH readback ok)
[SCN] Bus1 modulo OK: CE=4 CSN=5

[SCN] SPI Bus 2 (secondario) SCK=9 MISO=10 MOSI=8 CSN=21 CE=22
[SCN] Bus2 raw CONFIG=0x08 STATUS=0x0E RF_CH=0x02 readback=0xFF csn_ok=0
[SCN] Bus2 FAIL: radio non risponde su CSN=21 - controllare alimentazione 3.3V, GND, SCK=9 MISO=10 MOSI=8 CSN=21
[SCN] moduli nRF24 trovati: 1
[SCN] modulo 0: CE=4 CSN=5 bus=0
```
❌ **Fix**: Check secondary bus wiring — SCK/MISO/MOSI/CSN continuity, 3.3V/GND.

### Scenario 4: CE Wire Disconnected (Secondary)

```
[SCN] SPI Bus 2 (secondario) SCK=9 MISO=10 MOSI=8 CSN=21 CE=22
[SCN] Bus2 raw CONFIG=0x08 STATUS=0x0E RF_CH=0x02 readback=0x33 csn_ok=1
[SCN] Bus2 CE=22 test STATUS=0x0E FIFO prima=0x00 dopo=0x00 ce_ok=0
[SCN] Bus2 FAIL: CSN=21 risponde ma CE=22 non innesca la trasmissione - controllare filo CE (GPIO22), GND e alimentazione radio
```
❌ **Fix**: CE wire (GPIO 22) loose or wrong pin. Radio receives SPI but doesn't transmit.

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