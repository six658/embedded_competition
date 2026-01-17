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

// MQTT消息类型
#define MQTT_CONNECT     0x10
#define MQTT_CONNACK     0x20
#define MQTT_PUBLISH     0x30
#define MQTT_PUBACK      0x40
#define MQTT_SUBSCRIBE   0x82
#define MQTT_SUBACK      0x90
#define MQTT_DISCONNECT  0xE0

// 全局变量
static int running = 1;
static int mqtt_socket = -1;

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

// 接收数据
int recv_data(int socket, char* buffer, int len) {
    int received = recv(socket, buffer, len, 0);
    if (received < 0) {
        printf("接收数据失败: %s\n", strerror(errno));
    }
    return received;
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
int mqtt_connect(const char* host, int port, const char* client_id, const char* username, const char* password) {
    // 创建socket
    mqtt_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (mqtt_socket < 0) {
        printf("创建socket失败: %s\n", strerror(errno));
        return -1;
    }
    
    // 解析主机名
    struct hostent* server = gethostbyname(host);
    if (!server) {
        printf("解析主机名失败: %s\n", host);
        close(mqtt_socket);
        return -1;
    }
    
    // 连接到服务器
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    memcpy(&server_addr.sin_addr, server->h_addr, server->h_length);
    
    printf("正在连接到 %s:%d...\n", host, port);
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
    char connect_flags = 0x02; // Clean Session
    if (username && strlen(username) > 0) connect_flags |= 0x80;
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
    if (username && strlen(username) > 0) {
        int username_len = strlen(username);
        payload[payload_pos++] = (username_len >> 8) & 0xFF;
        payload[payload_pos++] = username_len & 0xFF;
        memcpy(payload + payload_pos, username, username_len);
        payload_pos += username_len;
    }
    
    // 密码
    if (password && strlen(password) > 0) {
        int password_len = strlen(password);
        payload[payload_pos++] = (password_len >> 8) & 0xFF;
        payload[payload_pos++] = password_len & 0xFF;
        memcpy(payload + payload_pos, password, password_len);
        payload_pos += password_len;
    }
    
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
    if (recv_data(mqtt_socket, response, 4) != 4) {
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

// 订阅主题
int mqtt_subscribe(const char* topic) {
    if (mqtt_socket < 0) return -1;
    
    char packet[256];
    int pos = 0;
    
    // 固定头部
    packet[pos++] = MQTT_SUBSCRIBE;
    
    // 计算载荷长度
    int topic_len = strlen(topic);
    int payload_len = 2 + 2 + topic_len + 1; // 包ID + 主题长度 + 主题 + QoS
    
    // 编码载荷长度
    pos += encode_length(payload_len, packet + pos);
    
    // 包ID
    packet[pos++] = 0x00;
    packet[pos++] = 0x01;
    
    // 主题长度和主题
    packet[pos++] = (topic_len >> 8) & 0xFF;
    packet[pos++] = topic_len & 0xFF;
    memcpy(packet + pos, topic, topic_len);
    pos += topic_len;
    
    // QoS
    packet[pos++] = 0x00;
    
    // 发送
    return send_all(mqtt_socket, packet, pos) == pos ? 0 : -1;
}

// 断开连接
void mqtt_disconnect() {
    if (mqtt_socket >= 0) {
        char packet[2] = {MQTT_DISCONNECT, 0x00};
        send_all(mqtt_socket, packet, 2);
        close(mqtt_socket);
        mqtt_socket = -1;
    }
}

int main() {
    printf("========================================\n");
    printf("华为云IoT MQTT Demo for OpenHarmony\n");
    printf("========================================\n");
    
    // 设置信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // 初始化随机数种子
    srand(time(NULL));
    
    // MQTT服务器配置（华为云IoT平台）
    const char* host = "0b658613b4.st1.iotda-device.cn-north-4.myhuaweicloud.com";  // 华为云IoT平台
    const int port = 1883;
    const char* client_id = "685e7d89d582f2001835a40c_camera_0_0_2025062711";
    const char* username = "685e7d89d582f2001835a40c_camera";
    const char* password = "2d76b87bc1f64113b1d8e847a85f69ee05c1d28e6c0c35058a5bc45c756c98bc";
    
    // 连接到MQTT服务器
    if (mqtt_connect(host, port, client_id, username, password) != 0) {
        printf("连接MQTT服务器失败\n");
        return 1;
    }
    
    // 订阅命令主题（华为云IoT标准格式）
    const char* command_topic = "$oc/devices/685e7d89d582f2001835a40c_camera_0_0_2025062711/sys/commands/#";
    printf("订阅主题: %s\n", command_topic);
    mqtt_subscribe(command_topic);
    
    // 发布属性数据（华为云IoT标准格式）
    const char* data_topic = "$oc/devices/685e7d89d582f2001835a40c_camera_0_0_2025062711/sys/properties/report";
    
    // 定义场景数据结构
    typedef struct {
        int student_id;
        const char* attention_state;
        int score;
    } student_data_t;
    
    // 场景一：学生一注意力集中，学生二注意力分散
    student_data_t scenario1[] = {
        {20224001, "Focused", 85},   // 学生一：专注，85分
        {20224002, "Drowsy", 45}     // 学生二：打瞌睡，45分
    };
    
    // 场景二：学生一注意力分散，学生二注意力欠佳
    student_data_t scenario2[] = {
        {20224001, "Drowsy", 40},    // 学生一：打瞌睡/低头，40分
        {20224002, "Confused", 65}   // 学生二：困惑，65分
    };
    
    // 注意力状态数组（用于随机模式）
    const char* attention_states[] = {"Focused", "Confused", "Headdown", "Drowsy"};
    const int num_attention_states = 4;
    
    int count = 0;
    int scenario_switch = 0;  // 场景切换标志
    
    while (running) {
        if (scenario_switch < 2) {
            // 执行预设场景
            student_data_t* current_scenario = (scenario_switch == 0) ? scenario1 : scenario2;
            // 为两个学生分别发送数据
            for (int i = 0; i < 2; i++) {
                char message[512];
                snprintf(message, sizeof(message),
                    "{\"services\":[{\"service_id\":\"camera\",\"properties\":{\"student_id\":%d,\"score\":%d,\"attention_state\":\"%s\",\"timestamp\":%ld}}]}",
                    current_scenario[i].student_id,
                    current_scenario[i].score,
                    current_scenario[i].attention_state,
                    time(NULL));
                
                // 发布消息
                printf("发布消息 #%d - 学生%d: 注意力状态=%s, 评分=%d分\n", 
                       ++count, 
                       current_scenario[i].student_id,
                       current_scenario[i].attention_state,
                       current_scenario[i].score);
                
                if (mqtt_publish(data_topic, message) != 0) {
                    printf("发布消息失败\n");
                    break;
                }
                
                // 学生间间隔1秒
                sleep(1);
            }
            
            scenario_switch++;

        } else {
            // 随机模式

            
            // 生成随机学生数据
            char message[512];
            int student_id = 20224001 + (rand() % 2);  // 学生1或学生2
            int score = 10 + (rand() % 91);  // 分数范围：10-100
            const char* attention_state = attention_states[rand() % num_attention_states];  // 随机选择注意力状态
            
            snprintf(message, sizeof(message),
                "{\"services\":[{\"service_id\":\"camera\",\"properties\":{\"student_id\":%d,\"score\":%d,\"attention_state\":\"%s\",\"timestamp\":%ld}}]}",
                student_id, 
                score,
                attention_state,
                time(NULL));
            
            // 发布消息
            printf("发布消息 #%d - 学生%d: 注意力状态=%s, 评分=%d分 (随机)\n", 
                   ++count, 
                   student_id,
                   attention_state,
                   score);
            
            if (mqtt_publish(data_topic, message) != 0) {
                printf("发布消息失败\n");
                break;
            }
        }
        
        // 等待20秒
        for (int i = 0; i < 200 && running; i++) {
            usleep(100000); // 100ms
        }

    }
    
    // 清理资源
    printf("正在断开连接...\n");
    mqtt_disconnect();
    
    printf("程序退出\n");
    return 0;
} 