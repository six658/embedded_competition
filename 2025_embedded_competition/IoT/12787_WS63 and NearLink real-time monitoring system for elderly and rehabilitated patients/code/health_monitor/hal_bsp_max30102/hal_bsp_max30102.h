

#ifndef HAL_BSP_MAX30102_H
#define HAL_BSP_MAX30102_H

#include "cmsis_os2.h"
#include <stdint.h>
#include <stdbool.h>


#define MAX30102_I2C_ADDR 0x57    
#define MAX30102_I2C_IDX 1        
#define MAX30102_I2C_SPEED 400000 
#define I2C_MASTER_ADDR 0x0


#define I2C_SCL_MASTER_PIN 16
#define I2C_SDA_MASTER_PIN 15
#define CONFIG_PIN_MODE 2


#define SIGNAL_MIN_THRESHOLD 500 


#define MAX30102_REG_INTR_STATUS_1 0x00
#define MAX30102_REG_INTR_STATUS_2 0x01
#define MAX30102_REG_INTR_ENABLE_1 0x02
#define MAX30102_REG_INTR_ENABLE_2 0x03
#define MAX30102_REG_FIFO_WR_PTR 0x04
#define MAX30102_REG_FIFO_OVF_COUNTER 0x05
#define MAX30102_REG_FIFO_RD_PTR 0x06
#define MAX30102_REG_FIFO_DATA 0x07
#define MAX30102_REG_FIFO_CONFIG 0x08
#define MAX30102_REG_MODE_CONFIG 0x09
#define MAX30102_REG_SPO2_CONFIG 0x0A
#define MAX30102_REG_LED1_PA 0x0C
#define MAX30102_REG_LED2_PA 0x0D
#define MAX30102_REG_MULTI_LED_CTRL1 0x11
#define MAX30102_REG_MULTI_LED_CTRL2 0x12
#define MAX30102_REG_TEMP_INTR 0x1F
#define MAX30102_REG_TEMP_FRAC 0x20
#define MAX30102_REG_TEMP_CONFIG 0x21
#define MAX30102_REG_REVISION_ID 0xFE
#define MAX30102_REG_PART_ID 0xFF


typedef void (*max30102_callback_t)(uint8_t spo2_value);


typedef struct {
    bool is_valid;          
    uint8_t spo2_value;     
} max30102_spo2_data_t;


uint32_t MAX30102_Init(max30102_callback_t callback);


uint32_t MAX30102_ReadRawData(uint32_t *red_data, uint32_t *ir_data);


uint32_t MAX30102_CalculateSPO2(uint32_t red_data, uint32_t ir_data, max30102_spo2_data_t *spo2_data);


uint32_t MAX30102_ResetFIFO(void);


uint8_t MAX30102_GetSPO2Value(void);

#endif  