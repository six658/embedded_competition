#ifndef __STA_MODE_H__
#define __STA_MODE_H__
#include "cmsis_os2.h"

#define IOT_PWM_PORT_PWM0 0
#define PWM_DUTY_50 (50)
#define PWM_FREQ_4K (4000)
#define BUZZER_WORK_TIME 5

void start_sta_connect(char *ssid, int ssid_len, char *passwd, int passwd_len);
float customPow(float base, float exponent);
float convertRSSIToDistance(int rssi);
void reconnectWiFi();

extern osMutexId_t mutex1;
extern volatile int startudp;
extern float Rssidistance;
#endif