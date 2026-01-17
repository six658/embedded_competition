#ifndef WIFI_CONNECT_H
#define WIFI_CONNECT_H

#ifdef __cplusplus
extern "C" {
#endif

// WiFi连接函数声明
int wifi_connect(const char *ssid, const char *psk);

#ifdef __cplusplus
}
#endif

#endif // WIFI_CONNECT_H 