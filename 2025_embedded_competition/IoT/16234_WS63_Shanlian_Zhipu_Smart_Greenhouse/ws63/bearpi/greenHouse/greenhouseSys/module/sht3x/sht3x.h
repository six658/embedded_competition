#ifndef SHT3X_H
#define SHT3X_H

#include <stdint.h>

void sht30_init(void);
void sht30_start(void);
void sht30_stop(void);
uint8_t sht30_send_byte(uint8_t byte);
uint8_t sht30_read_byte(uint8_t ack);
uint8_t crc8(const uint8_t *data, uint8_t len);
void sht30_start_measurement(void);
void sht30_Port_Init(void);
int sht30_read_data(float *temperature, float *humidity);


#endif // SHT3X_H