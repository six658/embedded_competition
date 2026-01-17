#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <pthread.h>

// HiSilicon平台相关头文件
#include "hi_comm_video.h"
#include "sample_comm.h"
#include "sdk.h"

// 人脸检测相关头文件
#include "../ai_sample/face_detection/face_detection_api.h"
#include "../ai_sample/face_detection/face_detection_types.h"

// 视频处理相关头文件
#include "../Taurus/smp/sample_media_ai.h"

// MQTT消息类型
#define MQTT_CONNECT     0x10
#define MQTT_CONNACK     0x20
#define MQTT_PUBLISH     0x30
#define MQTT_PUBACK      0x40
#define MQTT_SUBSCRIBE   0x82
#define MQTT_SUBACK      0x90
#define MQTT_DISCONNECT  0xE0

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

// 全局变量 (移除static以便其他文件访问)
int running = 1;
static int mqtt_socket = -1;  // 保持static，因为只在此文件内使用
uintptr_t face_detection_handle = 0;
pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;
StudentAttentionData current_attention_data;

// MQTT配置
static const char* mqtt_host = "0b658613b4.st1.iotda-device.cn-north-4.myhuaweicloud.com";
static const int mqtt_port = 1883;
static const char* client_id = "685e7d89d582f2001835a40c_camera_0_0_2025062711";
static const char* username = "685e7d89d582f2001835a40c_camera";
static const char* password = "2d76b87bc1f64113b1d8e847a85f69ee05c1d28e6c0c35058a5bc45c756c98bc";
static const char* data_topic = "$oc/devices/685e7d89d582f2001835a40c_camera_0_0_2025062711/sys/properties/report";

// 信号处理函数
void signal_handler(int sig) {
    printf("\n收到信号 %d，正在退出...\n", sig);
    running = 0;
}

// 发送数据到socket
int send_all(int socket, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(socket, data + sent, len - sent, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            printf("发送数据失败: %s\n", strerror(errno));
            return -1;
        }
        sent += n;
    }
    return sent;
}

// 编码可变长度整数
int encode_length(int len, char* buffer) {
    int count = 0;
    do {
        char byte = len % 128;
        len = len / 128;
        if (len > 0) byte |= 0x80;
        buffer[count++] = byte;
    } while (len > 0);
    return count;
}

// 连接到MQTT服务器
int mqtt_connect() {
    // 创建socket
    mqtt_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (mqtt_socket < 0) {
        printf("创建socket失败: %s\n", strerror(errno));
        return -1;
    }
    
    // 解析主机名
    struct hostent* server = gethostbyname(mqtt_host);
    if (!server) {
        printf("解析主机名失败: %s\n", mqtt_host);
        close(mqtt_socket);
        return -1;
    }
    
    // 连接到服务器
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(mqtt_port);
    memcpy(&server_addr.sin_addr, server->h_addr, server->h_length);
    
    printf("正在连接到 %s:%d...\n", mqtt_host, mqtt_port);
    if (connect(mqtt_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        printf("连接服务器失败: %s\n", strerror(errno));
        close(mqtt_socket);
        return -1;
    }
    
    // 构建CONNECT数据包
    char packet[512];
    int pos = 0;
    
    // 固定头部
    packet[pos++] = MQTT_CONNECT;
    
    // 可变头部和载荷
    char payload[400];
    int payload_pos = 0;
    
    // 协议名称 "MQTT"
    payload[payload_pos++] = 0x00;
    payload[payload_pos++] = 0x04;
    memcpy(payload + payload_pos, "MQTT", 4);
    payload_pos += 4;
    
    // 协议版本 4
    payload[payload_pos++] = 0x04;
    
    // 连接标志
    char connect_flags = 0x82; // Clean Session + Username
    if (password && strlen(password) > 0) connect_flags |= 0x40;
    payload[payload_pos++] = connect_flags;
    
    // Keep Alive (60秒)
    payload[payload_pos++] = 0x00;
    payload[payload_pos++] = 0x3C;
    
    // 客户端ID
    int client_id_len = strlen(client_id);
    payload[payload_pos++] = (client_id_len >> 8) & 0xFF;
    payload[payload_pos++] = client_id_len & 0xFF;
    memcpy(payload + payload_pos, client_id, client_id_len);
    payload_pos += client_id_len;
    
    // 用户名
    int username_len = strlen(username);
    payload[payload_pos++] = (username_len >> 8) & 0xFF;
    payload[payload_pos++] = username_len & 0xFF;
    memcpy(payload + payload_pos, username, username_len);
    payload_pos += username_len;
    
    // 密码
    int password_len = strlen(password);
    payload[payload_pos++] = (password_len >> 8) & 0xFF;
    payload[payload_pos++] = password_len & 0xFF;
    memcpy(payload + payload_pos, password, password_len);
    payload_pos += password_len;
    
    // 编码载荷长度
    pos += encode_length(payload_pos, packet + pos);
    
    // 添加载荷
    memcpy(packet + pos, payload, payload_pos);
    pos += payload_pos;
    
    // 发送CONNECT包
    if (send_all(mqtt_socket, packet, pos) != pos) {
        printf("发送CONNECT包失败\n");
        close(mqtt_socket);
        return -1;
    }
    
    // 接收CONNACK
    char response[4];
    if (recv(mqtt_socket, response, 4, 0) != 4) {
        printf("接收CONNACK失败\n");
        close(mqtt_socket);
        return -1;
    }
    
    if (response[0] != 0x20 || response[3] != 0x00) {
        printf("CONNACK错误: %02x %02x %02x %02x\n", 
               response[0], response[1], response[2], response[3]);
        close(mqtt_socket);
        return -1;
    }
    
    printf("MQTT连接成功!\n");
    return 0;
}

// 发布消息
int mqtt_publish(const char* topic, const char* message) {
    if (mqtt_socket < 0) return -1;
    
    char packet[1024];
    int pos = 0;
    
    // 固定头部
    packet[pos++] = MQTT_PUBLISH;
    
    // 计算载荷长度
    int topic_len = strlen(topic);
    int message_len = strlen(message);
    int payload_len = 2 + topic_len + message_len;
    
    // 编码载荷长度
    pos += encode_length(payload_len, packet + pos);
    
    // 主题长度和主题
    packet[pos++] = (topic_len >> 8) & 0xFF;
    packet[pos++] = topic_len & 0xFF;
    memcpy(packet + pos, topic, topic_len);
    pos += topic_len;
    
    // 消息内容
    memcpy(packet + pos, message, message_len);
    pos += message_len;
    
    // 发送
    return send_all(mqtt_socket, packet, pos) == pos ? 0 : -1;
}

// 断开MQTT连接
void mqtt_disconnect() {
    if (mqtt_socket >= 0) {
        char packet[2] = {MQTT_DISCONNECT, 0x00};
        send_all(mqtt_socket, packet, 2);
        close(mqtt_socket);
        mqtt_socket = -1;
    }
}

// 根据人脸检测结果分析注意力状态
AttentionState analyze_attention_from_faces(const FaceDetectionResult* result) {
    if (result->faceNum == 0) {
        return ATTENTION_ABSENT; // 未检测到人脸
    }
    
    // 简单的注意力分析逻辑（可以根据实际需求扩展）
    if (result->faceNum > 1) {
        return ATTENTION_CONFUSED; // 多个人脸可能表示分心
    }
    
    // 根据人脸大小和位置判断注意力状态
    const FaceBox* face = &result->faces[0];
    
    // 如果人脸过小或位置偏低，可能是低头或远离摄像头
    if (face->height < 60 || face->y > result->imgHeight * 0.7) {
        return ATTENTION_HEADDOWN;
    }
    
    // 根据置信度判断（低置信度可能表示运动模糊或昏昏欲睡）
    if (face->confidence < 70) {
        return ATTENTION_DROWSY;
    }
    
    // 默认为专注状态
    return ATTENTION_FOCUSED;
}

// 计算注意力评分
int calculate_attention_score(AttentionState state, int face_count, int confidence) {
    int base_score;
    
    switch (state) {
        case ATTENTION_FOCUSED:
            base_score = 85 + (rand() % 15); // 85-99分
            break;
        case ATTENTION_CONFUSED:
            base_score = 60 + (rand() % 20); // 60-79分
            break;
        case ATTENTION_HEADDOWN:
            base_score = 30 + (rand() % 20); // 30-49分
            break;
        case ATTENTION_DROWSY:
            base_score = 20 + (rand() % 20); // 20-39分
            break;
        case ATTENTION_ABSENT:
            base_score = 10 + (rand() % 20); // 10-29分
            break;
        default:
            base_score = 50;
    }
    
    // 根据置信度微调分数
    if (confidence > 80) {
        base_score += 5;
    } else if (confidence < 50) {
        base_score -= 10;
    }
    
    // 确保分数在合理范围内
    if (base_score > 100) base_score = 100;
    if (base_score < 0) base_score = 0;
    
    return base_score;
}

// 注意力状态转字符串
const char* attention_state_to_string(AttentionState state) {
    switch (state) {
        case ATTENTION_FOCUSED: return "Focused";
        case ATTENTION_CONFUSED: return "Confused";
        case ATTENTION_HEADDOWN: return "Headdown";
        case ATTENTION_DROWSY: return "Drowsy";
        case ATTENTION_ABSENT: return "Absent";
        default: return "Unknown";
    }
}

// 人脸检测回调函数（在视频处理线程中调用）
void face_detection_callback(VIDEO_FRAME_INFO_S* frame) {
    if (!frame || face_detection_handle == 0) {
        return;
    }
    
    FaceDetectionResult result;
    memset(&result, 0, sizeof(result));
    
    // 执行人脸检测
    FaceDetectionErrorCode ret = FaceDetection_Inference(face_detection_handle, frame, &result);
    if (ret != FACE_DETECT_SUCCESS) {
        printf("人脸检测失败: %d\n", ret);
        return;
    }
    
    // 分析注意力状态
    AttentionState attention_state = analyze_attention_from_faces(&result);
    
    // 计算注意力评分
    int confidence = (result.faceNum > 0) ? result.faces[0].confidence : 0;
    int attention_score = calculate_attention_score(attention_state, result.faceNum, confidence);
    
    // 更新全局数据（加锁）
    pthread_mutex_lock(&data_mutex);
    current_attention_data.student_id = 20224001; // 可以根据实际情况设置
    current_attention_data.attention_state = attention_state;
    current_attention_data.attention_score = attention_score;
    current_attention_data.face_count = result.faceNum;
    current_attention_data.timestamp = time(NULL);
    pthread_mutex_unlock(&data_mutex);
    
    printf("检测结果: 人脸数=%d, 注意力状态=%s, 评分=%d\n", 
           result.faceNum, attention_state_to_string(attention_state), attention_score);
}

// MQTT数据发送线程
void* mqtt_sender_thread(void* arg) {
    printf("MQTT发送线程启动\n");
    
    while (running) {
        StudentAttentionData data;
        
        // 获取当前数据（加锁）
        pthread_mutex_lock(&data_mutex);
        data = current_attention_data;
        pthread_mutex_unlock(&data_mutex);
        
        // 构造MQTT消息
        char message[512];
        snprintf(message, sizeof(message),
            "{\"services\":[{\"service_id\":\"camera\",\"properties\":{\"student_id\":%d,\"score\":%d,\"attention_state\":\"%s\",\"face_count\":%d,\"timestamp\":%lld}}]}",
            data.student_id,
            data.attention_score,
            attention_state_to_string(data.attention_state),
            data.face_count,
            (long long)data.timestamp);
        
        // 发布消息
        if (mqtt_publish(data_topic, message) == 0) {
            printf("发布消息: 学生%d, 状态=%s, 评分=%d\n", 
                   data.student_id, 
                   attention_state_to_string(data.attention_state),
                   data.attention_score);
        } else {
            printf("MQTT消息发送失败，尝试重连...\n");
            mqtt_disconnect();
            if (mqtt_connect() != 0) {
                printf("MQTT重连失败\n");
                break;
            }
        }
        
        // 等待5秒再发送下一条消息
        for (int i = 0; i < 50 && running; i++) {
            usleep(100000); // 100ms
        }
    }
    
    printf("MQTT发送线程退出\n");
    return NULL;
}

// 修改后的人脸检测处理函数（集成到AI处理流程中）
void integrated_face_ai_process(VIDEO_FRAME_INFO_S* srcFrame, VIDEO_FRAME_INFO_S* dstFrame) {
    // 调用人脸检测回调
    face_detection_callback(srcFrame);
    
    // 可以在这里添加其他AI处理逻辑
    // 例如：在画面上绘制检测框等
}

// 注意：main函数已移动到main_integrated_demo.c中
// 此文件现在只包含业务逻辑函数，不包含主程序入口 