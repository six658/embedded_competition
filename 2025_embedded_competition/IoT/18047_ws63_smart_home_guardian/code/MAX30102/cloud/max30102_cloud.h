#ifndef MAX30102_CLOUD_H
#define MAX30102_CLOUD_H

#include "../sensor/max30102.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化云端上传功能
 * @return 0表示成功，-1表示失败
 */
int max30102_cloud_init(void);

/**
 * @brief 连接到MQTT服务器
 * @return 0表示成功，-1表示失败
 */
int max30102_cloud_connect(void);

/**
 * @brief 上传数据到云端
 * @param data MAX30102传感器数据
 * @return 0表示成功，-1表示失败
 */
int max30102_cloud_upload_data(const max30102_data_t *data);

/**
 * @brief 断开云端连接
 */
void max30102_cloud_disconnect(void);

/**
 * @brief 检查云端连接状态
 * @return true表示已连接，false表示未连接
 */
bool max30102_cloud_is_connected(void);

/**
 * @brief 创建MAX30102数据的JSON格式
 * @param service_id 服务ID
 * @param heart_rate 心率字符串
 * @param spo2 血氧饱和度字符串
 * @param temperature 温度字符串
 * @param red_led 红光值字符串
 * @param ir_led 红外光值字符串
 * @param timestamp 时间戳字符串
 * @return JSON字符串指针，使用完需要free
 */
char* make_max30102_json(const char* service_id, const char* heart_rate, const char* spo2, 
                         const char* temperature, const char* red_led, const char* ir_led, 
                         const char* timestamp);

#ifdef __cplusplus
}
#endif

#endif // MAX30102_CLOUD_H 