#ifndef WIFI_CONNECT_H
#define WIFI_CONNECT_H

#include "wifi_hotspot.h"
#include "wifi_hotspot_config.h"


#define CONFIG_WIFI_SSID "LAPTOP-E623GSG6 7713"      
#define CONFIG_WIFI_PWD "447hZ696"                   


errcode_t wifi_connect(void);


bool wifi_is_connected(void);

#endif  