#ifndef NET_PARAMS_H
#define NET_PARAMS_H

#ifndef PARAM_HOTSPOT_SSID
#define PARAM_HOTSPOT_SSID "hispark"   // your AP SSID
#endif

#ifndef PARAM_HOTSPOT_PSK
#define PARAM_HOTSPOT_PSK  "12345678"  // your AP PSK
#endif

#ifndef PARAM_HOTSPOT_TYPE
#define PARAM_HOTSPOT_TYPE WIFI_SEC_TYPE_PSK // defined in wifi_device_config.h
#endif

#ifndef PARAM_SERVER_ADDR1
#define PARAM_SERVER_ADDR1 "192.168.137.137" // server_1 IP address
#endif

#ifndef PARAM_SERVER_PORT1
#define PARAM_SERVER_PORT1 5678              // server_1 port
#endif

#ifndef PARAM_SERVER_ADDR2
#define PARAM_SERVER_ADDR2 "192.168.137.137" // server_2 IP address
#endif

#ifndef PARAM_SERVER_PORT2
#define PARAM_SERVER_PORT2 5678              // server_2 port
#endif

#endif  // NET_PARAMS_H