#ifndef INTEGRATED_FACE_MQTT_DEMO_H
#define INTEGRATED_FACE_MQTT_DEMO_H

#include <pthread.h>
#include <time.h>
#include "hi_comm_video.h"
#include "../ai_sample/face_detection/face_detection_types.h"

#ifdef __cplusplus
extern "C" {
#endif

// 注意力状态定义
typedef enum {
    ATTENTION_FOCUSED = 0,   // 专注
    ATTENTION_CONFUSED,      // 困惑
    ATTENTION_HEADDOWN,      // 低头
    ATTENTION_DROWSY,        // 昏昏欲睡
    ATTENTION_ABSENT         // 未检测到人脸
} AttentionState;

// 学生注意力数据结构
typedef struct {
    int student_id;
    AttentionState attention_state;
    int attention_score;
    int face_count;
    time_t timestamp;
} StudentAttentionData;

// 主要函数声明
int mqtt_connect(void);
void mqtt_disconnect(void);
int mqtt_publish(const char* topic, const char* message);
AttentionState analyze_attention_from_faces(const FaceDetectionResult* result);
int calculate_attention_score(AttentionState state, int face_count, int confidence);
const char* attention_state_to_string(AttentionState state);
void face_detection_callback(VIDEO_FRAME_INFO_S* frame);
void* mqtt_sender_thread(void* arg);
void integrated_face_ai_process(VIDEO_FRAME_INFO_S* srcFrame, VIDEO_FRAME_INFO_S* dstFrame);

// 工具函数
int send_all(int socket, const char* data, int len);
int encode_length(int len, char* buffer);
void signal_handler(int sig);

#ifdef __cplusplus
}
#endif

#endif // INTEGRATED_FACE_MQTT_DEMO_H 