#ifndef JAM_H
#define JAM_H

#include "attack.h"
#include "config.h"
#include "scan.h"
#include "serial.h"

// Describes which radios a jam task is allowed to drive.
// In "sequential" mode (parallelism_mode == 0, or spi_mode == 0) the single
// task gets a group containing ALL radios.
// In "parallel" mode (parallelism_mode == 1 && spi_mode == 1) two groups are
// built: one for the HSPI bus radios (task pinned to core 0) and one for the
// VSPI bus radios (task pinned to core 1), enabling real dual-bus jamming.
struct RadioGroup
{
  int indices[30]; // indices into the global radios[]/ce_pins[]/csn_pins[] arrays
  int count;
};

void InitRadios();
void DeinitRadios(bool stopConstCarrier);
void HSPI_init();
void HSPI_only_init();  // Add the missing declaration for scanning use
void HSPI_deinit();

// All jam functions take a RadioGroup* (passed by jamHandler through the task parameter).
void bluetooth_jam(void *param);
void drone_jam(void *param);
void ble_advertising_jam(void *param);
void ble_data_jam(void *param);
void wifi_jam(void *param);
void wifi_scan_jam(void *param);
void wifi_channel(void *param);
void zigbee_jam(void *param);
void misc_jam(void *param);
bool jamHandler(void (*action)(void *), String htmlResponse = "", const unsigned char *bitmap = nullptr, bool CW = false, bool mode = false, bool isMisc = false, bool scan = false, int ch1 = 0, int ch2 = 0);

void updateDisplay(int menuNum);

#endif
