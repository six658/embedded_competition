#ifndef chuangan_H
#define chuangan_H
#include "pinctrl.h"
#include "adc.h"
#include "gpio.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "tcxo.h"
#include "adc.h"
#include "adc_porting.h"
#include "ssd1306.h"
#include "i2c.h"
#include "soc_osal.h"
#include "aht20.h"
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2

#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SLAVE1_ADDR 0x38
#define I2C_SET_BANDRATE 400000
#define I2C_TASK_STACK_SIZE 0x1000
#define I2C_TASK_PRIO 17

uint16_t turang(void);
uint16_t yushui(void);
uint16_t MQ2_co2(void);
uint16_t yangguang(void);
void OLED_chuanganqi(void);
void chuanganq_driver(uint16_t turang_data,uint16_t yushui_data,uint16_t mq2_data,uint16_t yangguang_data,uint32_t wendudata,uint32_t shidudata);
#endif

