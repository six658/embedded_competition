#ifndef WEATHER_H
#define WEATHER_H
#include "wifi_device.h"
extern int g_connected;
typedef struct{
    char weather_state[30];
    char weather_code[5];
    char temperature[5];
    int temperature_num;
}OutdoorEnvironmentNow;
typedef struct{
    char weather_state[30];
    char weather_code[5];
    char temperature_low[5];
    char temperature_high[5];
    int temperature_low_num;
    int temperature_high_num;
}OutdoorEnvironmentForecast;
extern OutdoorEnvironmentNow env;
extern OutdoorEnvironmentForecast forecast;
void PrintLinkedInfo(WifiLinkedInfo* info);
void OnWifiConnectionChanged(int state, WifiLinkedInfo* info);
void OnWifiScanStateChanged(int state, int size);
void ParseNowWeather(const char* json_str);
void ParseDailyWeather(const char* json_str,int i);
void FetchAPI(const char* endpoint,void (*parser)(const char*, ...),...);
#endif