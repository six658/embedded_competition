#ifndef _UART_CONTROL_H
#define _UART_CONTROL_H

void GPSTask(void);
void SaveGPSTask(void);
void moveDecimalPoint(float *number, int decimalPlaces);
extern float latitude;
extern float longitude;
extern float safelat;
extern float safelon;
extern volatile int flag;
extern osMutexId_t mutex;
#endif