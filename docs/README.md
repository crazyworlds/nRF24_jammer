# Documentation Index

This directory contains fork-specific documentation for the nRF24_jammer Flexible fork. The upstream README.md is preserved at the repository root.

---

## Quick Links

| Document | Description | Start Here? |
|----------|-------------|-------------|
| [Fork Changes Overview](../FORK_CHANGES.md) | Complete technical specification of all fork changes | ✅ **Yes** |
| [ESP32-S3 Build Guide](ESP32-S3_BUILD_GUIDE.md) | Building, wiring, and deploying on ESP32-S3 | ✅ For S3 users |
| [Dual SPI Bus Configuration](DUAL_SPI_BUS_CONFIG.md) | Pinouts, wiring, and bus assignment logic | For dual-radio setups |
| [Parallelism Mode](PARALLELISM_MODE.md) | Dual-core jamming, task pinning, performance | For max throughput |
| [Headless Build (DISABLE_DISPLAY)](HEADLESS_BUILD.md) | Building without OLED, memory savings | For headless deployments |
| [Boot Scan Diagnostics](BOOT_SCAN_DIAGNOSTICS.md) | Interpreting `[SCAN]` serial logs | For debugging |
| [SoftAP Restore Fix](SOFTAP_RESTORE_FIX.md) | WiFi AP auto-restore after scans | For web UI reliability |

---

## Feature Matrix

| Feature | Classic ESP32 | ESP32-S3 | Documentation |
|---------|---------------|----------|---------------|
| Single SPI bus | ✅ | ✅ | [Dual SPI Bus](DUAL_SPI_BUS_CONFIG.md) |
| Dual SPI bus | ✅ (fixed pins) | ✅ (mappable) | [Dual SPI Bus](DUAL_SPI_BUS_CONFIG.md) |
| Parallelism (dual-core) | ✅ | ✅ | [Parallelism Mode](PARALLELISM_MODE.md) |
| Headless build | ✅ | ✅ | [Headless Build](HEADLESS_BUILD.md) |
| Boot scan diagnostics | ✅ | ✅ | [Boot Scan Diagnostics](BOOT_SCAN_DIAGNOSTICS.md) |
| SoftAP restore fix | ✅ | ✅ | [SoftAP Restore Fix](SOFTAP_RESTORE_FIX.md) |
| Vendored NimBLE 2.5.0 | ✅ | ✅ | [Fork Changes](../FORK_CHANGES.md) |
| Web UI / Serial CLI | ✅ | ✅ | [Fork Changes](../FORK_CHANGES.md) |

---

## Build Environments (platformio.ini)

| Environment | Target | Use Case |
|-------------|--------|----------|
| `Flexible` | ESP32 DevKit (classic) | Original hardware |
| `Flexible_S3` | ESP32-S3-DevKitC-1 | **Recommended for new builds** |

```bash
# Build for ESP32-S3 (recommended)
pio run -e Flexible_S3 -t upload

# Build for classic ESP32
pio run -e Flexible -t upload
```

---

## Default Configuration

The fork ships with these defaults in `include/Flexible/config.h`:

```cpp
#define DISABLE_DISPLAY          // Headless by default
inline int spi_mode = 1;         // Dual SPI bus enabled
inline int parallelism_mode = 1; // Dual-core parallelism enabled
```

Override in `platformio.ini` or web UI as needed.

---

## Hardware Requirements

### Minimum (Single Radio)
- ESP32 or ESP32-S3 board
- 1 × nRF24L01+ (PA/LNA recommended)
- 3.3V power supply (adequate for radio)

### Recommended (Dual Radio + Parallelism)
- ESP32-S3-DevKitC-1 (dual-core, mappable SPI)
- 2 × nRF24L01+ PA/LNA
- Wires for two independent SPI buses
- 3.3V supply with ≥500 mA capacity

---

## Getting Started

1. **Read** [Fork Changes Overview](../FORK_CHANGES.md) for complete feature list
2. **Choose** your target: ESP32-S3 (recommended) or classic ESP32
3. **Follow** [ESP32-S3 Build Guide](ESP32-S3_BUILD_GUIDE.md) or adapt for classic
4. **Wire** according to [Dual SPI Bus Configuration](DUAL_SPI_BUS_CONFIG.md)
5. **Build & Upload**: `pio run -e Flexible_S3 -t upload`
6. **Monitor**: `pio device monitor -e Flexible_S3 -b 115200`
7. **Verify** `[SCAN]` logs show radios detected
8. **Connect** to `jammer` AP (password: `W0rthlessS0ul`) for web UI

---

## Troubleshooting Quick Reference

| Symptom | Check |
|---------|-------|
| No `[SCAN]` output | Serial baud rate (115200), USB CDC enumeration |
| `Bus1 FAIL: no radio responds` | Primary bus power, GND, SCK/MISO/MOSI, CSN wires |
| `Bus2 FAIL: radio not responding` | Secondary bus wiring, `spi_mode=1` in config |
| `Bus2 FAIL: CE does not trigger` | CE wire (GPIO 22 default), radio power |
| AP disappears after scan | Fixed in fork — see [SoftAP Restore Fix](SOFTAP_RESTORE_FIX.md) |
| Web UI not loading | AP mode enabled? (`access_point=0`), correct IP (192.168.4.1) |
| Build fails | PlatformIO updated? `pio update` |

---

## Contributing

This fork's documentation lives in `docs/`. To add/update:

1. Edit/create `.md` files in `docs/`
2. Update this `docs/README.md` index
3. Keep upstream `README.md` untouched (fork section only)
4. Cross-link related documents

---

## License

Same as upstream: MIT License (see repository root).