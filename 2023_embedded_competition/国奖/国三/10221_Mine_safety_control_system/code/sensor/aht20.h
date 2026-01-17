

#ifndef AHT20_H
#define AHT20_H

#include <stdint.h>

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_i2c.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "iot_errno.h"
#include "hi_io.h"

#include "hi_i2c.h"
#include "hi_errno.h"

#include "hi_adc.h"

#define MS_PER_S 1000

#define BEEP_TIMES    3
#define BEEP_DURATION 100
#define BEEP_PWM_DUTY 50
#define BEEP_PWM_FREQ 4000
#define BEEP_PIN_NAME 9
#define BEEP_PIN_FUNCTION 5
#define WIFI_IOT_PWM_PORT_PWM0 0

#define GAS_SENSOR_CHAN_NAME 5

#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX  0

#define ADC_RESOLUTION 2048
#define STACK_SIZE     4096
#define DELAY_500MS    500000
#define IDX_0          0
#define IDX_1          1
#define IDX_2          2
#define IDX_3          3
#define IDX_4          4
#define IDX_5          5
#define IDX_6          6
#define VOLTAGE_5V     (5.0)
#define EPS            (1e-7)


#define WIFI_IOT_PWM_PORT_PWM1 1
#define WIFI_IOT_PWM1_GPIO 8
#define WIFI_IOT_IO_FUNC_GPIO_8_PWM1_OUT 5
#define PWM_DUTY 50
#define PWM_FREQ 4000

#define WIFI_IOT_IO_FUNC_GPIO_7_GPIO 0
#define WIFI_IOT_UART_IDX_1 1
#define WIFI_IOT_GPIO_IDX_7 7


#define  CAL_PPM             20             //校准环境中PPM值
#define  RL                  1              //RL阻值
#define MAX_CONVERTED_VALUE   4095    /* Max converted value */
#define VREF                  3300
#define SMOG_READ_TIMES	10	
static float m_r0_mq2;                          //元件在干净空气中的阻值
#define  DEFUALT_MQ_DATA     100            //烟感数据默认值

#define AHT20_I2C_IDX HI_I2C_IDX_0
#define SHT30_READ_ADDR                 ((0x44<<1)|0x1)
#define SHT30_WRITE_ADDR                ((0x44<<1)|0x00)
#define ADS1115_READ_ADDR                    ((0x48<<1)|0x01)
#define ADS1115_WRITE_ADDR                    ((0x48<<1)|0x00)
#define TM_WRITE_ADDRESS                      ((0x5a<<1)|0x00)
#define E53_SC1_LIGHT_GPIO 7
#define E53_SC1_I2C1_SDA_GPIO 0
#define E53_SC1_I2C1_SCL_GPIO 1
#define WIFI_IOT_IO_FUNC_GPIO_0_I2C1_SDA 6
#define WIFI_IOT_IO_FUNC_GPIO_1_I2C1_SCL 6
#define WIFI_IOT_IO_FUNC_GPIO_7_GPIO 0

#define WIFI_IOT_I2C_IDX_1 1
#define WIFI_IOT_I2C_BAUDRATE 400000

#define TA_LEVEL 25
#define TM_I2C0                                         0
#define TM_I2C_ADDRESS                                  0x5a

typedef struct{
    int tm_year;
    int tm_mon;
    int tm_mday;
    int tm_hour;
    int tm_min;
    int tm_sec;
}my_time;

typedef struct {
    float    Longitude;         // 经度
    float    Latitude;          // 纬度
    float    hum;  // 湿度
    float    tmp;  //温度
    float    hu_tmp;  //人体温度
    float    mq2;
    float    mq4;
    float    mq7;
    int    spo2;
    int      sos;
    int      dishat;
    int      hear_rate;
    int X;
    int Y;
    int AnchorA;
    int AnchorB;
    int AnchorC;
    int AnchorD;
    char time[20];
    int status;
    int sos_flag;
    int leave_area;
    my_time m_t;
} E53ST1Data;

typedef enum {
    OFF = 0,
    ON
} E53ST1Status;

uint32_t AHT20_Calibrate(void);

uint32_t AHT20_StartMeasure(void);

uint32_t AHT20_GetMeasureResult(float* temp, float* humi);

float ConvertToVoltage(unsigned short data);

void get_mq2_aht20(E53ST1Data* get_data);

void BeepStatusSet(E53ST1Status status);

void judge_danger(E53ST1Data* Data);

void mq2_ppm_calibration(void);

float get_mq2_ppm(void);

float sht30_calc_RH(uint16_t u16sRH);
float sht30_calc_temperature(uint16_t u16sT);
uint16_t Read_ADS1115(uint16_t config);
void WriteConfigurationWord(uint16_t config);
uint16_t ReadConversionRegs(void);
void PointRegister(void);
uint8_t sht30_check_crc(uint8_t *data, uint8_t nbrOfBytes, uint8_t checksum);
void e53_ia_read_data(E53ST1Data *pData);
void init_sht30();
unsigned int e53_tm_read_data(float *temperature);
void smbus_read_memory(unsigned char *cmd, unsigned int *temp);
float calculate_temperature(float ta, float to);

#endif  // AHT20_H