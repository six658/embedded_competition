/**
 * 2025/5/3
 *  FMWei
 * 此文件为自建user头文件，使用到的函数均放置在此
 */
#ifndef USER_DRONE_H
#define USER_DRONE_H

#include "pinctrl.h"
#include "soc_osal.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "sle_uart_server.h"

// 传感器数据结构

typedef struct {
    short raw[3];
    float filtered[3];
} SensorData;

extern SensorData gyro,accel;
extern float accel_g[3];
extern uint16_t remote_data[4];
extern uint8_t start;
extern SensorData gyro, accel;
extern int mode_user;
extern uint8_t wx_control;

void *botton_task(const char *arg);
void *data_task(const char *arg);
void *optical_flow_task(const char *arg);
void *mpu6050_task(const char *arg);
void *pwm_task(const char *arg);
void *control_task(const char *arg);

void gl9306_data(void);
void mpu6050_data(void);
void sle_uart_entry(void);
void  pwm_start(void);
void  pwm_stop(void);
void app_i2c_init_pin(void) ;
void spl06_demo_task(void) ;
void app_i2c_init_pin(void);
void sle_server_send_data(const void *buffer, uint16_t length, bool error);

extern float pitch;
extern float roll;

errcode_t  DUTY_update(int8_t channel_update,int8_t duty);

#endif
