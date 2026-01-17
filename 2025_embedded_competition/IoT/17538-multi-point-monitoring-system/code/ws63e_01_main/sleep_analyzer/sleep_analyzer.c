#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "cmsis_os2.h"
#include "sleep_analyzer.h"

// 全局变量定义
SensorData data_buffer[BUFFER_SIZE];
uint8_t buffer_index = 0;

const float AMBIENT_TEMP = 25.0f;

// 模型参数
const float DEEP_SLEEP_HR_THRESH = 60.0f;
const float REM_SLEEP_HR_VAR_THRESH = 5.0f;
const float AWAKE_VIB_THRESH = 2.0f;

// 异常阈值
const float APNEA_HR_VAR_THRESH = 8.0f;
const float MOVEMENT_VIB_THRESH = 5.0f;
const float LOW_SPO2_THRESH = 90.0f;
const float HIGH_TEMP_THRESH = 37.5f;
const float LOW_TEMP_THRESH = 35.5f;

// 任务ID
osThreadId_t sensor_task_id;

// 传感器数据结构
typedef struct {
    float heart_rate;  // 心率 (BPM)
    float spo2;        // 血氧饱和度 (%)
    float skin_temp;   // 皮肤温度 (°C)
    float vibration;   // 震动强度
    uint32_t timestamp; // 时间戳 (ms)
} SensorData;

// 特征向量结构
typedef struct {
    float hr_mean;      // 心率均值
    float hr_std;       // 心率标准差
    float hr_rmssd;     // 心率变异性
    float spo2_min;     // 血氧最小值
    uint8_t spo2_drops; // 血氧下降次数
    float temp_gradient; // 体温变化率
    float vib_peak;     // 震动峰值
} FeatureVector;

// 睡眠阶段分类
typedef enum {
    AWAKE = 0,    // 清醒
    LIGHT_SLEEP,  // 浅睡
    DEEP_SLEEP,   // 深睡
    REM_SLEEP     // REM睡眠
} SleepStage;

// 异常事件类型
typedef enum {
    NONE = 0,
    APNEA,         // 呼吸暂停
    MOVEMENT,      // 体动觉醒
    TEMP_ABNORMAL, // 体温异常
    LOW_SPO2       // 低血氧
} AbnormalEvent;

// 系统配置参数
#define WINDOW_SIZE 30    // 30秒分析窗口
#define SAMPLE_RATE 2     // 2Hz采样率
#define BUFFER_SIZE (WINDOW_SIZE * SAMPLE_RATE) // 60个样本

// 全局缓冲区
static SensorData data_buffer[BUFFER_SIZE];
static uint8_t buffer_index = 0;

// 预处理参数
static const float AMBIENT_TEMP = 25.0f; // 环境温度

// 模型参数 (简化版决策树)
static const float DEEP_SLEEP_HR_THRESH = 60.0f;
static const float REM_SLEEP_HR_VAR_THRESH = 5.0f;
static const float AWAKE_VIB_THRESH = 2.0f;

// 异常检测阈值
static const float APNEA_HR_VAR_THRESH = 8.0f;
static const float MOVEMENT_VIB_THRESH = 5.0f;
static const float LOW_SPO2_THRESH = 90.0f;
static const float HIGH_TEMP_THRESH = 37.5f;
static const float LOW_TEMP_THRESH = 35.5f;

// 函数声明
void init_sleep_analyzer(void);
void add_sensor_data(SensorData new_data);
void preprocess_data(void);
FeatureVector extract_features(void);
SleepStage classify_sleep_stage(FeatureVector features);
AbnormalEvent detect_abnormalities(FeatureVector features);
void process_sleep_data(void);
static void sensor_task(void *argument);
static void uart_entry(void);

// 任务ID
osThreadId_t sensor_task_id;

// 初始化睡眠分析器
void init_sleep_analyzer(void) {
    memset(data_buffer, 0, sizeof(data_buffer));
    buffer_index = 0;
}

// 添加新传感器数据到缓冲区
void add_sensor_data(SensorData new_data) {
    // 补偿体温
    new_data.skin_temp += 0.3f * (AMBIENT_TEMP - new_data.skin_temp);
    
    data_buffer[buffer_index] = new_data;
    buffer_index = (buffer_index + 1) % BUFFER_SIZE;
}

// 数据预处理
void preprocess_data(void) {
    // 简单滤波 - 移动平均 (心率)
    for(int i = 1; i < BUFFER_SIZE; i++) {
        data_buffer[i].heart_rate = 0.7f * data_buffer[i].heart_rate + 
                                   0.3f * data_buffer[i-1].heart_rate;
    }
    
    // 血氧饱和度 - 边界限制
    for(int i = 0; i < BUFFER_SIZE; i++) {
        if(data_buffer[i].spo2 < 70.0f) data_buffer[i].spo2 = 70.0f;
        if(data_buffer[i].spo2 > 100.0f) data_buffer[i].spo2 = 100.0f;
    }
}

// 特征提取
FeatureVector extract_features(void) {
    FeatureVector features = {0};
    
    // 计算心率统计量
    float hr_sum = 0.0f;
    float hr_sq_sum = 0.0f;
    float hr_diff_sq_sum = 0.0f;
    
    // 血氧统计量
    float spo2_min = 100.0f;
    uint8_t spo2_drops = 0;
    
    // 震动峰值
    float vib_peak = 0.0f;
    
    for(int i = 0; i < BUFFER_SIZE; i++) {
        // 心率特征
        hr_sum += data_buffer[i].heart_rate;
        hr_sq_sum += data_buffer[i].heart_rate * data_buffer[i].heart_rate;
        
        if(i > 0) {
            float diff = data_buffer[i].heart_rate - data_buffer[i-1].heart_rate;
            hr_diff_sq_sum += diff * diff;
        }
        
        // 血氧特征
        if(data_buffer[i].spo2 < spo2_min) spo2_min = data_buffer[i].spo2;
        
        // 血氧下降检测 (4%下降)
        if(i > 0 && (data_buffer[i-1].spo2 - data_buffer[i].spo2) > 4.0f) {
            spo2_drops++;
        }
        
        // 震动峰值
        if(data_buffer[i].vibration > vib_peak) {
            vib_peak = data_buffer[i].vibration;
        }
    }
    
    // 计算体温变化率 (首尾差值)
    features.temp_gradient = data_buffer[BUFFER_SIZE-1].skin_temp - data_buffer[0].skin_temp;
    
    // 设置特征值
    features.hr_mean = hr_sum / BUFFER_SIZE;
    features.hr_std = sqrtf((hr_sq_sum / BUFFER_SIZE) - (features.hr_mean * features.hr_mean));
    features.hr_rmssd = sqrtf(hr_diff_sq_sum / (BUFFER_SIZE - 1));
    features.spo2_min = spo2_min;
    features.spo2_drops = spo2_drops;
    features.vib_peak = vib_peak;
    
    return features;
}

// 睡眠阶段分类 (简化规则实现)
SleepStage classify_sleep_stage(FeatureVector features) {
    // 规则1: 高体动 -> 清醒
    if(features.vib_peak > AWAKE_VIB_THRESH) {
        return AWAKE;
    }
    
    // 规则2: 低心率 -> 深睡
    if(features.hr_mean < DEEP_SLEEP_HR_THRESH && 
       features.hr_std < 3.0f) {
        return DEEP_SLEEP;
    }
    
    // 规则3: 高心率变异性 -> REM睡眠
    if(features.hr_std > REM_SLEEP_HR_VAR_THRESH) {
        return REM_SLEEP;
    }
    
    // 默认: 浅睡
    return LIGHT_SLEEP;
}

// 异常检测
AbnormalEvent detect_abnormalities(FeatureVector features) {
    // 呼吸暂停: 血氧下降+低心率变异性
    if(features.spo2_drops > 2 && 
       features.hr_std > APNEA_HR_VAR_THRESH) {
        return APNEA;
    }
    
    // 体动觉醒: 高震动峰值
    if(features.vib_peak > MOVEMENT_VIB_THRESH) {
        return MOVEMENT;
    }
    
    // 体温异常
    float avg_temp = (data_buffer[0].skin_temp + data_buffer[BUFFER_SIZE-1].skin_temp) / 2;
    if(avg_temp > HIGH_TEMP_THRESH || avg_temp < LOW_TEMP_THRESH) {
        return TEMP_ABNORMAL;
    }
    
    // 低血氧
    if(features.spo2_min < LOW_SPO2_THRESH) {
        return LOW_SPO2;
    }
    
    return NONE;
}

// 主处理函数 (每30秒调用一次)
void process_sleep_data(void) {
    // 1. 数据预处理
    preprocess_data();
    
    // 2. 特征提取
    FeatureVector features = extract_features();
    
    // 3. 睡眠阶段分类
    SleepStage stage = classify_sleep_stage(features);
    
    // 4. 异常检测
    AbnormalEvent event = detect_abnormalities(features);
    
    // 5. 输出结果 (通过UART)
    const char* stage_names[] = {"清醒", "浅睡", "深睡", "REM"};
    const char* event_names[] = {"无", "呼吸暂停", "体动觉醒", "体温异常", "低血氧"};
    
    printf("睡眠阶段: %s\n", stage_names[stage]);
    printf("特征: HR=%.1f±%.1f, SpO2_min=%.1f, Vib=%.1f\n", 
           features.hr_mean, features.hr_std, features.spo2_min, features.vib_peak);
    printf("异常事件: %s\n\n", event_names[event]);
}

// 传感器采集任务
static void sensor_task(void *argument) {
    (void)argument; // 显式忽略未使用参数
    
    printf("Sensor task started!\r\n");
    init_sleep_analyzer();
    
    uint32_t tick_count = osKernelGetTickCount();
    int sample_count = 0;
    
    while(1) {
        // 模拟传感器数据采集
        SensorData sample = {
            .heart_rate = 65.0f + 5.0f * sinf(sample_count * 0.1f),
            .spo2 = 97.0f - 3.0f * fabs(sinf(sample_count * 0.2f)),
            .skin_temp = 36.5f + 0.1f * cosf(sample_count * 0.05f),
            .vibration = (sample_count % 20 == 0) ? 6.0f : 0.5f,
            .timestamp = sample_count * 500
        };
        
        add_sensor_data(sample);
        sample_count++;
        
        // 每30秒处理一次数据 (60个样本)
        if(sample_count > 0 && (sample_count % 60) == 0) {
            process_sleep_data();
        }
        
        // 500ms采样间隔
        osDelayUntil(tick_count += 500);
    }
}

// UART入口函数
static void uart_entry(void) {
    printf("Enter uart_entry()!\r\n");

    // 创建传感器任务
    osThreadAttr_t sensor_attr = {
        .name = "SensorTask",
        .attr_bits = 0U,
        .cb_mem = NULL,
        .cb_size = 0U,
        .stack_mem = NULL,
        .stack_size = 4096,
        .priority = osPriorityNormal,
    };

    sensor_task_id = osThreadNew(sensor_task, NULL, &sensor_attr);
    if (sensor_task_id != NULL) {
        printf("Sensor task created! ID: %p\r\n", sensor_task_id);
    } else {
        printf("Failed to create sensor task!\r\n");
    }
}

// 应用程序入口
void app_main(void) {
    uart_entry();
}
