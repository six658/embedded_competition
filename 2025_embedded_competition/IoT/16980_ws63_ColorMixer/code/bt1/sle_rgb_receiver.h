/**
 * @file sle_rgb_receiver.h
 * @brief SLE RGB数据接收器模块 - 集成到bt1模块中
 * @version 1.0
 * @author AI Assistant
 * @date 2024
 */

#ifndef SLE_RGB_RECEIVER_H
#define SLE_RGB_RECEIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "errcode.h"
#include "sle_common.h"

/* SLE服务和特征UUID定义 - 必须与服务器端完全一致 */
#define SLE_UUID_SERVER_SERVICE      0xABCD  // RGB服务的主UUID
#define SLE_UUID_SERVER_NTF_REPORT   0x1122  // 用于发送通知的特征UUID

/* RGB数据包结构体 - 与SLE服务器端完全一致 */
typedef struct {
    uint8_t red;           // 红色分量 (0-255)
    uint8_t green;         // 绿色分量 (0-255)  
    uint8_t blue;          // 蓝色分量 (0-255)
    uint8_t reserved;      // 1字节填充，用于4字节对齐
    uint32_t timestamp;    // 时间戳
    uint16_t brightness;   // 亮度 (R+G+B)
} __attribute__((packed)) sle_rgb_data_packet_t;

/* SLE RGB接收器状态枚举 */
typedef enum {
    SLE_RGB_STATE_IDLE = 0,      // 空闲状态
    SLE_RGB_STATE_SCANNING,      // 扫描状态
    SLE_RGB_STATE_CONNECTING,    // 连接状态
    SLE_RGB_STATE_CONNECTED,     // 已连接状态
    SLE_RGB_STATE_RECEIVING      // 接收数据状态
} sle_rgb_receiver_state_t;

/* SLE RGB数据统计结构体 */
typedef struct {
    uint32_t total_packets;      // 总接收包数
    uint32_t valid_packets;      // 有效包数
    uint32_t error_packets;      // 错误包数
    uint32_t last_timestamp;     // 最后一次时间戳
    int8_t average_rssi;         // 平均信号强度
    uint32_t connection_time;    // 连接时间(秒)
} sle_rgb_statistics_t;

/**
 * @brief 初始化SLE RGB接收器
 * @retval ERRCODE_SUCC 初始化成功
 * @retval 其他 初始化失败
 */
errcode_t sle_rgb_receiver_init(void);

/**
 * @brief 反初始化SLE RGB接收器
 * @retval ERRCODE_SUCC 反初始化成功
 */
errcode_t sle_rgb_receiver_deinit(void);

/**
 * @brief 启动SLE RGB接收功能
 * @retval ERRCODE_SUCC 启动成功
 * @retval 其他 启动失败
 */
errcode_t sle_rgb_receiver_start(void);

/**
 * @brief 停止SLE RGB接收功能
 * @retval ERRCODE_SUCC 停止成功
 * @retval 其他 停止失败
 */
errcode_t sle_rgb_receiver_stop(void);

/**
 * @brief 获取SLE RGB接收器状态
 * @retval sle_rgb_receiver_state_t 当前状态
 */
sle_rgb_receiver_state_t sle_rgb_receiver_get_state(void);

/**
 * @brief 检查是否已连接到SLE RGB服务器
 * @retval true 已连接
 * @retval false 未连接
 */
bool sle_rgb_receiver_is_connected(void);

/**
 * @brief 获取最新的RGB数据
 * @param rgb_data [out] RGB数据包指针
 * @retval true 有新数据
 * @retval false 无新数据
 */
bool sle_rgb_receiver_get_latest_rgb(sle_rgb_data_packet_t *rgb_data);

/**
 * @brief 获取SLE RGB统计信息
 * @param stats [out] 统计信息指针
 * @retval ERRCODE_SUCC 获取成功
 * @retval 其他 获取失败
 */
errcode_t sle_rgb_receiver_get_statistics(sle_rgb_statistics_t *stats);

/**
 * @brief 重置SLE RGB统计信息
 */
void sle_rgb_receiver_reset_statistics(void);

/**
 * @brief 获取RGB颜色名称
 * @param r 红色分量
 * @param g 绿色分量
 * @param b 蓝色分量
 * @retval 颜色名称字符串
 */
const char* sle_rgb_receiver_get_color_name(uint8_t r, uint8_t g, uint8_t b);

/**
 * @brief 设置RGB数据回调函数
 * @param callback RGB数据接收回调函数
 */
void sle_rgb_receiver_set_data_callback(void (*callback)(const sle_rgb_data_packet_t *data));

/**
 * @brief 设置连接状态回调函数
 * @param callback 连接状态变化回调函数
 */
void sle_rgb_receiver_set_connection_callback(void (*callback)(sle_rgb_receiver_state_t state));

/**
 * @brief 强制重新扫描SLE设备
 * @retval ERRCODE_SUCC 重新扫描成功
 * @retval 其他 重新扫描失败
 */
errcode_t sle_rgb_receiver_rescan(void);

/**
 * @brief 手动连接指定的SLE设备
 * @param target_addr 目标设备地址
 * @retval ERRCODE_SUCC 连接请求成功
 * @retval 其他 连接请求失败
 */
errcode_t sle_rgb_receiver_manual_connect(const sle_addr_t *target_addr);

#endif // SLE_RGB_RECEIVER_H 