#ifndef SCAN_H
#define SCAN_H

#include "config.h"

bool startAccessPoint();
int scan_wifi_APs(int *channels, bool mode);
int scan_BLE();

#endif