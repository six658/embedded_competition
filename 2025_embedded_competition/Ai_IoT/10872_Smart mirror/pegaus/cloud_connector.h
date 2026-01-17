#ifndef CLOUD_CONNECTOR_H
#define CLOUD_CONNECTOR_H

#include "system_config.h"

// 云端连接状态
typedef struct {
    hi_bool wifi_connected;
    hi_bool mqtt_connected;
    hi_u32 last_report_time;
    hi_u32 reconnect_count;
} cloud_status_t;

// 云端连接初始化函数
hi_u32 cloud_connection_init(void);
hi_u32 wifi_connect(void);
hi_u32 mqtt_connect(void);

// 云端通信函数
hi_u32 report_emotion_to_cloud(emotion_data_t *emotion_data);
hi_u32 report_device_status_to_cloud(void);
cloud_command_t get_cloud_command(void);

// 云端连接检查函数
hi_bool check_cloud_connection(void);

// 云端连接任务
void cloud_connection_task(void *arg);

#endif 