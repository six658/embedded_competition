/**
 ****************************************************************************************************
 * @file        atk_mw510.h
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2022-06-21
 * @brief       ATK-MW510模块驱动代码
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 Mini Pro H750开发板
 * 在线视频:www.yuanzige.com
 * 技术论坛:www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#ifndef __ATK_MW510_H
#define __ATK_MW510_H

#include "./SYSTEM/sys/sys.h"
#include "./BSP/ATK_MW510/atk_mw510_uart.h"

/* ATK-MW510模块最大电话号码长度定义 */
#define ATK_MW510_MAX_NUMBER_LEN    30

/* ATK-MW510模块使能状态枚举 */
typedef enum
{
    ATK_MW510_ENABLE = 0x00,            /* 使能 */
    ATK_MW510_DISABLE,                  /* 禁止 */
} atk_mw510_enable_t;

/* ATK-MW510模块音量等级枚举 */
typedef enum
{
    ATK_MW510_VOL_LEVEL0 = 0x00,        /* 音量0（最小） */
    ATK_MW510_VOL_LEVEL1,               /* 音量1 */
    ATK_MW510_VOL_LEVEL2,               /* 音量2 */
    ATK_MW510_VOL_LEVEL3,               /* 音量3 */
    ATK_MW510_VOL_LEVEL4,               /* 音量4 */
    ATK_MW510_VOL_LEVEL5,               /* 音量5 */
    ATK_MW510_VOL_LEVEL6,               /* 音量6 */
    ATK_MW510_VOL_LEVEL7,               /* 音量7（最大） */
} atk_mw510_volume_t;

/* ATK-MW510模块短信类型枚举 */
typedef enum
{
    ATK_MW510_MSG_TYPE_ASCII = 0x00,    /* Ascii */
    ATK_MW510_MSG_TYPE_UNICODE,         /* Unicode */
} atk_mw510_msg_type_t;

/* ATK-MW510模块Socket标识号枚举 */
typedef enum
{
    ATK_MW510_SOCKET_1 = 0x00,          /* Socket 1 */
    ATK_MW510_SOCKET_2,                 /* Socket 2 */
    ATK_MW510_SOCKET_3,                 /* Socket 3 */
    ATK_MW510_SOCKET_4,                 /* Socket 4 */
    ATK_MW510_SOCKET_5,                 /* Socket 5 */
} atk_mw510_socket_t;

/* ATK-MW510模块Socket连接协议枚举 */
typedef enum
{
    ATK_MW510_SOCKET_TYPE_TCP = 0x00,   /* TCP */
    ATK_MW510_SOCKET_TYPE_UDP,          /* UDP */
} atk_mw510_socket_type_t;

/* 错误代码 */
#define ATK_MW510_EOK       0   /* 没有错误 */
#define ATK_MW510_ERROR     1   /* 通用错误 */
#define ATK_MW510_ETIMEOUT  2   /* 超时错误 */
#define ATK_MW510_EINVAL    3   /* 参数错误 */

/* 操作函数 */
uint8_t atk_mw510_init(uint32_t baudrate, uint32_t timeout);                                                                                            /* ATK-MW510模块初始化 */
uint8_t atk_mw510_send_at_cmd(char *cmd, char *ack, uint32_t timeout);                                                                                  /* ATK-MW510模块发送AT指令 */

uint8_t atk_mw510_at_test(uint32_t timeout);                                                                                                            /* ATK-MW510模块AT指令测试 */
uint8_t atk_mw510_echo_config(atk_mw510_enable_t enable);                                                                                               /* ATK-MW510模块设置回显模式 */

uint8_t atk_mw510_check_sim_ready(void);                                                                                                                /* ATK-MW510模块检查SIM卡是否就绪 */
uint8_t atk_mw510_check_sim_register(void);                                                                                                             /* ATK-MW510模块检查SIM卡是否注册网络 */

uint8_t atk_mw510_output_volume_config(atk_mw510_volume_t volume);                                                                                      /* ATK-MW510输出音量配置 */
uint8_t atk_mw510_input_volume_config(atk_mw510_volume_t volume);                                                                                       /* ATK-MW510输入音量配置 */
uint8_t atk_mw510_output_volume_mute_config(atk_mw510_enable_t enable);                                                                                 /* ATK-MW510输出静音配置 */
uint8_t atk_mw510_input_volume_mute_config(atk_mw510_enable_t enable);                                                                                  /* ATK-MW510输入静音配置 */

uint8_t atk_mw510_call_up(char *number);                                                                                                                /* ATK-MW510模块拨打电话 */
uint8_t atk_mw510_hang_up(void);                                                                                                                        /* ATK-MW510模块挂断电话 */

uint8_t atk_mw510_call_show_config(atk_mw510_enable_t enable);                                                                                          /* ATK-MW510模块来电显示设置 */
uint8_t atk_mw510_wait_call(char *number, uint32_t timeout);                                                                                            /* ATK-MW510模块等待来电 */
uint8_t atk_mw510_answer(void);                                                                                                                         /* ATK-MW510模块接听来电 */

uint8_t atk_mw510_send_msg(atk_mw510_msg_type_t type, char *number, char *msg);                                                                         /* ATK-MW510模块发送短信 */
uint8_t atk_mw510_enable_new_msg_instruct(void);                                                                                                        /* ATK-MW510模块开启新短信指示 */
uint8_t atk_mw510_wait_msg(uint16_t *index, uint32_t timeout);                                                                                          /* ATK-MW510模块等待新短信 */
uint8_t atk_mw510_get_msg(uint16_t index, char *number, char *msg, uint16_t msg_size);                                                                  /* ATK-MW510模块获取短信 */

uint8_t atk_mw510_ip_call_config(atk_mw510_enable_t enable, char *ip);                                                                                  /* ATK-MW510模块IP CALL使能配置 */
uint8_t atk_mw510_socket_open(atk_mw510_socket_t socket, atk_mw510_socket_type_t type, char *remote_ip, uint16_t remote_port);                          /* ATK-MW510模块连接Socket连接 */
uint8_t atk_mw510_socket_close(atk_mw510_socket_t socket);                                                                                              /* ATK-MW510模块关闭Socket连接 */
uint8_t atk_mw510_socket_send_msg(atk_mw510_socket_t socket, uint8_t *msg, uint16_t len);                                                               /* ATK-MW510模块Socket发送数据 */
uint8_t atk_mw510_socket_wait_msg(atk_mw510_socket_t *socket, char *ip, uint16_t *port, uint16_t *len, uint8_t *msg, uint16_t size, uint32_t timeout);  /* ATK-MW510模块Socket等待接收数据 */

#endif
