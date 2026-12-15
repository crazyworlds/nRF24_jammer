#include "jam.h"

int        nrf_pa_level;
static int global_ch1, global_ch2;
volatile bool stopJam = false;

void InitRadios()
{
  for ( int i = 0; i < nrf24_count; i++ )
  {
    radios[i] = new RF24(ce_pins[i], csn_pins[i]);
  }
}
void DeinitRadios(bool stopConstCarrier)
{
  for ( int i = 0; i < nrf24_count; i++ )
  {
    if ( radios[i] != nullptr )
    {
      if ( stopConstCarrier )
      {
        radios[i]->stopConstCarrier();
      }
      radios[i]->powerDown();
      delete radios[i];
      radios[i] = nullptr;
    }
  }
}

// Channel partitioning is constant while a jam task runs: cache the division
// by nrf24_count instead of recomputing it in every loop iteration.
struct ChannelSplit
{
  int base;
  int rem;
};

static ChannelSplit splitChannels(int total)
{
  static int          cachedTotal = -1;
  static int          cachedCount = -1;
  static ChannelSplit cached      = {0, 0};

  if ( total != cachedTotal || nrf24_count != cachedCount )
  {
    cachedTotal = total;
    cachedCount = nrf24_count;
    cached.base = (nrf24_count > 0) ? total / nrf24_count : 0;
    cached.rem  = (nrf24_count > 0) ? total % nrf24_count : 0;
  }
  return cached;
}

// Initialize a single SPI bus with given pins
static void initSpiBus(SPIClass *&spi, int bus_num, int sck, int miso, int mosi)
{
  spi = new SPIClass(bus_num);
  if (spi) {
    spi->begin(sck, miso, mosi, -1);
    spi->setFrequency(16000000);
    spi->setBitOrder(MSBFIRST);
    spi->setDataMode(SPI_MODE0);
    yield();
    delayMicroseconds(100);
  }
}

// Initialize radio with common settings
static void initRadio(RF24 *radio, SPIClass *spi)
{
  if (!radio || !spi) return;
  
  radio->begin(spi);
  radio->setAutoAck(false);
  radio->stopListening();
  radio->setRetries(0, 0);
  radio->setPayloadSize(32);
  radio->setAddressWidth(3);
  
  switch (nrf_pa) {
    case 0: nrf_pa_level = RF24_PA_MAX; break;
    case 1: nrf_pa_level = RF24_PA_HIGH; break;
    case 2: nrf_pa_level = RF24_PA_LOW; break;
    case 3: nrf_pa_level = RF24_PA_MIN; break;
  }
  radio->setPALevel(nrf_pa_level, true);
  radio->setDataRate(RF24_2MBPS);
  radio->setCRCLength(RF24_CRC_DISABLED);
  radio->disableCRC();
  radio->disableAckPayload();
  radio->disableDynamicPayloads();
  
  yield();
  delayMicroseconds(50);
}

void HSPI_init()
{
  // Initialize primary SPI bus (SPI_BUS_1_NUM)
  initSpiBus(hp, SPI_BUS_1_NUM, SPI_BUS_1_SCK, SPI_BUS_1_MISO, SPI_BUS_1_MOSI);
  
  // Initialize secondary SPI bus if spi_mode == 1
  if (spi_mode == 1) {
    initSpiBus(vp, SPI_BUS_2_NUM, SPI_BUS_2_SCK, SPI_BUS_2_MISO, SPI_BUS_2_MOSI);
  }
  
  // Assign radios to SPI buses based on radio_spi_bus[] array (pre-configured by user/scan)
  // radio_spi_bus[i] = 0 -> primary bus (hp), 1 -> secondary bus (vp)
  for (int i = 0; i < nrf24_count; i++) {
    int bus_idx = radio_spi_bus[i];
    // If the secondary bus could not be created, drive its radios from the
    // primary bus instead of leaving them uninitialized.
    SPIClass *spi = (bus_idx == 0 || vp == nullptr) ? hp : vp;

    if (radios[i] && spi) {
      initRadio(radios[i], spi);
    }
  }
  
  ledSetState(LED_JAM);
}

// Special function to initialize only HSPI - useful for scanning operations
void HSPI_only_init()
{
  hp = new SPIClass(HSPI);
  hp->begin(HSPI_SCK_PIN, HSPI_MISO_PIN, HSPI_MOSI_PIN, -1); // SCK/MISO/MOSI configurabili in config.h
  hp->setFrequency(16000000);
  hp->setBitOrder(MSBFIRST);
  hp->setDataMode(SPI_MODE0);
  yield();
}
void HSPI_deinit()
{
  if ( hp != nullptr )
  {
    hp->end();
    delete hp;
    hp = nullptr;
  }
  if ( vp != nullptr )
  {
    vp->end();
    delete vp;
    vp = nullptr;
  }
  ledIdle();
}
void bluetooth_jam(void *param)
{
  const RadioGroup &grp = *static_cast<const RadioGroup *>(param);
  const int nradios = grp.count;
  vTaskPrioritySet(NULL, 3);
  while ( !stopJam )
  {
    if ( Separate_or_together == 0 )
    {
      if ( bluetooth_jam_method == 0 )
      {
        int total_channels = 21;
        ChannelSplit sp    = splitChannels(total_channels);
        int base           = sp.base;
        int rem            = sp.rem;
        int max_count      = base + (rem > 0 ? 1 : 0);

        for ( int i = 0; i < max_count; i++ )
        {
          if ( stopJam ) break;
          for ( int j = 0; j < nradios; j++ )
          {
            if ( stopJam ) break;
            int gi  = grp.indices[j];
            int cnt = base + (gi < rem ? 1 : 0);
            int off = gi * base + (gi < rem ? gi : rem);
            if ( i < cnt )
            {
              radios[gi]->setChannel(bluetooth_channels[off + i]);
            }
          }
          if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
        }
      }
      if ( bluetooth_jam_method == 1 )
      {
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          int random_channel = random(80);
          radios[grp.indices[j]]->setChannel(random_channel);
        }

        if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
      }
      if ( bluetooth_jam_method == 2 )
      {
        int total_channels = 80;
        ChannelSplit sp    = splitChannels(total_channels);
        int base           = sp.base;
        int rem            = sp.rem;
        int max_count      = base + (rem > 0 ? 1 : 0);

        for ( int i = 0; i < max_count; i++ )
        {
          if ( stopJam ) break;
          for ( int j = 0; j < nradios; j++ )
          {
            if ( stopJam ) break;
            int gi  = grp.indices[j];
            int cnt = base + (gi < rem ? 1 : 0);
            int off = gi * base + (gi < rem ? gi : rem);
            if ( i < cnt )
            {
              radios[gi]->setChannel(off + i);
            }
          }
          if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
        }
      }
    }
    else
    {
      if ( bluetooth_jam_method == 0 )
      {
        for ( int ch = 0; ch < 21; ch++ )
        {
          if ( stopJam ) break;
          for ( int j = 0; j < nradios; j++ )
          {
            if ( stopJam ) break;
            radios[grp.indices[j]]->setChannel(bluetooth_channels[ch]);
          }

          if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
        }
      }
      if ( bluetooth_jam_method == 1 )
      {
        int random_channel = random(80);
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          radios[grp.indices[j]]->setChannel(random_channel);
        }

        if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
      }
      if ( bluetooth_jam_method == 2 )
      {
        for ( int ch = 0; ch < 80; ch++ )
        {
          if ( stopJam ) break;
          for ( int j = 0; j < nradios; j++ )
          {
            if ( stopJam ) break;
            radios[grp.indices[j]]->setChannel(ch);
          }

          if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
        }
      }
    }
  }
  vTaskDelete(NULL);
}
void drone_jam(void *param)
{
  const RadioGroup &grp = *static_cast<const RadioGroup *>(param);
  const int nradios = grp.count;
  vTaskPrioritySet(NULL, 3);
  while ( !stopJam )
  {
    if ( Separate_or_together == 0 )
    {
      if ( drone_jam_method == 0 )
      {
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          int random_channel = random(125);
          radios[grp.indices[j]]->setChannel(random_channel);
        }

        if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
      }
      if ( drone_jam_method == 1 )
      {
        int total_channels = 125;
        ChannelSplit sp    = splitChannels(total_channels);
        int base           = sp.base;
        int rem            = sp.rem;
        int max_count      = base + (rem > 0 ? 1 : 0);

        for ( int i = 0; i < max_count; i++ )
        {
          if ( stopJam ) break;
          for ( int j = 0; j < nradios; j++ )
          {
            if ( stopJam ) break;
            int gi  = grp.indices[j];
            int cnt = base + (gi < rem ? 1 : 0);
            int off = gi * base + (gi < rem ? gi : rem);
            if ( i < cnt )
            {
              radios[gi]->setChannel(off + i);
            }
          }
          if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
        }
      }
    }
    else
    {
      if ( drone_jam_method == 0 )
      {
        int random_channel = random(125);
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          radios[grp.indices[j]]->setChannel(random_channel);
        }

        if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
      }
      if ( drone_jam_method == 1 )
      {
        for ( int ch = 0; ch < 125; ch++ )
        {
          if ( stopJam ) break;
          for ( int j = 0; j < nradios; j++ )
          {
            if ( stopJam ) break;
            radios[grp.indices[j]]->setChannel(ch);
          }

          if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
        }
      }
    }
  }
  vTaskDelete(NULL);
}
void ble_advertising_jam(void *param)
{
  const RadioGroup &grp = *static_cast<const RadioGroup *>(param);
  const int nradios = grp.count;
  vTaskPrioritySet(NULL, 3);
  while ( !stopJam )
  {
    if ( Separate_or_together == 0 )
    {
      int total_channels = 3;
      ChannelSplit sp    = splitChannels(total_channels);
      int base           = sp.base;
      int rem            = sp.rem;
      for ( int j = 0; j < nradios; j++ )
      {
        if ( stopJam ) break;
        int gi    = grp.indices[j];
        int count = base + (gi < rem ? 1 : 0);
        int off   = gi * base + (gi < rem ? gi : rem);
        for ( int i = 0; i < count; i++ )
        {
          if ( stopJam ) break;
          radios[gi]->setChannel(ble_channels[off + i]);
          radios[gi]->writeFast(&jam_text, sizeof(jam_text));
        }
      }
    }
    else
    {
      for ( int ch = 0; ch < 3; ch++ )
      {
        if ( stopJam ) break;
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          radios[grp.indices[j]]->setChannel(ble_channels[ch]);
          radios[grp.indices[j]]->writeFast(&jam_text, sizeof(jam_text));
        }
      }
    }
  }
  vTaskDelete(NULL);
}
void ble_data_jam(void *param)
{
  const RadioGroup &grp = *static_cast<const RadioGroup *>(param);
  const int nradios = grp.count;
  vTaskPrioritySet(NULL, 3);
  while ( !stopJam )
  {
    if ( Separate_or_together == 0 )
    {
      int total_channels = 40;
      ChannelSplit sp    = splitChannels(total_channels);
      int base           = sp.base;
      int rem            = sp.rem;
      int max_count      = base + (rem > 0 ? 1 : 0);

      for ( int i = 0; i < max_count; i++ )
      {
        if ( stopJam ) break;
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          int gi  = grp.indices[j];
          int cnt = base + (gi < rem ? 1 : 0);
          int off = gi * base + (gi < rem ? gi : rem);
          if ( i < cnt )
          {
            radios[gi]->setChannel(2 + (off + i) * 2);
          }
        }
        if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
      }
    }
    else
    {
      for ( int ch = 2; ch <= 80; ch += 2 )
      {
        if ( stopJam ) break;
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          radios[grp.indices[j]]->setChannel(ch);
        }

        if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
      }
    }
  }
  vTaskDelete(NULL);
}
void wifi_jam(void *param)
{
  const RadioGroup &grp = *static_cast<const RadioGroup *>(param);
  const int nradios = grp.count;
  vTaskPrioritySet(NULL, 3);
  while ( !stopJam )
  {
    for ( int channel = 0; channel < 14; channel++ )
    {
      if ( stopJam ) break;
      if ( Separate_or_together == 0 )
      {
        int total_channels = 23;
        ChannelSplit sp    = splitChannels(total_channels);
        int base           = sp.base;
        int rem            = sp.rem;
        int ch_base        = (channel * 5) + 1;
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          int gi    = grp.indices[j];
          int count = base + (gi < rem ? 1 : 0);
          int off   = gi * base + (gi < rem ? gi : rem);
          for ( int i = 0; i < count; i++ )
          {
            if ( stopJam ) break;
            radios[gi]->setChannel(ch_base + off + i);
            radios[gi]->writeFast(&jam_text, sizeof(jam_text));
          }
        }
      }
      else
      {
        for ( int ch = (channel * 5) + 1; ch <= (channel * 5) + 23; ch++ )
        {
          if ( stopJam ) break;
          for ( int j = 0; j < nradios; j++ )
          {
            if ( stopJam ) break;
            radios[grp.indices[j]]->setChannel(ch);
            radios[grp.indices[j]]->writeFast(&jam_text, sizeof(jam_text));
          }
        }
      }
    }
  }
  vTaskDelete(NULL);
}
void wifi_scan_jam(void *param)
{
  const RadioGroup &grp = *static_cast<const RadioGroup *>(param);
  const int nradios = grp.count;
  vTaskPrioritySet(NULL, 3);
  int scanCounter = 0;
  while ( !stopJam )
  {
    if ( scanCounter >= 10000 )
    {
      NumberChannels = scan_wifi_APs(WiFiScanChannels, true);
      scanCounter    = 0;
    }

    for ( int chIndex = 0; chIndex < NumberChannels; chIndex++ )
    {
      if ( stopJam ) break;
      int wifiChannel = WiFiScanChannels[chIndex];

      if ( Separate_or_together == 0 )
      {
        int total_channels = 23;
        ChannelSplit sp    = splitChannels(total_channels);
        int base           = sp.base;
        int rem            = sp.rem;
        int ch_base        = ((wifiChannel - 1) * 5) + 1;

        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          int gi    = grp.indices[j];
          int count = base + (gi < rem ? 1 : 0);
          int off   = gi * base + (gi < rem ? gi : rem);
          for ( int i = 0; i < count; i++ )
          {
            if ( stopJam ) break;
            int ch = ch_base + off + i;
            if ( ch >= 1 && ch <= 125 )
            {
              radios[gi]->setChannel(ch);
              radios[gi]->writeFast(&jam_text, sizeof(jam_text));
            }
          }
        }
      }
      else
      {
        for ( int ch = ((wifiChannel - 1) * 5) + 1; ch <= ((wifiChannel - 1) * 5) + 23; ch++ )
        {
          if ( stopJam ) break;
          for ( int j = 0; j < nradios; j++ )
          {
            if ( stopJam ) break;
            if ( ch >= 1 && ch <= 125 )
            {
              radios[grp.indices[j]]->setChannel(ch);
              radios[grp.indices[j]]->writeFast(&jam_text, sizeof(jam_text));
            }
          }
        }
      }
    }
    scanCounter++;
  }
  vTaskDelete(NULL);
}
void wifi_channel(void *param)
{
  const RadioGroup &grp = *static_cast<const RadioGroup *>(param);
  const int nradios = grp.count;
  vTaskPrioritySet(NULL, 3);
  while ( !stopJam )
  {
    if ( Separate_or_together == 0 )
    {
      int total_channels = 23;
      ChannelSplit sp    = splitChannels(total_channels);
      int base           = sp.base;
      int rem            = sp.rem;
      int ch_base        = (global_ch1 * 5) + 1;
      for ( int j = 0; j < nradios; j++ )
      {
        if ( stopJam ) break;
        int gi    = grp.indices[j];
        int count = base + (gi < rem ? 1 : 0);
        int off   = gi * base + (gi < rem ? gi : rem);
        for ( int i = 0; i < count; i++ )
        {
          if ( stopJam ) break;
          radios[gi]->setChannel(ch_base + off + i);
          radios[gi]->writeFast(&jam_text, sizeof(jam_text));
        }
      }
    }
    else
    {
      for ( int ch = (global_ch1 * 5) + 1; ch <= (global_ch1 * 5) + 23; ch++ )
      {
        if ( stopJam ) break;
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          radios[grp.indices[j]]->setChannel(ch);
          radios[grp.indices[j]]->writeFast(&jam_text, sizeof(jam_text));
        }
      }
    }
  }
  vTaskDelete(NULL);
}
void zigbee_jam(void *param)
{
  const RadioGroup &grp = *static_cast<const RadioGroup *>(param);
  const int nradios = grp.count;
  vTaskPrioritySet(NULL, 3);
  while ( !stopJam )
  {
    for ( int channel = 11; channel < 27; channel++ )
    {
      if ( stopJam ) break;
      if ( Separate_or_together == 0 )
      {
        int total_channels = 3;
        ChannelSplit sp    = splitChannels(total_channels);
        int base           = sp.base;
        int rem            = sp.rem;
        int ch_base        = 4 + 5 * (channel - 11);
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          int gi    = grp.indices[j];
          int count = base + (gi < rem ? 1 : 0);
          int off   = gi * base + (gi < rem ? gi : rem);
          for ( int i = 0; i < count; i++ )
          {
            if ( stopJam ) break;
            radios[gi]->setChannel(ch_base + off + i);
            radios[gi]->writeFast(&jam_text, sizeof(jam_text));
          }
        }
      }
      else
      {
        for ( int ch = 4 + 5 * (channel - 11); ch <= (5 + 5 * (channel - 11)) + 2; ch++ )
        {
          if ( stopJam ) break;
          for ( int j = 0; j < nradios; j++ )
          {
            if ( stopJam ) break;
            radios[grp.indices[j]]->setChannel(ch);
            radios[grp.indices[j]]->writeFast(&jam_text, sizeof(jam_text));
          }
        }
      }
    }
  }
  vTaskDelete(NULL);
}
void misc_jam(void *param)
{
  const RadioGroup &grp = *static_cast<const RadioGroup *>(param);
  const int nradios = grp.count;
  vTaskPrioritySet(NULL, 3);
  while ( !stopJam )
  {
    if ( Separate_or_together == 0 )
    {
      int total_channels = global_ch2 - global_ch1 + 1;
      ChannelSplit sp    = splitChannels(total_channels);
      int base           = sp.base;
      int rem            = sp.rem;
      int max_count      = base + (rem > 0 ? 1 : 0);

      for ( int i = 0; i < max_count; i++ )
      {
        if ( stopJam ) break;
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          int gi  = grp.indices[j];
          int cnt = base + (gi < rem ? 1 : 0);
          int off = gi * base + (gi < rem ? gi : rem);
          if ( i < cnt )
          {
            radios[gi]->setChannel(global_ch1 + off + i);
            if ( misc_jam_method == 1 )
            {
              radios[gi]->writeFast(&jam_text, sizeof(jam_text));
            }
          }
        }
        if ( misc_jam_method == 0 )
        {
          if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
        }
      }
    }
    else
    {
      for ( int ch = global_ch1; ch <= global_ch2; ch++ )
      {
        if ( stopJam ) break;
        for ( int j = 0; j < nradios; j++ )
        {
          if ( stopJam ) break;
          radios[grp.indices[j]]->setChannel(ch);
          if ( misc_jam_method == 1 )
          {
            radios[grp.indices[j]]->writeFast(&jam_text, sizeof(jam_text));
          }
        }

        if ( misc_jam_method == 0 )
          if ( jam_delay > 0 ) delayMicroseconds(jam_delay);
      }
    }
  }
  vTaskDelete(NULL);
}

bool jamHandler(void (*action)(void *), String htmlResponse, const unsigned char *bitmap, bool CW, bool mode, bool isMisc, bool scan, int ch1, int ch2)
{
  (void)htmlResponse;

  if ( jamRunning )
    return false; // a jam session is already active

  global_ch1              = ch1;
  global_ch2              = ch2;
  stopJam                 = false;
  stopRequested           = false;
  TaskHandle_t TaskHandle = NULL;
  TaskHandle_t TaskHandleVspi = NULL;
  bool parallel = false;

  if ( !isMisc )
  {
    display.clearDisplay();
    display.drawBitmap(0, 0, bitmap, SCREEN_WIDTH, SCREEN_HEIGHT, WHITE);
    display.display();
  }

  server.sendHeader("Content-Encoding", "gzip");
  server.send_P(200, "text/html", (const char *)html_jam, html_jam_len);

  if ( scan )
  {
    delay(500);
    if ( access_point == 0 )
      WiFi.softAPdisconnect();
    WiFi.mode(WIFI_STA);
    delay(100);
    NumberChannels = scan_wifi_APs(WiFiScanChannels, true);
  }

  if ( nrf24_count <= 0 )
  {
    // No radios detected: nothing to jam, avoid divide-by-zero in partition math
    Serial.println("[JAM] No radio detected, cannot start jamming");
    updateDisplay(menu_number);
    return true;
  }

  InitRadios();
  HSPI_init();
  if ( !hp )
  {
    Serial.println("[JAM] SPI bus init failed, cannot start jamming");
    DeinitRadios(false);
    updateDisplay(menu_number);
    return true;
  }
  if ( isMisc )
  {
    if ( misc_jam_method != 1 )
    {
      for ( int j = 0; j < nrf24_count; j++ )
      {
        radios[j]->startConstCarrier(static_cast<rf24_pa_dbm_e>(nrf_pa_level), 45);
      }
    }
  }
  else
  {
    if ( CW )
    {
      for ( int j = 0; j < nrf24_count; j++ )
      {
        radios[j]->startConstCarrier(static_cast<rf24_pa_dbm_e>(nrf_pa_level), 45);
      }
    }
  }

  // Build the radio groups used by the jam tasks.
  // - parallelism_mode == 0 -> single task on core 0 with all radios (HSPI/sequential behavior)
  // - parallelism_mode == 1 && spi_mode == 1 -> one task per SPI bus, pinned to one core each.
  //   wifi_scan_jam is excluded from dual-task mode: both tasks would trigger
  //   concurrent WiFi scans (not supported), so it runs as a single task.
  RadioGroup grpAll{}, grpHspi{}, grpVspi{};
  grpAll.count = nrf24_count;
  for ( int i = 0; i < nrf24_count; i++ )
  {
    grpAll.indices[i] = i;
    if ( radio_spi_bus[i] == 0 )
      grpHspi.indices[grpHspi.count++] = i;
    else
      grpVspi.indices[grpVspi.count++] = i;
  }

  parallel = (parallelism_mode == 1 && spi_mode == 1 && grpHspi.count > 0 && grpVspi.count > 0 && action != (void (*)(void *))wifi_scan_jam);

  if ( parallel )
  {
    xTaskCreatePinnedToCore(reinterpret_cast<TaskFunction_t>(action), "JamHSPI", 8192, &grpHspi, 3, &TaskHandle, 0);
    xTaskCreatePinnedToCore(reinterpret_cast<TaskFunction_t>(action), "JamVSPI", 8192, &grpVspi, 3, &TaskHandleVspi, 1);
  }
  else
  {
    xTaskCreatePinnedToCore(reinterpret_cast<TaskFunction_t>(action), "Jammer", 4096, &grpAll, 3, &TaskHandle, 0);
  }

  btnNext.tick();
  btnOK.tick();
  btnPrevious.tick();
  bool SerialStop = true;
  bool exit       = false;
  jamRunning      = true;

  while ( !exit && SerialStop )
  {
    randomSeed(esp_random() + millis());
    btnNext.tick();
    btnOK.tick();
    btnPrevious.tick();
    SerialStop = SerialCommands();
    if ( stopRequested )
    {
      stopRequested = false;
      SerialStop    = false;
    }

    if ( btnOK.isSingle() )
    {
      exit = true;
      break;
    }

    if ( (btnNext.isSingle() || btnPrevious.isSingle() || btnOK.isDouble()) && mode )
      break;
    delay(1);
  }

  stopJam = true;
  if ( TaskHandle != NULL )
    while ( eTaskGetState(TaskHandle) != eDeleted )
      delay(1);
  if ( TaskHandleVspi != NULL )
    while ( eTaskGetState(TaskHandleVspi) != eDeleted )
      delay(1);

  TaskHandle     = NULL;
  TaskHandleVspi = NULL;
  jamRunning     = false;

  if ( isMisc )
  {
    if ( misc_jam_method != 1 )
      DeinitRadios(true);
    else
      DeinitRadios(false);
  }
  else
  {
    if ( CW )
      DeinitRadios(true);
    else
      DeinitRadios(false);
  }

  HSPI_deinit();
  btnNext.tick();
  btnOK.tick();
  btnPrevious.tick();
  updateDisplay(menu_number);

  return exit;
}