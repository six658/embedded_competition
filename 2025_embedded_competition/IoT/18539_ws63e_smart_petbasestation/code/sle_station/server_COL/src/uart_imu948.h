#ifndef __UART_IMU948_H_
#define __UART_IMU948_H_

#include "uart.h"
#include "pinctrl.h"
#include "soc_osal.h"
#include "app_init.h"
#include "watchdog.h"

typedef signed short    int16_t;

#define UART_BAUDRATE          115200
#define UART_DATA_BITS         UART_DATA_BIT_8
#define UART_STOP_BITS         UART_STOP_BIT_1
#define UART_PARITY_BIT        UART_PARITY_NONE
#define UART_TRANSFER_SIZE     1      // 设置接收角速度数据的大小，确保足够大，防止溢出
#define UART_TASK_DURATION_MS  500

#define CONFIG_UART1_TXD_PIN   GPIO_15
#define CONFIG_UART1_RXD_PIN   GPIO_16
#define CONFIG_UART1_PIN_MODE  1
#define CONFIG_UART1_BUS_ID    UART_BUS_1

#define UART_TASK_STACK_SIZE   8192*2  // 增加任务堆栈大小，防止堆栈溢出
uint8_t isNewData = 0; // 1=更新了新的数据到全局变量里了
#define UART_TASK_PRIO 17
// 传输时转换比例--------------
#define scaleAccel       0.00478515625f     // 加速度 [-16g~+16g]    9.8*16/32768
#define scaleQuat        0.000030517578125f // 四元数 [-1~+1]         1/32768
#define scaleAngle       0.0054931640625f   // 角度   [-180~+180]     180/32768
#define scaleAngleSpeed  0.06103515625f     // 角速度 [-2000~+2000]    2000/32768
#define scaleMag         0.15106201171875f  // 磁场 [-4950~+4950]   4950/32768
#define scaleTemperature 0.01f              // 温度
#define scaleAirPressure 0.0002384185791f   // 气压 [-2000~+2000]    2000/8388608
#define scaleHeight      0.0010728836f      // 高度 [-9000~+9000]    9000/8388608

#define CmdPacket_Begin       0x49   // 起始码
#define CmdPacket_End         0x4D   // 结束码
#define CmdPacketMaxDatSizeRx 73  // 模块发来的   数据包的数据体最大长度
#define CmdPacketMaxDatSizeTx 31  // 发送给模块的 数据包的数据体最大长度

static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = {0};  // 接收imu数据的buffer

uint8_t imu948_parser(uint8_t * g_rx_buf,uint8_t dlen );
uint8_t cmd_getpkt(uint8_t byte);

float IMU_statistics[6];

#endif