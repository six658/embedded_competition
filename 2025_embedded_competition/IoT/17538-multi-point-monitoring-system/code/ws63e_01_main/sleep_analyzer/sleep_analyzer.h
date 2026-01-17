// sleep_analyzer.h
#ifndef SLEEP_ANALYZER_H
#define SLEEP_ANALYZER_H

#include <stdint.h>
#include "cmsis_os2.h"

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

// 全局缓冲区声明
extern SensorData data_buffer[BUFFER_SIZE];
extern uint8_t buffer_index;

// 预处理参数
extern const float AMBIENT_TEMP;

// 模型参数 (简化版决策树)
extern const float DEEP_SLEEP_HR_THRESH;
extern const float REM_SLEEP_HR_VAR_THRESH;
extern const float AWAKE_VIB_THRESH;

// 异常检测阈值
extern const float APNEA_HR_VAR_THRESH;
extern const float MOVEMENT_VIB_THRESH;
extern const float LOW_SPO2_THRESH;
extern const float HIGH_TEMP_THRESH;
extern const float LOW_TEMP_THRESH;

// 任务ID
extern osThreadId_t sensor_task_id;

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
void app_main(void);

#endif // SLEEP_ANALYZER_H
