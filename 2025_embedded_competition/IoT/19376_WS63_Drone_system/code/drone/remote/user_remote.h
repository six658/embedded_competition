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
#include "sle_uart_client.h"

// 传感器数据结构

typedef struct {
    float gx, gy, gz;   // 陀螺仪数据
    float height;        // 高度
    float distance;      // 移动距离
} DroneData;

extern int mode_user;

extern int drone_num[3];
extern DroneData drones[3];
extern uint8_t wx_control;

void sle_uart_entry(void);
void *joystick_task(const char *arg);
void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error);
void network_wifi_mqtt_example(void);


#endif
