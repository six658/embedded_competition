#ifndef _UART_CONTROL_H
#define _UART_CONTROL_H
#include "cmsis_os2.h"

void GPSTask(void);
void SaveGPSTask(void);
extern float latitude;
extern float longitude;
extern float safelat;
extern float safelon;
extern volatile int flag;
extern osMutexId_t mutex;
#endif