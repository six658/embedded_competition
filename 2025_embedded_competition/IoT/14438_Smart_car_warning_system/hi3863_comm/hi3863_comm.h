#ifndef HI3863_COMM_H
#define HI3863_COMM_H

#include <stdint.h>

// 警报类型枚举
typedef enum {
    ALERT_EYE_CLOSED = 0x01,
    ALERT_OBSTACLE_DETECTED = 0x02
} AlertType;

// 初始化Hi3863通信
bool init_hi3863_communication(void);

// 发送警报信息到Hi3863
bool send_alert_to_hi3863(AlertType alert_type);

// 处理来自Hi3863的消息
void handle_hi3863_messages(void);

// 清理资源
void deinit_hi3863_communication(void);

#endif // HI3863_COMM_H  