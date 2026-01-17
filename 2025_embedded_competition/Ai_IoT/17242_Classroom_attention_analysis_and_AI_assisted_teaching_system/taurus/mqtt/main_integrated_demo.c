#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

// 人脸检测相关
#include "../ai_sample/face_detection/face_detection_api.h"

// 集成模块
#include "integrated_face_mqtt_demo.h"
#include "video_face_mqtt_adapter.h"

// 全局变量
extern uintptr_t face_detection_handle;
extern int running;
extern pthread_mutex_t data_mutex;
extern StudentAttentionData current_attention_data;

// 信号处理函数
void main_signal_handler(int sig) {
    printf("\n主程序收到信号 %d，正在退出...\n", sig);
    running = 0;
}

int main() {
    printf("========================================\n");
    printf("HiSilicon 人脸检测注意力监测系统\n");
    printf("集成MQTT云端数据上传功能\n");
    printf("========================================\n");
    
    HI_S32 ret;
    
    // 设置信号处理
    signal(SIGINT, main_signal_handler);
    signal(SIGTERM, main_signal_handler);
    
    // 初始化随机数种子
    srand(time(NULL));
    
    // 步骤1：初始化人脸检测模型
    printf("\n1. 初始化人脸检测模型...\n");
    FaceDetectionConfig config;
    FaceDetection_GetDefaultConfig(&config);
    face_detection_handle = FaceDetection_Init(FACE_DETECTION_MODEL_PATH, &config);
    if (face_detection_handle == 0) {
        printf("❌ 人脸检测模型加载失败\n");
        printf("请检查模型文件是否存在: %s\n", FACE_DETECTION_MODEL_PATH);
        return -1;
    }
    printf("✅ 人脸检测模型加载成功\n");
    
    // 步骤2：连接MQTT服务器
    printf("\n2. 连接MQTT服务器...\n");
    if (mqtt_connect() != 0) {
        printf("❌ MQTT连接失败\n");
        printf("请检查网络连接和MQTT服务器配置\n");
        FaceDetection_Destroy(face_detection_handle);
        return -1;
    }
    printf("✅ MQTT连接成功\n");
    
    // 步骤3：初始化注意力数据
    printf("\n3. 初始化注意力监测系统...\n");
    pthread_mutex_init(&data_mutex, NULL);
    memset(&current_attention_data, 0, sizeof(current_attention_data));
    current_attention_data.student_id = 20224001;
    current_attention_data.attention_state = ATTENTION_ABSENT;
    printf("✅ 注意力监测系统初始化完成\n");
    
    // 步骤4：初始化视频处理适配器
    printf("\n4. 初始化视频处理系统...\n");
    ret = VideoFaceMqttAdapter_Init();
    if (ret != HI_SUCCESS) {
        printf("❌ 视频处理系统初始化失败: %#x\n", ret);
        mqtt_disconnect();
        FaceDetection_Destroy(face_detection_handle);
        return -1;
    }
    printf("✅ 视频处理系统初始化完成\n");
    
    // 步骤5：启动集成系统
    printf("\n5. 启动集成系统...\n");
    ret = VideoFaceMqttAdapter_Start();
    if (ret != HI_SUCCESS) {
        printf("❌ 系统启动失败: %#x\n", ret);
        VideoFaceMqttAdapter_Cleanup();
        mqtt_disconnect();
        FaceDetection_Destroy(face_detection_handle);
        return -1;
    }
    printf("✅ 系统启动完成\n");
    
    // 显示系统信息
    printf("\n========================================\n");
    printf("🎯 系统功能:\n");
    printf("   • 实时人脸检测和注意力分析\n");
    printf("   • 智能注意力状态识别\n");
    printf("   • MQTT云端数据实时上传\n");
    printf("   • 支持多种注意力状态:\n");
    printf("     - Focused (专注)\n");
    printf("     - Confused (困惑)\n");
    printf("     - Headdown (低头)\n");
    printf("     - Drowsy (昏昏欲睡)\n");
    printf("     - Absent (未检测到人脸)\n");
    printf("\n📊 数据上传:\n");
    printf("   • 服务器: %s\n", "华为云IoT平台");
    printf("   • 设备ID: %s\n", "camera_0_0_2025062711");
    printf("   • 上传频率: 每5秒\n");
    printf("\n🎮 控制方式:\n");
    printf("   • 按 Ctrl+C 退出系统\n");
    printf("========================================\n");
    
    // 步骤6：等待系统运行
    printf("\n📡 系统正在运行，开始监测学生注意力...\n\n");
    ret = VideoFaceMqttAdapter_WaitForExit();
    
    // 步骤7：系统清理
    printf("\n6. 正在清理系统资源...\n");
    
    // 清理视频适配器
    VideoFaceMqttAdapter_Cleanup();
    printf("✅ 视频处理系统已清理\n");
    
    // 断开MQTT连接
    mqtt_disconnect();
    printf("✅ MQTT连接已断开\n");
    
    // 销毁人脸检测模型
    FaceDetection_Destroy(face_detection_handle);
    printf("✅ 人脸检测模型已释放\n");
    
    // 清理互斥锁
    pthread_mutex_destroy(&data_mutex);
    printf("✅ 系统资源清理完成\n");
    
    printf("\n========================================\n");
    printf("👋 人脸检测注意力监测系统已退出\n");
    printf("感谢使用！\n");
    printf("========================================\n");
    
    return 0;
} 