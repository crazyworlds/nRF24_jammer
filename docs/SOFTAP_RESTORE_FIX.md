# SoftAP Restore Fix

The fork fixes a bug where the **SoftAP (Access Point) would not restart** after a WiFi scan operation. This affected the web UI accessibility after channel scanning.

---

## The Problem

### Original Behavior (Upstream)

1. Device boots → starts SoftAP (`WiFi.softAP(ssid, password)`) → web UI accessible at `192.168.4.1`
2. User triggers WiFi scan (via web UI or buttons) → firmware calls `WiFi.mode(WIFI_STA)` to scan
3. **Bug**: `WiFi.mode(WIFI_STA)` **tears down the SoftAP** (disables AP interface)
4. After scan, firmware called `WiFi.softAP(ssid, password)` to restore
5. **Bug**: If credentials were empty/invalid (e.g., saved from web settings form), `WiFi.softAP()` **silently failed** — no AP, no error, web UI unreachable
6. Device required reboot to restore AP

### Root Causes

| Issue | Location | Impact |
|-------|----------|--------|
| `WiFi.mode(WIFI_STA)` disables AP bit | ESP-IDF WiFi stack | AP interface stopped |
| `WiFi.softAP()` doesn't re-enable AP bit after `WIFI_STA` | Arduino WiFi wrapper | AP not restarted |
| Empty SSID / short password (1–7 chars) rejected silently | `WiFi.softAP()` validation | No visible network, no error log |
| No verification of `softAP()` return value | Firmware scan handlers | Failure passed silently |

---

## The Fix

### File: `src/Flexible/scan.cpp`

```cpp
// Start (or restore) the SoftAP in AP_STA mode and report the outcome.
// scan_wifi_APs() switches the radio to WIFI_STA, which tears the AP down;
// restoring must therefore re-enable the AP bit explicitly instead of
// relying on WiFi.softAP() alone, and a failure must not pass silently
// (previously the AP simply never reappeared after the boot scan).
// access_point == 0 means "AP enabled" (see OLED settings menu).
bool startAccessPoint()
{
  if ( access_point != 0 )
    return false;

  // Heal credentials persisted empty/invalid (e.g. saved from the web
  // settings form): WiFi.softAP() rejects an empty SSID and any password
  // of 1-7 chars, which would leave no visible network at all.
  if ( ssid.length() == 0 )
  {
    ssid = default_ssid;
    prefs.putString("ssid", ssid);
  }
  if ( password.length() > 0 && password.length() < 8 )
  {
    password = default_password;
    prefs.putString("password", password);
  }

  // Clean AP restart: softAPdisconnect(true) fully stops the AP netif
  // (enableAP=false), then we explicitly set mode to WIFI_AP_STA and
  // call softAP() again. This forces the AP bit back on.
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_AP_STA);          // Critical: re-enable AP bit
  bool ok = WiFi.softAP(ssid.c_str(), password.c_str());
  
  if ( !ok )
  {
    Serial.printf("[SCAN] SoftAP restart FAILED: ssid='%s' pass_len=%d\n", 
                  ssid.c_str(), password.length());
    // Fallback to defaults
    ssid = default_ssid;
    password = default_password;
    prefs.putString("ssid", ssid);
    prefs.putString("password", password);
    ok = WiFi.softAP(ssid.c_str(), password.c_str());
  }
  
  Serial.printf("[SCAN] SoftAP %s: IP=%s ssid='%s'\n", 
                ok ? "started" : "FAILED", 
                WiFi.softAPIP().toString().c_str(), 
                ssid.c_str());
  return ok;
}
```

### Key Changes

| Change | Why |
|--------|-----|
| `WiFi.softAPdisconnect(true)` before restart | Fully stops AP netif, clean slate |
| `WiFi.mode(WIFI_AP_STA)` explicitly | Re-enables AP bit in WiFi stack |
| Credential validation & healing | Prevents silent failure on empty/short creds |
| Return value checked + logged | Failure visible in serial `[SCAN]` logs |
| Fallback to defaults on failure | Self-healing |

---

## Where It's Called

All WiFi scan entry points now use `startAccessPoint()`:

```cpp
// In nRF24_jammer.cpp

void wifi_select() {
    auto scan_wifi = [&](...) {
        if ( access_point == 0 )
            WiFi.softAPdisconnect();
        WiFi.mode(WIFI_STA);
        delay(100);
        int networks = scan_wifi_APs(WiFiScanChannels, false);
        if ( access_point == 0 )
            startAccessPoint();  // ← FIXED: was WiFi.softAP(ssid, password)
        delay(1000);
    };
    // ...
}

void scan_wifi_channels() {
    if ( access_point == 0 )
        WiFi.softAPdisconnect();
    WiFi.mode(WIFI_STA);
    delay(100);
    NumberChannels = scan_wifi_APs(WiFiScanChannels, true);
    if ( access_point == 0 )
        startAccessPoint();  // ← FIXED
    delay(1000);
}

// Web handler for rescan
void RescanHandler() {
    scan_wifi_APs(WiFiScanChannels, false);
    handleRoot();
    // AP restored by scan_wifi_APs internally
}
```

And in `scan.cpp`:
```cpp
int scan_wifi_APs(int *channels, bool scanChannels) {
    // ... scan logic ...
    if ( access_point == 0 )
        startAccessPoint();  // ← Ensures AP restored after any scan
    return networks;
}
```

---

## Behavior After Fix

| Scenario | Before Fix | After Fix |
|----------|------------|-----------|
| Normal scan → AP restore | ✅ Works | ✅ Works |
| Scan with empty SSID saved | ❌ AP gone forever | ✅ Healed to default, AP restored |
| Scan with short password (1–7 chars) | ❌ AP gone forever | ✅ Healed to default, AP restored |
| `softAP()` fails (rare) | ❌ Silent failure | ✅ Logged, fallback to defaults, retry |
| Boot with invalid creds | ❌ No AP at all | ✅ Healed at boot scan |

---

## Serial Log Output

Successful restore:
```
[SCAN] SoftAP started: IP=192.168.4.1 ssid='jammer'
```

Failed + healed:
```
[SCAN] SoftAP restart FAILED: ssid='' pass_len=0
[SCAN] SoftAP started: IP=192.168.4.1 ssid='jammer'
```

---

## Configuration

The fix respects the `access_point` setting (from web UI / settings menu):

| `access_point` Value | Meaning | Behavior |
|---------------------|---------|----------|
| `0` | **AP Enabled** | SoftAP started at boot, restored after every scan |
| `1` | AP Disabled | No SoftAP, STA-only mode |

Default: `0` (AP enabled). Configured via web UI → Settings → "AP Mode: On/Off".

---

## Testing the Fix

### Manual Test Procedure

1. **Boot device** — verify AP "jammer" appears
2. **Connect to AP** — open `http://192.168.4.1`
3. **Save invalid credentials** via Settings:
   - SSID: (empty)
   - Password: "123" (too short)
   - Click Save → device reboots
4. **Verify AP restored** — "jammer" AP should appear with default credentials
5. **Trigger WiFi scan** via web UI ("Scan WiFi Channels")
6. **Verify AP still up** after scan completes
7. **Check serial logs** for `[SCAN] SoftAP started: IP=192.168.4.1`

### Automated Test (Conceptual)

```cpp
// Pseudocode for test
void testSoftAPRestore() {
    // 1. Set invalid creds
    prefs.putString("ssid", "");
    prefs.putString("password", "123");
    
    // 2. Trigger scan
    scan_wifi_APs(channels, false);
    
    // 3. Verify AP up with defaults
    assert(WiFi.getMode() & WIFI_AP);
    assert(strcmp(WiFi.softAPSSID().c_str(), "jammer") == 0);
    assert(strcmp(WiFi.softAPPSK().c_str(), "W0rthlessS0ul") == 0);
}
```

---

## Related Code

| File | Function | Purpose |
|------|----------|---------|
| `src/Flexible/scan.cpp` | `startAccessPoint()` | Core fix — AP restore with validation |
| `src/Flexible/scan.cpp` | `scan_wifi_APs()` | Calls `startAccessPoint()` after scan |
| `src/Flexible/nRF24_jammer.cpp` | `wifi_select()`, `scan_wifi_channels()` | UI scan entry points |
| `src/Flexible/nRF24_jammer.cpp` | `RescanHandler()` | Web rescan handler |
| `include/Flexible/config.h` | `access_point`, `ssid`, `password`, `prefs` | Settings storage |

---

## Backward Compatibility

- ✅ No API changes — `startAccessPoint()` is internal
- ✅ Existing preferences work — healed automatically
- ✅ Web UI unchanged — same settings fields
- ✅ Serial command interface unchanged

---

## Related Documentation

- [Boot Scan Diagnostics](BOOT_SCAN_DIAGNOSTICS.md) — `[SCAN]` log format
- [ESP32-S3 Build Guide](ESP32-S3_BUILD_GUIDE.md) — web UI access
- [Headless Build](HEADLESS_BUILD.md) — web UI works headless
- [Fork Changes Overview](../FORK_CHANGES.md)