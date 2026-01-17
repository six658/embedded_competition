#ifndef __WIFI_H
#define __WIFI_H

#include "wifi_device.h"

int ConnectToHotspot(WifiDeviceConfig* apConfig);
void DisconnectWithHotspot(int netId);
void WifiConnect(void);

#endif