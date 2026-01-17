#ifndef WIFI_CONNECT_H
#define WIFI_CONNECT_H

#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"


#define CONFIG_WIFI_SSID "DESKTOP-HCGGTR9 3246"      
#define CONFIG_WIFI_PWD "7g0}197D"                   


errcode_t wifi_connect(void);


bool wifi_is_connected(void);

#endif  