/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023. All rights reserved.
 * Description: BLE RGB Display module for WeChat Mini Program.
 */

#ifndef BLE_RGB_DISPLAY_H
#define BLE_RGB_DISPLAY_H

#include <stdint.h>
#include <stdbool.h>
#include "errcode.h"

/* RGB颜色显示服务 UUID (匹配微信小程序) */
#define BLE_RGB_DISPLAY_SERVICE_UUID              0xFFE0
/* RGB数据特征 UUID (匹配微信小程序) */
#define BLE_RGB_DATA_CHARACTERISTIC_UUID          0xFFE1

/* RGB数据包结构 */
typedef struct {
    uint8_t r;          // 红色分量 (0-255)
    uint8_t g;          // 绿色分量 (0-255)
    uint8_t b;          // 蓝色分量 (0-255)
    uint8_t reserved;   // 保留字段
} rgb_data_packet_t;

/* 全局变量声明 */
extern uint32_t g_rgb_receive_count;

/* 函数声明 */

/**
 * @brief 初始化BLE RGB显示模块
 * @return ERRCODE_SUCC 成功，其他值表示失败
 */
errcode_t ble_rgb_display_init(void);

/**
 * @brief 启动BLE广播
 * @return ERRCODE_SUCC 成功，其他值表示失败
 */
errcode_t ble_rgb_display_start_adv(void);

/**
 * @brief 停止BLE广播
 * @return ERRCODE_SUCC 成功，其他值表示失败
 */
errcode_t ble_rgb_display_stop_adv(void);

/**
 * @brief 获取当前连接状态
 * @return true 已连接，false 未连接
 */
bool ble_rgb_display_is_connected(void);

/**
 * @brief 获取最后接收的RGB数据
 * @param rgb_data 输出的RGB数据
 * @return true 有新数据，false 无新数据
 */
bool ble_rgb_display_get_last_rgb(rgb_data_packet_t *rgb_data);

#endif /* BLE_RGB_DISPLAY_H */ 