#include "scan.h"
#include <esp_wifi.h>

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
  // (enableAP(false)), then AP_STA + softAP with an explicit channel.
  // Previously this just did mode(AP_STA)+softAP(): when scan_wifi_APs()
  // had already restored the AP once, the second softAP() found the AP
  // config "equal" and returned true without ever (re)starting beaconing
  // after the STA scan, so softAP reported STARTED while the "jammer"
  // network was never on air (verified with an external Wi-Fi scan).
  WiFi.disconnect(true);
  WiFi.softAPdisconnect(true);
  delay(100);

  WiFi.mode(WIFI_AP_STA);
  delay(100);

  bool ok = WiFi.softAP(ssid.c_str(), password.c_str(), 1, 0, 4);
  WiFi.setSleep(false);
  delay(100);

  wifi_config_t apConf;
  int apChannel = -1;
  if ( esp_wifi_get_config(WIFI_IF_AP, &apConf) == ESP_OK )
    apChannel = apConf.ap.channel;
  Serial.printf("[AP] softAP ssid=\"%s\" %s ip=%s mode=%d sta_channel=%d ap_channel=%d\n",
                ssid.c_str(), ok ? "STARTED" : "FAILED",
                WiFi.softAPIP().toString().c_str(), (int)WiFi.getMode(),
                (int)WiFi.channel(), apChannel);
  if ( !ok )
    Serial.println("[AP] check ssid/password in settings (defaults: jammer / W0rthlessS0ul)");
  return ok;
}

int scan_wifi_APs(int *channels, bool mode)
{
  if ( access_point == 0 )
    WiFi.softAPdisconnect();
  WiFi.mode(WIFI_STA);
  int channelCount = 0;
  int networks     = WiFi.scanNetworks();
  if ( networks < 0 )
    networks = 0; // scan failure: report no networks instead of -1

  if ( mode )
  {
    memset(channels, 0, 14 * sizeof(int));

    for ( int channel = 1; channel <= 14; channel++ )
    {
      bool channelHasNetworks = false;

      for ( int i = 0; i < networks; i++ )
      {
        if ( WiFi.channel(i) == channel )
        {
          channelHasNetworks = true;
          break;
        }
      }

      if ( channelHasNetworks )
      {
        channels[channelCount] = channel;
        channelCount++;
      }
    }

    if ( access_point == 0 )
      startAccessPoint();
    return channelCount;
  }
  else
  {
    memset(channels, 0, 14 * sizeof(int));
    std::fill(std::begin(APs_array), std::end(APs_array), "");

    for ( int channel = 1; channel <= 14; channel++ )
    {
      bool channelHasNetworks = false;
      int  temp               = 0;
      for ( int i = 0; i < networks; i++ )
      {
        if ( WiFi.channel(i) == channel )
        {
          temp++;
          APs_array[channel - 1] = APs_array[channel - 1] + WiFi.SSID(i) + '\n';
          channelHasNetworks     = true;
        }
      }
      channels[channel - 1] = temp;
      if ( channelHasNetworks )
        channelCount++;
    }
    if ( access_point == 0 )
      startAccessPoint();
    return networks;
  }
}

int scan_BLE()
{
  BLEDevice::init("");
  delay(100);

  for ( int i = 0; i < 100; i++ )
  {
    BLE_MAC[i]              = "";
    BLE_RSSI[i]             = 0;
    BLE_Name[i]             = "";
    BLE_ManufacturerData[i] = "";
    BLE_Payload[i]          = "";
  }

  NimBLEScan *pBLEScan = NimBLEDevice::getScan();
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);

  NimBLEScanResults foundDevices = pBLEScan->getResults(5000, false);

  int count = foundDevices.getCount();

  for ( int i = 0; i < count && i < 100; i++ )
  {
    const NimBLEAdvertisedDevice *device = foundDevices.getDevice(i);

    BLE_MAC[i]  = device->getAddress().toString().c_str();
    BLE_RSSI[i] = device->getRSSI();

    if ( device->haveName() )
    {
      BLE_Name[i] = device->getName().c_str();
    }
    else
    {
      BLE_Name[i] = "(unknown)";
    }

    if ( device->haveManufacturerData() )
    {
      std::string mdata    = device->getManufacturerData();
      // 3 chars per byte ("XX ") + NUL: 80 bytes need 241, buffer is 256
      char        hex[256] = {0};
      for ( size_t j = 0; j < mdata.length() && j < 80; j++ )
      {
        sprintf(hex + strlen(hex), "%02X ", (uint8_t)mdata[j]);
      }
      BLE_ManufacturerData[i] = hex;
    }

    const std::vector<uint8_t> &payloadVec = device->getPayload();
    size_t                      len        = payloadVec.size();

    // 3 chars per byte ("XX ") + NUL: 255-byte payload needs 766, buffer is 800
    char hexPayload[800] = {0};
    for ( size_t j = 0; j < len && j < 255; j++ )
    {
      sprintf(hexPayload + strlen(hexPayload), "%02X ", payloadVec[j]);
    }
    BLE_Payload[i] = hexPayload;
  }

  if ( pBLEScan->isScanning() )
    pBLEScan->stop();
  NimBLEDevice::deinit(true);
  esp_bt_controller_disable();
  delay(100);
  esp_bt_controller_deinit();

  return count;
}