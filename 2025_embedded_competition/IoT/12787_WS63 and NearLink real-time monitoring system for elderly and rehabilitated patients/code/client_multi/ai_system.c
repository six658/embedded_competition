

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "securec.h"
#include "cmsis_os2.h"
#include "soc_osal.h"
#include "ai_system.h"


static osThreadId_t g_ai_task_id = NULL;
static uint32_t g_ai_task_stack[AI_SYSTEM_STACK_SIZE / sizeof(uint32_t)];
static osThreadAttr_t g_ai_task_attr = {
    .name = "AITask",
    .attr_bits = 0U,
    .cb_mem = NULL,
    .cb_size = 0U,
    .stack_mem = g_ai_task_stack,
    .stack_size = AI_SYSTEM_STACK_SIZE,
    .priority = AI_SYSTEM_TASK_PRIO,
};


typedef enum {
    AI_MSG_HEALTH_DATA = 0,
    AI_MSG_EXTENDED_DATA = 1,
} ai_message_type_t;


typedef struct {
    ai_message_type_t type;
    union {
        health_data_t health_data;
        extended_health_data_t extended_data;
    } data;
} ai_message_t;


#define AI_QUEUE_MSG_COUNT 10
#define AI_QUEUE_MSG_SIZE sizeof(ai_message_t)
#define AI_QUEUE_BUF_SIZE (AI_QUEUE_MSG_COUNT * (AI_QUEUE_MSG_SIZE + sizeof(uint32_t) - 1) / sizeof(uint32_t))
static uint32_t g_ai_queue_buf[AI_QUEUE_BUF_SIZE];
static osMessageQueueId_t g_ai_queue_id = NULL;
static osMessageQueueAttr_t g_ai_queue_attr = {
    .name = "AIQueue",
    .attr_bits = 0U,
    .cb_mem = NULL,
    .cb_size = 0U,
    .mq_mem = g_ai_queue_buf,
    .mq_size = sizeof(g_ai_queue_buf),
};


static ai_system_state_t g_ai_state = AI_STATE_IDLE;
static health_assessment_t g_latest_assessment = {0};
static uint32_t g_last_emergency_time = 0;
static bool g_emergency_mode = false;


static uint8_t g_baseline_heart_rate = 0;
static uint8_t g_baseline_spo2 = 0;
static uint8_t g_hr_samples_count = 0;
static uint8_t g_spo2_samples_count = 0;
static uint16_t g_hr_samples_sum = 0;
static uint16_t g_spo2_samples_sum = 0;
static bool g_hr_baseline_initialized = false;
static bool g_spo2_baseline_initialized = false;


static uint8_t g_baseline_systolic = 0;
static uint8_t g_baseline_diastolic = 0;
static bool g_baseline_initialized = false;


#define SYS_FLUCTUATION_THRESHOLD 20
#define DIA_FLUCTUATION_THRESHOLD 10


#define EMERGENCY_TIMEOUT 30000


#define FALL_STATE_NORMAL 0
#define FALL_STATE_POTENTIAL 1
#define FALL_STATE_CONFIRMED 2



#define NORMAL_PATIENT_HR_NORMAL_MIN 60
#define NORMAL_PATIENT_HR_NORMAL_MAX 80
#define NORMAL_PATIENT_HR_ATTENTION_MIN 50
#define NORMAL_PATIENT_HR_ATTENTION_MAX 100
#define NORMAL_PATIENT_HR_WARNING_MIN 40   
#define NORMAL_PATIENT_HR_WARNING_MAX 120  


#define ELDERLY_PATIENT_HR_NORMAL_MIN 55
#define ELDERLY_PATIENT_HR_NORMAL_MAX 75
#define ELDERLY_PATIENT_HR_ATTENTION_MIN 45
#define ELDERLY_PATIENT_HR_ATTENTION_MAX 90
#define ELDERLY_PATIENT_HR_WARNING_MIN 40
#define ELDERLY_PATIENT_HR_WARNING_MAX 100


#define ATHLETE_PATIENT_HR_NORMAL_MIN 40
#define ATHLETE_PATIENT_HR_NORMAL_MAX 60
#define ATHLETE_PATIENT_HR_ATTENTION_MIN 35
#define ATHLETE_PATIENT_HR_ATTENTION_MAX 80
#define ATHLETE_PATIENT_HR_WARNING_MIN 30
#define ATHLETE_PATIENT_HR_WARNING_MAX 100


#define CHILD_PATIENT_HR_NORMAL_MIN 70
#define CHILD_PATIENT_HR_NORMAL_MAX 100
#define CHILD_PATIENT_HR_ATTENTION_MIN 60
#define CHILD_PATIENT_HR_ATTENTION_MAX 120
#define CHILD_PATIENT_HR_WARNING_MIN 50
#define CHILD_PATIENT_HR_WARNING_MAX 140


#define NORMAL_PATIENT_SPO2_NORMAL_MIN 95
#define NORMAL_PATIENT_SPO2_ATTENTION_MIN 93
#define NORMAL_PATIENT_SPO2_WARNING_MIN 92  


#define ELDERLY_PATIENT_SPO2_NORMAL_MIN 94
#define ELDERLY_PATIENT_SPO2_ATTENTION_MIN 92
#define ELDERLY_PATIENT_SPO2_WARNING_MIN 90


#define ATHLETE_PATIENT_SPO2_NORMAL_MIN 96
#define ATHLETE_PATIENT_SPO2_ATTENTION_MIN 94
#define ATHLETE_PATIENT_SPO2_WARNING_MIN 92


#define CHILD_PATIENT_SPO2_NORMAL_MIN 96
#define CHILD_PATIENT_SPO2_ATTENTION_MIN 94
#define CHILD_PATIENT_SPO2_WARNING_MIN 92


#define NORMAL_PATIENT_SYS_NORMAL_MIN 110
#define NORMAL_PATIENT_SYS_NORMAL_MAX 130
#define NORMAL_PATIENT_SYS_ATTENTION_MIN 100
#define NORMAL_PATIENT_SYS_ATTENTION_MAX 139
#define NORMAL_PATIENT_SYS_WARNING_MIN 100  
#define NORMAL_PATIENT_SYS_WARNING_MAX 140  

#define NORMAL_PATIENT_DIA_NORMAL_MIN 70
#define NORMAL_PATIENT_DIA_NORMAL_MAX 85
#define NORMAL_PATIENT_DIA_ATTENTION_MIN 60
#define NORMAL_PATIENT_DIA_ATTENTION_MAX 89
#define NORMAL_PATIENT_DIA_WARNING_MIN 60   
#define NORMAL_PATIENT_DIA_WARNING_MAX 90   


#define ELDERLY_PATIENT_SYS_NORMAL_MIN 120
#define ELDERLY_PATIENT_SYS_NORMAL_MAX 140
#define ELDERLY_PATIENT_SYS_ATTENTION_MIN 110
#define ELDERLY_PATIENT_SYS_ATTENTION_MAX 150
#define ELDERLY_PATIENT_SYS_WARNING_MIN 100
#define ELDERLY_PATIENT_SYS_WARNING_MAX 160

#define ELDERLY_PATIENT_DIA_NORMAL_MIN 70
#define ELDERLY_PATIENT_DIA_NORMAL_MAX 90
#define ELDERLY_PATIENT_DIA_ATTENTION_MIN 65
#define ELDERLY_PATIENT_DIA_ATTENTION_MAX 95
#define ELDERLY_PATIENT_DIA_WARNING_MIN 60
#define ELDERLY_PATIENT_DIA_WARNING_MAX 100


#define ATHLETE_PATIENT_SYS_NORMAL_MIN 100
#define ATHLETE_PATIENT_SYS_NORMAL_MAX 120
#define ATHLETE_PATIENT_SYS_ATTENTION_MIN 90
#define ATHLETE_PATIENT_SYS_ATTENTION_MAX 130
#define ATHLETE_PATIENT_SYS_WARNING_MIN 85
#define ATHLETE_PATIENT_SYS_WARNING_MAX 140

#define ATHLETE_PATIENT_DIA_NORMAL_MIN 60
#define ATHLETE_PATIENT_DIA_NORMAL_MAX 75
#define ATHLETE_PATIENT_DIA_ATTENTION_MIN 55
#define ATHLETE_PATIENT_DIA_ATTENTION_MAX 80
#define ATHLETE_PATIENT_DIA_WARNING_MIN 50
#define ATHLETE_PATIENT_DIA_WARNING_MAX 85


#define CHILD_PATIENT_SYS_NORMAL_MIN 90
#define CHILD_PATIENT_SYS_NORMAL_MAX 110
#define CHILD_PATIENT_SYS_ATTENTION_MIN 85
#define CHILD_PATIENT_SYS_ATTENTION_MAX 120
#define CHILD_PATIENT_SYS_WARNING_MIN 80
#define CHILD_PATIENT_SYS_WARNING_MAX 130

#define CHILD_PATIENT_DIA_NORMAL_MIN 55
#define CHILD_PATIENT_DIA_NORMAL_MAX 70
#define CHILD_PATIENT_DIA_ATTENTION_MIN 50
#define CHILD_PATIENT_DIA_ATTENTION_MAX 75
#define CHILD_PATIENT_DIA_WARNING_MIN 45
#define CHILD_PATIENT_DIA_WARNING_MAX 80


static patient_type_t g_current_patient_type = PATIENT_TYPE_NORMAL;


static void ai_system_task(void);
static errcode_t ai_process_health_data_internal(health_data_t *health_data);
static errcode_t ai_process_extended_data_internal(extended_health_data_t *ext_data);
static void ai_extract_features(health_data_t *health_data, extended_health_data_t *ext_data, feature_vector_t *features);
static void ai_random_forest_inference(feature_vector_t *features, health_assessment_t *result);
static bool ai_check_fall_detection(extended_health_data_t *ext_data);
static health_status_t ai_evaluate_heart_rate(uint8_t heart_rate);
static health_status_t ai_evaluate_spo2(uint8_t spo2);
static health_status_t ai_evaluate_blood_pressure(uint8_t systolic, uint8_t diastolic);
static health_status_t ai_get_max_status(health_status_t status1, health_status_t status2);
static uint32_t ai_get_current_time(void);
errcode_t ai_system_get_baseline(static_baseline_t *baseline);
static void ai_determine_patient_type(void);
static void ai_print_health_warning(health_assessment_t *result, uint8_t heart_rate, uint8_t spo2, uint8_t systolic, uint8_t diastolic);


errcode_t ai_system_init(void)
{
    printf("[AI系统] 开始初始化AI系统...\r\n");
    
    
    g_ai_queue_id = osMessageQueueNew(AI_QUEUE_MSG_COUNT, AI_QUEUE_MSG_SIZE, &g_ai_queue_attr);
    if (g_ai_queue_id == NULL) {
        printf("[AI系统] 创建消息队列失败!\r\n");
        return ERRCODE_FAIL;
    }
    
    
    g_ai_task_id = osThreadNew((osThreadFunc_t)ai_system_task, NULL, &g_ai_task_attr);
    if (g_ai_task_id == NULL) {
        printf("[AI系统] 创建AI任务失败!\r\n");
        return ERRCODE_FAIL;
    }
    
    
    memset_s(&g_latest_assessment, sizeof(health_assessment_t), 0, sizeof(health_assessment_t));
    g_latest_assessment.overall_status = HEALTH_STATUS_NORMAL;
    g_latest_assessment.heart_status = HEALTH_STATUS_NORMAL;
    g_latest_assessment.blood_status = HEALTH_STATUS_NORMAL;
    g_latest_assessment.fall_status = HEALTH_STATUS_NORMAL;
    g_latest_assessment.confidence = 80;
    g_latest_assessment.timestamp = ai_get_current_time();
    
    printf("[AI系统] AI系统初始化完成\r\n");
    return ERRCODE_SUCC;
}


errcode_t ai_system_process_health_data(health_data_t *health_data)
{
    if (health_data == NULL) {
        return ERRCODE_INVALID_PARAM;
    }
    
    
    if (g_emergency_mode) {
        
        return ai_process_health_data_internal(health_data);
    }
    
    
    ai_message_t msg;
    msg.type = AI_MSG_HEALTH_DATA;
    memcpy_s(&msg.data.health_data, sizeof(health_data_t), health_data, sizeof(health_data_t));
    
    
    osStatus_t status = osMessageQueuePut(g_ai_queue_id, &msg, 0, 0);
    if (status != osOK) {
        printf("[AI系统] 发送健康数据消息失败: %d\r\n", status);
        return ERRCODE_FAIL;
    }
    
    return ERRCODE_SUCC;
}


errcode_t ai_system_process_extended_data(extended_health_data_t *ext_data)
{
    if (ext_data == NULL) {
        printf("[AI系统] 处理扩展数据: 输入数据为NULL\r\n");
        return ERRCODE_INVALID_PARAM;
    }
    
    printf("[AI系统] 处理扩展数据: 心率=%d, 血氧=%d%%, 血压=%d/%d\r\n",
           ext_data->heart_rate, ext_data->spo2, ext_data->systolic, ext_data->diastolic);
    
    
    if (ext_data->has_imu_data) {
        printf("[AI系统] 处理扩展数据: 包含IMU数据，跌倒状态=%d\r\n", ext_data->imu_data.fall_state);
    } else {
        printf("[AI系统] 处理扩展数据: 不包含IMU数据\r\n");
    }
    
    
    bool is_fall = ai_check_fall_detection(ext_data);
    
    
    if (is_fall) {
        printf("[AI系统] 处理扩展数据: 检测到跌倒状态，已进入紧急模式!\r\n");
        
        return ERRCODE_SUCC;
    }
    
    printf("[AI系统] 处理扩展数据: 未检测到跌倒，继续进行特征提取\r\n");
    
    
    health_data_t health_data;
    
    health_data.header = ext_data->header;
    health_data.data_type = ext_data->data_type;
    health_data.heart_rate = ext_data->heart_rate;
    health_data.spo2 = ext_data->spo2;
    health_data.systolic = ext_data->systolic;
    health_data.diastolic = ext_data->diastolic;
    health_data.footer = ext_data->footer;
    
    
    feature_vector_t features;
    ai_extract_features(&health_data, NULL, &features);
    
    
    g_latest_assessment.timestamp = ai_get_current_time();
    
    
    ai_random_forest_inference(&features, &g_latest_assessment);
    
    
    ai_print_health_warning(&g_latest_assessment, ext_data->heart_rate, ext_data->spo2, 
                           ext_data->systolic, ext_data->diastolic);
    
    return ERRCODE_SUCC;
}


errcode_t ai_system_get_assessment(health_assessment_t *result)
{
    if (result == NULL) {
        return ERRCODE_INVALID_PARAM;
    }
    
    memcpy_s(result, sizeof(health_assessment_t), &g_latest_assessment, sizeof(health_assessment_t));
    return ERRCODE_SUCC;
}


ai_system_state_t ai_system_get_state(void)
{
    return g_ai_state;
}


static void ai_system_task(void)
{
    printf("[AI系统] AI任务开始运行\r\n");
    
    ai_message_t msg;
    osStatus_t status;
    
    while (1) {
        
        if (g_emergency_mode) {
            uint32_t current_time = ai_get_current_time();
            if (current_time - g_last_emergency_time > EMERGENCY_TIMEOUT) {
                printf("[AI系统] 紧急模式超时，恢复正常处理\r\n");
                g_emergency_mode = false;
                g_ai_state = AI_STATE_IDLE;
            }
        }
        
        
        status = osMessageQueueGet(g_ai_queue_id, &msg, NULL, 1000);  
        if (status == osOK) {
            
            g_ai_state = AI_STATE_PROCESSING;
            
            if (msg.type == AI_MSG_HEALTH_DATA) {
                ai_process_health_data_internal(&msg.data.health_data);
            } else if (msg.type == AI_MSG_EXTENDED_DATA) {
                ai_process_extended_data_internal(&msg.data.extended_data);
            }
            
            g_ai_state = AI_STATE_IDLE;
        }
    }
}


static errcode_t ai_process_health_data_internal(health_data_t *health_data)
{
    if (health_data == NULL) {
        return ERRCODE_INVALID_PARAM;
    }
    
    
    feature_vector_t features;
    ai_extract_features(health_data, NULL, &features);
    
    
    g_latest_assessment.timestamp = ai_get_current_time();
    
    
    ai_random_forest_inference(&features, &g_latest_assessment);
    
    
    ai_print_health_warning(&g_latest_assessment, health_data->heart_rate, health_data->spo2, 
                           health_data->systolic, health_data->diastolic);
    
    
    if (g_emergency_mode) {
        uint32_t current_time = ai_get_current_time();
        if (current_time - g_last_emergency_time > EMERGENCY_TIMEOUT) {
            printf("[AI系统] 紧急模式超时，恢复正常模式\r\n");
            g_emergency_mode = false;
            g_ai_state = AI_STATE_IDLE;
            
            
            g_latest_assessment.fall_status = HEALTH_STATUS_NORMAL;
        }
    }
    
    return ERRCODE_SUCC;
}


static errcode_t ai_process_extended_data_internal(extended_health_data_t *ext_data)
{
    if (ext_data == NULL) {
        printf("[AI系统] 内部处理扩展数据: 输入数据为NULL\r\n");
        return ERRCODE_INVALID_PARAM;
    }
    
    printf("[AI系统] 内部处理扩展数据: 心率=%d, 血氧=%d%%, 血压=%d/%d\r\n",
           ext_data->heart_rate, ext_data->spo2, ext_data->systolic, ext_data->diastolic);
    
    
    if (ext_data->has_imu_data) {
        printf("[AI系统] 内部处理扩展数据: 包含IMU数据，跌倒状态=%d\r\n", ext_data->imu_data.fall_state);
    } else {
        printf("[AI系统] 内部处理扩展数据: 不包含IMU数据\r\n");
    }
    
    
    bool is_fall = ai_check_fall_detection(ext_data);
    
    
    if (is_fall) {
        printf("[AI系统] 内部处理扩展数据: 检测到跌倒状态，已进入紧急模式!\r\n");
        
        return ERRCODE_SUCC;
    }
    
    printf("[AI系统] 内部处理扩展数据: 未检测到跌倒，继续进行特征提取\r\n");
    
    
    health_data_t health_data;
    
    health_data.header = ext_data->header;
    health_data.data_type = ext_data->data_type;
    health_data.heart_rate = ext_data->heart_rate;
    health_data.spo2 = ext_data->spo2;
    health_data.systolic = ext_data->systolic;
    health_data.diastolic = ext_data->diastolic;
    health_data.footer = ext_data->footer;
    
    
    feature_vector_t features;
    ai_extract_features(&health_data, NULL, &features);
    
    
    g_latest_assessment.timestamp = ai_get_current_time();
    
    
    ai_random_forest_inference(&features, &g_latest_assessment);
    
    
    ai_print_health_warning(&g_latest_assessment, ext_data->heart_rate, ext_data->spo2, 
                           ext_data->systolic, ext_data->diastolic);
    
    return ERRCODE_SUCC;
}


static void ai_extract_features(health_data_t *health_data, extended_health_data_t *ext_data, feature_vector_t *features)
{
    (void)ext_data; 
    
    if (health_data == NULL || features == NULL) {
        return;
    }
    
    
    memset_s(features, sizeof(feature_vector_t), 0, sizeof(feature_vector_t));
    
    
    features->values[0] = (float)health_data->heart_rate;
    features->values[1] = (float)health_data->spo2;
    features->values[2] = (float)health_data->systolic;
    features->values[3] = (float)health_data->diastolic;
    features->dim = 4;
    
    
    printf("[AI系统] 特征提取完成，维度=%d\r\n", features->dim);
}


static void ai_random_forest_inference(feature_vector_t *features, health_assessment_t *result)
{
    if (features == NULL || result == NULL) {
        return;
    }
    
    
    
    
    if (features->dim >= 1) {
        result->heart_status = ai_evaluate_heart_rate((uint8_t)features->values[0]);
    }
    
    
    if (features->dim >= 2) {
        health_status_t spo2_status = ai_evaluate_spo2((uint8_t)features->values[1]);
        result->blood_status = spo2_status;
    }
    
    
    if (features->dim >= 4) {
        health_status_t bp_status = ai_evaluate_blood_pressure((uint8_t)features->values[2], (uint8_t)features->values[3]);
        
        result->blood_status = ai_get_max_status(result->blood_status, bp_status);
    }
    
    
    
    result->overall_status = ai_get_max_status(result->heart_status, result->blood_status);
    
    
    if (result->fall_status > result->overall_status) {
        result->overall_status = result->fall_status;
    }
    
    
    
    result->confidence = 90;
}


static bool ai_check_fall_detection(extended_health_data_t *ext_data)
{
    if (ext_data == NULL) {
        printf("[AI系统] 跌倒检测: 输入数据为NULL\r\n");
        return false;
    }
    
    if (!ext_data->has_imu_data) {
        printf("[AI系统] 跌倒检测: 无IMU数据\r\n");
        return false;
    }
    
    
    printf("[AI系统] 跌倒检测: SVM=%d mg, 角速度=%d (0.1°/s), 跌倒状态=%d\r\n",
           ext_data->imu_data.svm,
           ext_data->imu_data.omega,
           ext_data->imu_data.fall_state);
    
    
    
    
    
    if (ext_data->imu_data.fall_state == FALL_STATE_CONFIRMED) {
        printf("[AI系统] 跌倒检测: 确认跌倒状态(2)，触发紧急处理\r\n");
        printf("[AI系统] 调试信息: fall_state=%d, FALL_STATE_CONFIRMED=%d, FALL_CONFIRMED=%d\r\n", 
               ext_data->imu_data.fall_state, FALL_STATE_CONFIRMED, FALL_CONFIRMED);
        ai_handle_emergency(FALL_CONFIRMED);
        return true;
    } 
    
    else if (ext_data->imu_data.fall_state == FALL_STATE_POTENTIAL) {
        printf("[AI系统] 跌倒检测: 疑似跌倒状态(1)，触发紧急处理\r\n");
        printf("[AI系统] 调试信息: fall_state=%d, FALL_STATE_POTENTIAL=%d, FALL_SUSPECTED=%d\r\n", 
               ext_data->imu_data.fall_state, FALL_STATE_POTENTIAL, FALL_SUSPECTED);
        ai_handle_emergency(FALL_SUSPECTED);
        return true;
    }
    
    printf("[AI系统] 跌倒检测: 正常状态(0)，无需紧急处理\r\n");
    return false;
}


static void ai_determine_patient_type(void)
{
    
    if (!g_hr_baseline_initialized || !g_spo2_baseline_initialized || !g_baseline_initialized) {
        return;
    }
    
    
    if (g_baseline_heart_rate <= 50) {
        
        g_current_patient_type = PATIENT_TYPE_ATHLETE;
        printf("[AI系统] 根据静态基线判断为运动员病人类型 (心率基线=%d)\r\n", g_baseline_heart_rate);
    } else if (g_baseline_heart_rate >= 90) {
        
        g_current_patient_type = PATIENT_TYPE_CHILD;
        printf("[AI系统] 根据静态基线判断为儿童病人类型 (心率基线=%d)\r\n", g_baseline_heart_rate);
    } else if (g_baseline_systolic >= 135 || g_baseline_diastolic >= 85) {
        
        g_current_patient_type = PATIENT_TYPE_ELDERLY;
        printf("[AI系统] 根据静态基线判断为老年病人类型 (血压基线=%d/%d)\r\n", 
               g_baseline_systolic, g_baseline_diastolic);
    } else {
        
        g_current_patient_type = PATIENT_TYPE_NORMAL;
        printf("[AI系统] 根据静态基线判断为正常病人类型\r\n");
    }
}


static health_status_t ai_evaluate_heart_rate(uint8_t heart_rate)
{
    
    if (!g_hr_baseline_initialized) {
        g_hr_samples_sum += heart_rate;
        g_hr_samples_count++;
        
        if (g_hr_samples_count >= 3) {
            g_baseline_heart_rate = (uint8_t)(g_hr_samples_sum / 3);
            g_hr_baseline_initialized = true;
            printf("[AI系统] 心率静态基线初始化完成: %d\r\n", g_baseline_heart_rate);
            
            
            ai_determine_patient_type();
        }
    }
    
    
    uint8_t hr_normal_min, hr_normal_max, hr_attention_min, hr_attention_max, hr_warning_min, hr_warning_max;
    
    switch (g_current_patient_type) {
        case PATIENT_TYPE_ELDERLY:
            hr_normal_min = ELDERLY_PATIENT_HR_NORMAL_MIN;
            hr_normal_max = ELDERLY_PATIENT_HR_NORMAL_MAX;
            hr_attention_min = ELDERLY_PATIENT_HR_ATTENTION_MIN;
            hr_attention_max = ELDERLY_PATIENT_HR_ATTENTION_MAX;
            hr_warning_min = ELDERLY_PATIENT_HR_WARNING_MIN;
            hr_warning_max = ELDERLY_PATIENT_HR_WARNING_MAX;
            break;
        case PATIENT_TYPE_ATHLETE:
            hr_normal_min = ATHLETE_PATIENT_HR_NORMAL_MIN;
            hr_normal_max = ATHLETE_PATIENT_HR_NORMAL_MAX;
            hr_attention_min = ATHLETE_PATIENT_HR_ATTENTION_MIN;
            hr_attention_max = ATHLETE_PATIENT_HR_ATTENTION_MAX;
            hr_warning_min = ATHLETE_PATIENT_HR_WARNING_MIN;
            hr_warning_max = ATHLETE_PATIENT_HR_WARNING_MAX;
            break;
        case PATIENT_TYPE_CHILD:
            hr_normal_min = CHILD_PATIENT_HR_NORMAL_MIN;
            hr_normal_max = CHILD_PATIENT_HR_NORMAL_MAX;
            hr_attention_min = CHILD_PATIENT_HR_ATTENTION_MIN;
            hr_attention_max = CHILD_PATIENT_HR_ATTENTION_MAX;
            hr_warning_min = CHILD_PATIENT_HR_WARNING_MIN;
            hr_warning_max = CHILD_PATIENT_HR_WARNING_MAX;
            break;
        case PATIENT_TYPE_NORMAL:
        default:
            hr_normal_min = NORMAL_PATIENT_HR_NORMAL_MIN;
            hr_normal_max = NORMAL_PATIENT_HR_NORMAL_MAX;
            hr_attention_min = NORMAL_PATIENT_HR_ATTENTION_MIN;
            hr_attention_max = NORMAL_PATIENT_HR_ATTENTION_MAX;
            hr_warning_min = NORMAL_PATIENT_HR_WARNING_MIN;
            hr_warning_max = NORMAL_PATIENT_HR_WARNING_MAX;
            break;
    }
    
    
    if (heart_rate >= hr_normal_min && heart_rate <= hr_normal_max) {
        return HEALTH_STATUS_NORMAL;
    } else if ((heart_rate >= hr_attention_min && heart_rate < hr_normal_min) || 
               (heart_rate > hr_normal_max && heart_rate <= hr_attention_max)) {
        return HEALTH_STATUS_ATTENTION;
    } else if ((heart_rate < hr_attention_min && heart_rate >= hr_warning_min) || 
               (heart_rate > hr_attention_max && heart_rate <= hr_warning_max)) {
        return HEALTH_STATUS_WARNING;
    } else {
        return HEALTH_STATUS_CRITICAL;
    }
}


static health_status_t ai_evaluate_spo2(uint8_t spo2)
{
    
    if (!g_spo2_baseline_initialized) {
        g_spo2_samples_sum += spo2;
        g_spo2_samples_count++;
        
        if (g_spo2_samples_count >= 3) {
            g_baseline_spo2 = (uint8_t)(g_spo2_samples_sum / 3);
            g_spo2_baseline_initialized = true;
            printf("[AI系统] 血氧静态基线初始化完成: %d%%\r\n", g_baseline_spo2);
            
            
            ai_determine_patient_type();
        }
    }
    
    
    uint8_t spo2_normal_min, spo2_attention_min, spo2_warning_min;
    
    switch (g_current_patient_type) {
        case PATIENT_TYPE_ELDERLY:
            spo2_normal_min = ELDERLY_PATIENT_SPO2_NORMAL_MIN;
            spo2_attention_min = ELDERLY_PATIENT_SPO2_ATTENTION_MIN;
            spo2_warning_min = ELDERLY_PATIENT_SPO2_WARNING_MIN;
            break;
        case PATIENT_TYPE_ATHLETE:
            spo2_normal_min = ATHLETE_PATIENT_SPO2_NORMAL_MIN;
            spo2_attention_min = ATHLETE_PATIENT_SPO2_ATTENTION_MIN;
            spo2_warning_min = ATHLETE_PATIENT_SPO2_WARNING_MIN;
            break;
        case PATIENT_TYPE_CHILD:
            spo2_normal_min = CHILD_PATIENT_SPO2_NORMAL_MIN;
            spo2_attention_min = CHILD_PATIENT_SPO2_ATTENTION_MIN;
            spo2_warning_min = CHILD_PATIENT_SPO2_WARNING_MIN;
            break;
        case PATIENT_TYPE_NORMAL:
        default:
            spo2_normal_min = NORMAL_PATIENT_SPO2_NORMAL_MIN;
            spo2_attention_min = NORMAL_PATIENT_SPO2_ATTENTION_MIN;
            spo2_warning_min = NORMAL_PATIENT_SPO2_WARNING_MIN;
            break;
    }
    
    
    if (spo2 >= spo2_normal_min) {
        return HEALTH_STATUS_NORMAL;
    } else if (spo2 >= spo2_attention_min) {
        return HEALTH_STATUS_ATTENTION;
    } else if (spo2 >= spo2_warning_min) {
        return HEALTH_STATUS_WARNING;
    } else {
        return HEALTH_STATUS_CRITICAL;
    }
}


static health_status_t ai_evaluate_blood_pressure(uint8_t systolic, uint8_t diastolic)
{
    
    if (!g_baseline_initialized) {
        g_baseline_systolic = systolic;
        g_baseline_diastolic = diastolic;
        g_baseline_initialized = true;
        printf("[AI系统] 血压静态基线初始化完成: %d/%d\r\n", g_baseline_systolic, g_baseline_diastolic);
        
        
        ai_determine_patient_type();
    }
    
    
    bool significant_fluctuation = false;
    if (g_baseline_initialized) {
        int sys_diff = abs((int)systolic - (int)g_baseline_systolic);
        int dia_diff = abs((int)diastolic - (int)g_baseline_diastolic);
        
        if (sys_diff > SYS_FLUCTUATION_THRESHOLD || dia_diff > DIA_FLUCTUATION_THRESHOLD) {
            significant_fluctuation = true;
            printf("[AI系统] 检测到显著血压波动: %d/%d (基线: %d/%d, 波动: %d/%d)\r\n",
                   systolic, diastolic, g_baseline_systolic, g_baseline_diastolic, sys_diff, dia_diff);
        }
    }
    
    
    uint8_t sys_normal_min, sys_normal_max, sys_attention_min, sys_attention_max;
    uint8_t dia_normal_min, dia_normal_max, dia_attention_min, dia_attention_max;
    
    switch (g_current_patient_type) {
        case PATIENT_TYPE_ELDERLY:
            sys_normal_min = ELDERLY_PATIENT_SYS_NORMAL_MIN;
            sys_normal_max = ELDERLY_PATIENT_SYS_NORMAL_MAX;
            sys_attention_min = ELDERLY_PATIENT_SYS_ATTENTION_MIN;
            sys_attention_max = ELDERLY_PATIENT_SYS_ATTENTION_MAX;
            
            dia_normal_min = ELDERLY_PATIENT_DIA_NORMAL_MIN;
            dia_normal_max = ELDERLY_PATIENT_DIA_NORMAL_MAX;
            dia_attention_min = ELDERLY_PATIENT_DIA_ATTENTION_MIN;
            dia_attention_max = ELDERLY_PATIENT_DIA_ATTENTION_MAX;
            break;
        case PATIENT_TYPE_ATHLETE:
            sys_normal_min = ATHLETE_PATIENT_SYS_NORMAL_MIN;
            sys_normal_max = ATHLETE_PATIENT_SYS_NORMAL_MAX;
            sys_attention_min = ATHLETE_PATIENT_SYS_ATTENTION_MIN;
            sys_attention_max = ATHLETE_PATIENT_SYS_ATTENTION_MAX;
            
            dia_normal_min = ATHLETE_PATIENT_DIA_NORMAL_MIN;
            dia_normal_max = ATHLETE_PATIENT_DIA_NORMAL_MAX;
            dia_attention_min = ATHLETE_PATIENT_DIA_ATTENTION_MIN;
            dia_attention_max = ATHLETE_PATIENT_DIA_ATTENTION_MAX;
            break;
        case PATIENT_TYPE_CHILD:
            sys_normal_min = CHILD_PATIENT_SYS_NORMAL_MIN;
            sys_normal_max = CHILD_PATIENT_SYS_NORMAL_MAX;
            sys_attention_min = CHILD_PATIENT_SYS_ATTENTION_MIN;
            sys_attention_max = CHILD_PATIENT_SYS_ATTENTION_MAX;
            
            dia_normal_min = CHILD_PATIENT_DIA_NORMAL_MIN;
            dia_normal_max = CHILD_PATIENT_DIA_NORMAL_MAX;
            dia_attention_min = CHILD_PATIENT_DIA_ATTENTION_MIN;
            dia_attention_max = CHILD_PATIENT_DIA_ATTENTION_MAX;
            break;
        case PATIENT_TYPE_NORMAL:
        default:
            sys_normal_min = NORMAL_PATIENT_SYS_NORMAL_MIN;
            sys_normal_max = NORMAL_PATIENT_SYS_NORMAL_MAX;
            sys_attention_min = NORMAL_PATIENT_SYS_ATTENTION_MIN;
            sys_attention_max = NORMAL_PATIENT_SYS_ATTENTION_MAX;
            
            dia_normal_min = NORMAL_PATIENT_DIA_NORMAL_MIN;
            dia_normal_max = NORMAL_PATIENT_DIA_NORMAL_MAX;
            dia_attention_min = NORMAL_PATIENT_DIA_ATTENTION_MIN;
            dia_attention_max = NORMAL_PATIENT_DIA_ATTENTION_MAX;
            break;
    }
    
    
    health_status_t sys_status;
    if (systolic >= sys_normal_min && systolic <= sys_normal_max && !significant_fluctuation) {
        sys_status = HEALTH_STATUS_NORMAL;
    } else if ((systolic >= sys_attention_min && systolic < sys_normal_min) || 
               (systolic > sys_normal_max && systolic <= sys_attention_max) ||
               significant_fluctuation) {
        sys_status = HEALTH_STATUS_ATTENTION;
    } else if (systolic < sys_attention_min || 
               systolic > sys_attention_max) {
        sys_status = HEALTH_STATUS_WARNING;
    } else {
        sys_status = HEALTH_STATUS_CRITICAL;
    }
    
    
    health_status_t dia_status;
    if (diastolic >= dia_normal_min && diastolic <= dia_normal_max && !significant_fluctuation) {
        dia_status = HEALTH_STATUS_NORMAL;
    } else if ((diastolic >= dia_attention_min && diastolic < dia_normal_min) || 
               (diastolic > dia_normal_max && diastolic <= dia_attention_max) ||
               significant_fluctuation) {
        dia_status = HEALTH_STATUS_ATTENTION;
    } else if (diastolic < dia_attention_min || 
               diastolic > dia_attention_max) {
        dia_status = HEALTH_STATUS_WARNING;
    } else {
        dia_status = HEALTH_STATUS_CRITICAL;
    }
    
    
    g_baseline_systolic = (uint8_t)(0.9 * g_baseline_systolic + 0.1 * systolic);
    g_baseline_diastolic = (uint8_t)(0.9 * g_baseline_diastolic + 0.1 * diastolic);
    
    
    return (sys_status > dia_status) ? sys_status : dia_status;
}


static health_status_t ai_get_max_status(health_status_t status1, health_status_t status2)
{
    return (status1 > status2) ? status1 : status2;
}


static uint32_t ai_get_current_time(void)
{
    return (uint32_t)osKernelGetTickCount();
}


errcode_t ai_system_get_baseline(static_baseline_t *baseline)
{
    if (baseline == NULL) {
        return ERRCODE_INVALID_PARAM;
    }
    
    baseline->heart_rate = g_baseline_heart_rate;
    baseline->spo2 = g_baseline_spo2;
    baseline->systolic = g_baseline_systolic;
    baseline->diastolic = g_baseline_diastolic;
    baseline->patient_type = g_current_patient_type;
    
    
    baseline->is_initialized = g_hr_baseline_initialized && 
                               g_spo2_baseline_initialized && 
                               g_baseline_initialized;
    
    return ERRCODE_SUCC;
}


errcode_t ai_system_set_patient_type(patient_type_t type)
{
    if (type >= PATIENT_TYPE_MAX) {
        return ERRCODE_INVALID_PARAM;
    }
    
    g_current_patient_type = type;
    
    
    const char *type_str = "未知";
    switch (type) {
        case PATIENT_TYPE_NORMAL:
            type_str = "正常病人";
            break;
        case PATIENT_TYPE_ELDERLY:
            type_str = "老年病人";
            break;
        case PATIENT_TYPE_ATHLETE:
            type_str = "运动员病人";
            break;
        case PATIENT_TYPE_CHILD:
            type_str = "儿童病人";
            break;
        default:
            break;
    }
    
    printf("[AI系统] 手动设置病人类型为: %s\r\n", type_str);
    return ERRCODE_SUCC;
}


patient_type_t ai_system_get_patient_type(void)
{
    return g_current_patient_type;
}


void ai_handle_emergency(fall_status_t status)
{
    if (status == FALL_CONFIRMED) {
        printf("****************************************************************************\r\n");
        printf("*                                                                          *\r\n");
        printf("*                         [紧急警报] 病人跌倒！                           *\r\n");
        printf("*                          请立即处理！                                   *\r\n");
        printf("*                                                                          *\r\n");
        printf("****************************************************************************\r\n");
        printf("[EMERGENCY] FALL_DETECTED|STATUS=CONFIRMED|TIME=%llu\r\n", osKernelGetTickCount());
        
        
        g_emergency_mode = true;
        g_last_emergency_time = ai_get_current_time();
        g_ai_state = AI_STATE_EMERGENCY;
        
        
        g_latest_assessment.fall_status = HEALTH_STATUS_CRITICAL;
        g_latest_assessment.overall_status = HEALTH_STATUS_CRITICAL;
        g_latest_assessment.confidence = 95; 
    } 
    else if (status == FALL_SUSPECTED) {
        printf("------------------------------------------------------------------\r\n");
        printf("|                                                                |\r\n");
        printf("|                  [警告] 病人疑似跌倒，请注意！                 |\r\n");
        printf("|                                                                |\r\n");
        printf("------------------------------------------------------------------\r\n");
        printf("[WARNING] FALL_DETECTED|STATUS=SUSPECTED|TIME=%llu\r\n", osKernelGetTickCount());
        
        
        g_emergency_mode = true;
        g_last_emergency_time = ai_get_current_time();
        g_ai_state = AI_STATE_EMERGENCY;
        
        
        g_latest_assessment.fall_status = HEALTH_STATUS_WARNING;
        g_latest_assessment.overall_status = HEALTH_STATUS_WARNING;
        g_latest_assessment.confidence = 80; 
    }
    
    
    g_latest_assessment.timestamp = ai_get_current_time();
    
    
}


static void ai_print_health_warning(health_assessment_t *result, uint8_t heart_rate, uint8_t spo2, uint8_t systolic, uint8_t diastolic)
{
    
    printf("[AI系统] 整体健康状态: ");
    switch (result->overall_status) {
        case HEALTH_STATUS_NORMAL:
            printf("正常\r\n");
            break;
        case HEALTH_STATUS_ATTENTION:
            printf("需要关注\r\n");
            break;
        case HEALTH_STATUS_WARNING:
            printf("警告\r\n");
            break;
        case HEALTH_STATUS_CRITICAL:
            printf("危急\r\n");
            break;
        default:
            printf("未知\r\n");
            break;
    }
    
    
    if (result->overall_status > HEALTH_STATUS_NORMAL) {
        
        if (result->heart_status == result->overall_status) {
            uint8_t hr_normal_min, hr_normal_max;
            
            
            switch (g_current_patient_type) {
                case PATIENT_TYPE_ELDERLY:
                    hr_normal_min = ELDERLY_PATIENT_HR_NORMAL_MIN;
                    hr_normal_max = ELDERLY_PATIENT_HR_NORMAL_MAX;
                    break;
                case PATIENT_TYPE_ATHLETE:
                    hr_normal_min = ATHLETE_PATIENT_HR_NORMAL_MIN;
                    hr_normal_max = ATHLETE_PATIENT_HR_NORMAL_MAX;
                    break;
                case PATIENT_TYPE_CHILD:
                    hr_normal_min = CHILD_PATIENT_HR_NORMAL_MIN;
                    hr_normal_max = CHILD_PATIENT_HR_NORMAL_MAX;
                    break;
                case PATIENT_TYPE_NORMAL:
                default:
                    hr_normal_min = NORMAL_PATIENT_HR_NORMAL_MIN;
                    hr_normal_max = NORMAL_PATIENT_HR_NORMAL_MAX;
                    break;
            }
            
            
            if (heart_rate < hr_normal_min) {
                switch (result->overall_status) {
                    case HEALTH_STATUS_ATTENTION:
                        printf("[AI系统] 注意：病人心率过低 (%d bpm)\r\n", heart_rate);
                        break;
                    case HEALTH_STATUS_WARNING:
                        printf("[AI系统] 警告：病人心率过低 (%d bpm)\r\n", heart_rate);
                        break;
                    case HEALTH_STATUS_CRITICAL:
                        printf("[AI系统] 危急：病人心率严重过低 (%d bpm)\r\n", heart_rate);
                        break;
                    default:
                        break;
                }
            } else if (heart_rate > hr_normal_max) {
                switch (result->overall_status) {
                    case HEALTH_STATUS_ATTENTION:
                        printf("[AI系统] 注意：病人心率过高 (%d bpm)\r\n", heart_rate);
                        break;
                    case HEALTH_STATUS_WARNING:
                        printf("[AI系统] 警告：病人心率过高 (%d bpm)\r\n", heart_rate);
                        break;
                    case HEALTH_STATUS_CRITICAL:
                        printf("[AI系统] 危急：病人心率严重过高 (%d bpm)\r\n", heart_rate);
                        break;
                    default:
                        break;
                }
            }
        }
        
        
        if (result->blood_status == result->overall_status && spo2 < 100) {  
            uint8_t spo2_normal_min;
            
            
            switch (g_current_patient_type) {
                case PATIENT_TYPE_ELDERLY:
                    spo2_normal_min = ELDERLY_PATIENT_SPO2_NORMAL_MIN;
                    break;
                case PATIENT_TYPE_ATHLETE:
                    spo2_normal_min = ATHLETE_PATIENT_SPO2_NORMAL_MIN;
                    break;
                case PATIENT_TYPE_CHILD:
                    spo2_normal_min = CHILD_PATIENT_SPO2_NORMAL_MIN;
                    break;
                case PATIENT_TYPE_NORMAL:
                default:
                    spo2_normal_min = NORMAL_PATIENT_SPO2_NORMAL_MIN;
                    break;
            }
            
            if (spo2 < spo2_normal_min) {
                switch (result->overall_status) {
                    case HEALTH_STATUS_ATTENTION:
                        printf("[AI系统] 注意：病人血氧偏低 (%d%%)\r\n", spo2);
                        break;
                    case HEALTH_STATUS_WARNING:
                        printf("[AI系统] 警告：病人血氧过低 (%d%%)\r\n", spo2);
                        break;
                    case HEALTH_STATUS_CRITICAL:
                        printf("[AI系统] 危急：病人血氧严重过低 (%d%%)\r\n", spo2);
                        break;
                    default:
                        break;
                }
            }
        }
        
        
        if (result->blood_status == result->overall_status && systolic > 0 && diastolic > 0) {  
            uint8_t sys_normal_min, sys_normal_max, dia_normal_min, dia_normal_max;
            
            
            switch (g_current_patient_type) {
                case PATIENT_TYPE_ELDERLY:
                    sys_normal_min = ELDERLY_PATIENT_SYS_NORMAL_MIN;
                    sys_normal_max = ELDERLY_PATIENT_SYS_NORMAL_MAX;
                    dia_normal_min = ELDERLY_PATIENT_DIA_NORMAL_MIN;
                    dia_normal_max = ELDERLY_PATIENT_DIA_NORMAL_MAX;
                    break;
                case PATIENT_TYPE_ATHLETE:
                    sys_normal_min = ATHLETE_PATIENT_SYS_NORMAL_MIN;
                    sys_normal_max = ATHLETE_PATIENT_SYS_NORMAL_MAX;
                    dia_normal_min = ATHLETE_PATIENT_DIA_NORMAL_MIN;
                    dia_normal_max = ATHLETE_PATIENT_DIA_NORMAL_MAX;
                    break;
                case PATIENT_TYPE_CHILD:
                    sys_normal_min = CHILD_PATIENT_SYS_NORMAL_MIN;
                    sys_normal_max = CHILD_PATIENT_SYS_NORMAL_MAX;
                    dia_normal_min = CHILD_PATIENT_DIA_NORMAL_MIN;
                    dia_normal_max = CHILD_PATIENT_DIA_NORMAL_MAX;
                    break;
                case PATIENT_TYPE_NORMAL:
                default:
                    sys_normal_min = NORMAL_PATIENT_SYS_NORMAL_MIN;
                    sys_normal_max = NORMAL_PATIENT_SYS_NORMAL_MAX;
                    dia_normal_min = NORMAL_PATIENT_DIA_NORMAL_MIN;
                    dia_normal_max = NORMAL_PATIENT_DIA_NORMAL_MAX;
                    break;
            }
            
            
            if (systolic < sys_normal_min) {
                switch (result->overall_status) {
                    case HEALTH_STATUS_ATTENTION:
                        printf("[AI系统] 注意：病人收缩压过低 (%d mmHg)\r\n", systolic);
                        break;
                    case HEALTH_STATUS_WARNING:
                        printf("[AI系统] 警告：病人收缩压过低 (%d mmHg)\r\n", systolic);
                        break;
                    case HEALTH_STATUS_CRITICAL:
                        printf("[AI系统] 危急：病人收缩压严重过低 (%d mmHg)\r\n", systolic);
                        break;
                    default:
                        break;
                }
            } else if (systolic > sys_normal_max) {
                switch (result->overall_status) {
                    case HEALTH_STATUS_ATTENTION:
                        printf("[AI系统] 注意：病人收缩压过高 (%d mmHg)\r\n", systolic);
                        break;
                    case HEALTH_STATUS_WARNING:
                        printf("[AI系统] 警告：病人收缩压过高 (%d mmHg)\r\n", systolic);
                        break;
                    case HEALTH_STATUS_CRITICAL:
                        printf("[AI系统] 危急：病人收缩压严重过高 (%d mmHg)\r\n", systolic);
                        break;
                    default:
                        break;
                }
            }
            
            if (diastolic < dia_normal_min) {
                switch (result->overall_status) {
                    case HEALTH_STATUS_ATTENTION:
                        printf("[AI系统] 注意：病人舒张压过低 (%d mmHg)\r\n", diastolic);
                        break;
                    case HEALTH_STATUS_WARNING:
                        printf("[AI系统] 警告：病人舒张压过低 (%d mmHg)\r\n", diastolic);
                        break;
                    case HEALTH_STATUS_CRITICAL:
                        printf("[AI系统] 危急：病人舒张压严重过低 (%d mmHg)\r\n", diastolic);
                        break;
                    default:
                        break;
                }
            } else if (diastolic > dia_normal_max) {
                switch (result->overall_status) {
                    case HEALTH_STATUS_ATTENTION:
                        printf("[AI系统] 注意：病人舒张压过高 (%d mmHg)\r\n", diastolic);
                        break;
                    case HEALTH_STATUS_WARNING:
                        printf("[AI系统] 警告：病人舒张压过高 (%d mmHg)\r\n", diastolic);
                        break;
                    case HEALTH_STATUS_CRITICAL:
                        printf("[AI系统] 危急：病人舒张压严重过高 (%d mmHg)\r\n", diastolic);
                        break;
                    default:
                        break;
                }
            }
        }
        
        
        if (result->fall_status == result->overall_status) {
            switch (result->fall_status) {
                case HEALTH_STATUS_ATTENTION:
                    printf("[AI系统] 注意：检测到病人可能跌倒\r\n");
                    break;
                case HEALTH_STATUS_WARNING:
                    printf("[AI系统] 警告：检测到病人疑似跌倒\r\n");
                    break;
                case HEALTH_STATUS_CRITICAL:
                    printf("[AI系统] 危急：确认病人已跌倒，需立即处理\r\n");
                    break;
                default:
                    break;
            }
        }
    }
} 