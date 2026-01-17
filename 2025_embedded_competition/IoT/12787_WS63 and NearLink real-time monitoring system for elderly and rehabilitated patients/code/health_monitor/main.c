

#include <stdio.h>
#include <string.h>
#include "soc_osal.h"
#include "securec.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "hal_bsp_oled/hal_bsp_ssd1306.h"
#include "hal_bsp_max30102/hal_bsp_max30102.h"
#include "hal_bsp_mk0805/mk0805.h"
#include "hal_bsp_imu660ra/hal_bsp_imu660ra.h"


#define TASK_STACK_SIZE 0x2000
#define DISPLAY_UPDATE_INTERVAL 500 
#define MK0805_REQUEST_INTERVAL 1000 
#define IMU660RA_READ_INTERVAL 20 


static osThreadId_t g_display_task_id = NULL; 
static uint8_t g_spo2_value = 0; 
static mk0805_data_t g_mk0805_data = {0}; 
static uint32_t g_last_mk0805_request_time = 0; 
static bool g_mk0805_data_valid = false; 
static bool g_imu660ra_initialized = false; 
static imu660ra_data_t g_imu660ra_data = {0}; 
static uint32_t g_last_imu660ra_read_time = 0; 


static fall_detection_t g_fall_detector = {0}; 
static filtered_imu_data_t g_filtered_data = {0}; 
static uint32_t g_sample_count = 0; 
static bool g_fall_detection_enabled = false; 


static void Health_DisplayTask(void);
static void MAX30102_DataCallback(uint8_t spo2_value);
static void MK0805_DataCallback(mk0805_data_t *data);
static void Health_UpdateDisplay(void);


static void MAX30102_DataCallback(uint8_t spo2_value)
{
    
    g_spo2_value = spo2_value;
    printf("SpO2: %d%%\r\n", spo2_value);
}


static void MK0805_DataCallback(mk0805_data_t *data)
{
    if (data == NULL) {
        return;
    }
    
    
    if (data->systolic >= 60 && data->systolic <= 200 && 
        data->diastolic >= 40 && data->diastolic <= 160 && 
        data->heartRate >= 40 && data->heartRate <= 180) {
        
        
        g_mk0805_data = *data;
        g_mk0805_data_valid = true;
        
        printf("收到有效血压心率数据：收缩压: %d, 舒张压: %d, 心率: %d\r\n", 
            data->systolic, data->diastolic, data->heartRate);
    } else {
        printf("收到无效血压心率数据：收缩压: %d, 舒张压: %d, 心率: %d\r\n", 
            data->systolic, data->diastolic, data->heartRate);
    }
}


static void Health_UpdateDisplay(void)
{
    char display_buffer[64] = {0};
    static bool first_display = true;
    
    
    printf("MK0805数据状态：有效=%d, 收缩压=%d, 舒张压=%d, 心率=%d\r\n", 
           g_mk0805_data_valid, g_mk0805_data.systolic, g_mk0805_data.diastolic, g_mk0805_data.heartRate);
    printf("SpO2: %d%%", g_spo2_value);
    
    
    if (g_imu660ra_initialized && g_sample_count > 0) {
        
        int32_t acc_x_mg = (int32_t)(g_filtered_data.acc_x * 1000);
        int32_t acc_y_mg = (int32_t)(g_filtered_data.acc_y * 1000);
        int32_t acc_z_mg = (int32_t)(g_filtered_data.acc_z * 1000);
        
        int32_t gyro_x_dps_10 = (int32_t)(g_filtered_data.gyro_x * 10);
        int32_t gyro_y_dps_10 = (int32_t)(g_filtered_data.gyro_y * 10);
        int32_t gyro_z_dps_10 = (int32_t)(g_filtered_data.gyro_z * 10);
        
        
        int32_t svm_mg = (int32_t)(g_filtered_data.svm * 1000);
        int32_t omega_dps_10 = (int32_t)(g_filtered_data.omega * 10);
        
        
        const char* state_str = "未知";
        switch(g_fall_detector.state) {
            case FALL_STATE_NORMAL:
                state_str = "正常";
                break;
            case FALL_STATE_POTENTIAL:
                state_str = "潜在跌倒";
                break;
            case FALL_STATE_CONFIRMED:
                state_str = "确认跌倒";
                break;
        }
        
        
        printf("滤波数据 - 加速度(mg): X=%ld, Y=%ld, Z=%ld", acc_x_mg, acc_y_mg, acc_z_mg);
        printf("滤波数据 - 陀螺仪(0.1°/s): X=%ld, Y=%ld, Z=%ld", gyro_x_dps_10, gyro_y_dps_10, gyro_z_dps_10);
        printf("跌倒指标 - SVM: %ld mg, 角速度幅值: %ld (0.1°/s) ", svm_mg, omega_dps_10);
        printf("跌倒检测状态: %s (确认计数: %d/%d)\r\n", 
               state_str, g_fall_detector.fall_confirm_count, FALL_CONFIRM_COUNT);
    } else {
        printf("\r\n"); 
    }
    
    
    if (first_display) {
        
        ssd1306_cls();
        
        
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_0, " Health Monitor ", TEXT_SIZE_16);
        first_display = false;
    }
    
    
    
    
    memset_s(display_buffer, sizeof(display_buffer), 0, sizeof(display_buffer));
    if (g_mk0805_data_valid) {
        if (sprintf_s(display_buffer, sizeof(display_buffer), "HR: %3d     bpm", g_mk0805_data.heartRate) > 0) {
            ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, display_buffer, TEXT_SIZE_16);
        }
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, "HR: ---     bpm", TEXT_SIZE_16);
    }
    
    
    memset_s(display_buffer, sizeof(display_buffer), 0, sizeof(display_buffer));
    if (g_mk0805_data_valid) {
        if (sprintf_s(display_buffer, sizeof(display_buffer), "BP:%3d/%3d mmHg", 
                     g_mk0805_data.systolic, g_mk0805_data.diastolic) > 0) {
            ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, display_buffer, TEXT_SIZE_16);
        }
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, "BP:---/--- mmHg", TEXT_SIZE_16);
    }
    
    
    memset_s(display_buffer, sizeof(display_buffer), 0, sizeof(display_buffer));
    if (g_spo2_value > 0) {
        if (sprintf_s(display_buffer, sizeof(display_buffer), "SpO2:%3d%%      ", g_spo2_value) > 0) {
            ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, display_buffer, TEXT_SIZE_16);
        }
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, "SpO2:---%      ", TEXT_SIZE_16);
    }
}


static void Health_DisplayTask(void)
{
    uint32_t current_time = osKernelGetTickCount(); 
    uint32_t last_spo2_read_time = 0;  
    uint32_t last_spo2_report_time = 0;
    uint32_t red_data = 0, ir_data = 0;
    max30102_spo2_data_t spo2_data;
    
    printf("初始化设备...\r\n");
    
    
    if (ssd1306_init() != 0) {
        printf("OLED初始化失败!\r\n");
        return;
    }
    printf("OLED初始化成功!\r\n");
    
    
    ssd1306_cls();
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_0, " Health Monitor ", TEXT_SIZE_16);
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, "  Initializing  ", TEXT_SIZE_16);
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, "                ", TEXT_SIZE_16);
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, "  Please wait...", TEXT_SIZE_16);
    
    
    osDelay(500);
    
    
    if (MAX30102_Init(MAX30102_DataCallback) != 0) {
        printf("MAX30102初始化失败!\r\n");
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " SpO2 Init Error ", TEXT_SIZE_16);
        osDelay(3000);
    } else {
        printf("MAX30102初始化成功!\r\n");
    }
    
    
    printf("开始初始化MK0805心率血压模块...\r\n");
    if (mk0805_init() != ERRCODE_SUCC) {
        printf("MK0805初始化失败!\r\n");
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " BP Init Error   ", TEXT_SIZE_16);
        osDelay(3000);
    } else {
        printf("MK0805初始化成功!\r\n");
    }
    
    
    printf("开始初始化IMU660RA传感器...\r\n");
    osDelay(100); 
    
    uint32_t imu_result = hal_imu660ra_init();
    if (imu_result != ERRCODE_SUCC) {
        printf("IMU660RA初始化失败! 错误代码: 0x%x\r\n", imu_result);
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, "IMU Init Error  ", TEXT_SIZE_16);
        osDelay(3000);
        g_imu660ra_initialized = false;
        g_fall_detection_enabled = false;
    } else {
        printf("IMU660RA初始化成功!\r\n");
        g_imu660ra_initialized = true;
        
        
        FallDetection_Init(&g_fall_detector);
        g_fall_detection_enabled = true;
        
        printf("跌倒检测系统初始化完成!\r\n");
        printf("算法参数: SVM阈值=1.5g, CV阈值=0.20, 角速度阈值=150dps\r\n");
        printf("需要连续2次确认才会触发跌倒警报\r\n");
        printf("=================================================\r\n");
        
        
        printf("尝试初次读取IMU660RA数据...\r\n");
        uint32_t read_result = hal_imu660ra_get_data(&g_imu660ra_data);
        if (read_result != ERRCODE_SUCC) {
            printf("初次读取IMU660RA数据失败! 错误代码: 0x%x\r\n", read_result);
        } else {
            printf("初次读取IMU660RA数据成功!\r\n");
        }
        g_last_imu660ra_read_time = current_time;
    }
    
    
    printf("注册MK0805数据回调函数...\r\n");
    mk0805_register_data_callback(MK0805_DataCallback);
    
    
    current_time = osKernelGetTickCount();
    printf("发送第一次MK0805数据请求...\r\n");
    mk0805_request_data();
    g_last_mk0805_request_time = current_time;
    
    printf("初始化完成，开始监测!\r\n");
    
    
    while (1) {
        current_time = osKernelGetTickCount();
        
        
        if (current_time - g_last_mk0805_request_time >= MK0805_REQUEST_INTERVAL) {
            printf("请求MK0805数据...\r\n");
            mk0805_request_data();
            g_last_mk0805_request_time = current_time;
        }
        
        
        if (current_time - last_spo2_read_time >= 200) {
            if (MAX30102_ReadRawData(&red_data, &ir_data) == ERRCODE_SUCC) {
                
                MAX30102_CalculateSPO2(red_data, ir_data, &spo2_data);
            }
            last_spo2_read_time = current_time;
        }
        
        
        if (g_imu660ra_initialized && g_fall_detection_enabled && 
            (current_time - g_last_imu660ra_read_time >= IMU660RA_READ_INTERVAL)) {
            uint32_t result = hal_imu660ra_get_data(&g_imu660ra_data);
            if (result != ERRCODE_SUCC) {
                printf("IMU660RA读取数据失败，错误码: 0x%x\r\n", result);
                
                static uint8_t failure_count = 0;
                if (++failure_count > 5) {
                    printf("IMU660RA连续读取失败，尝试重新初始化...\r\n");
                    if (hal_imu660ra_init() == ERRCODE_SUCC) {
                        printf("IMU660RA重新初始化成功!\r\n");
                        FallDetection_Init(&g_fall_detector); 
                        failure_count = 0;
                    } else {
                        printf("IMU660RA重新初始化失败!\r\n");
                    }
                }
            } else {
                
                static uint8_t failure_count = 0;
                if (failure_count > 0) {
                    printf("IMU660RA读取恢复正常，重置失败计数\r\n");
                    failure_count = 0;
                }
                
                
                g_sample_count++;
                
                
                bool fall_detected = FallDetection_ProcessData(&g_fall_detector, &g_imu660ra_data, &g_filtered_data);
                
                
                if (fall_detected) {
                    printf("\n🚨🚨🚨 跌倒警报! 🚨🚨🚨\r\n");
                    printf("检测到跌倒事件！请立即检查用户状态！\r\n");
                    printf("时间: 样本 #%lu\r\n", g_sample_count);
                    printf("SVM值: %ld mg\r\n", (int32_t)(g_filtered_data.svm * 1000));
                    printf("角速度: %ld (0.1°/s)\r\n", (int32_t)(g_filtered_data.omega * 10));
                    printf("🚨🚨🚨🚨🚨🚨🚨🚨🚨🚨🚨🚨\r\n\n");
                    
                    
                    
                }
            }
            g_last_imu660ra_read_time = current_time;
        }
        
        
        if (current_time - last_spo2_report_time >= 5000) {
            printf("\n================== 健康监测状态报告 ==================\r\n");
            
            
            printf("血氧状态: 原始数据 - Red: %u, IR: %u\r\n", red_data, ir_data);
            printf("血氧值: %d%%, 数据有效: %s\r\n", 
                   spo2_data.spo2_value, 
                   spo2_data.spo2_value > 0 ? "是" : "否");
            
            
            if (g_mk0805_data.systolic > 0) {
                printf("血压: %d/%d mmHg, 心率: %d BPM\r\n", 
                       g_mk0805_data.systolic, g_mk0805_data.diastolic, g_mk0805_data.heartRate);
            } else {
                printf("血压: 未测量或正在测量中\r\n");
            }
            
            
            if (g_imu660ra_initialized && g_sample_count > 0) {
                printf("运动传感器 (样本 #%lu):\r\n", g_sample_count);
                
                
                printf("  原始数据 - 加速度: X=%d, Y=%d, Z=%d\r\n", 
                       g_imu660ra_data.acc_x, g_imu660ra_data.acc_y, g_imu660ra_data.acc_z);
                printf("  原始数据 - 陀螺仪: X=%d, Y=%d, Z=%d\r\n", 
                       g_imu660ra_data.gyro_x, g_imu660ra_data.gyro_y, g_imu660ra_data.gyro_z);
                
                
                int32_t acc_x_mg = (int32_t)(g_filtered_data.acc_x * 1000);
                int32_t acc_y_mg = (int32_t)(g_filtered_data.acc_y * 1000);
                int32_t acc_z_mg = (int32_t)(g_filtered_data.acc_z * 1000);
                printf("  滤波数据 - 加速度(mg): X=%ld, Y=%ld, Z=%ld\r\n", 
                       acc_x_mg, acc_y_mg, acc_z_mg);
                
                int32_t gyro_x_dps_10 = (int32_t)(g_filtered_data.gyro_x * 10);
                int32_t gyro_y_dps_10 = (int32_t)(g_filtered_data.gyro_y * 10);
                int32_t gyro_z_dps_10 = (int32_t)(g_filtered_data.gyro_z * 10);
                printf("  滤波数据 - 陀螺仪(0.1°/s): X=%ld, Y=%ld, Z=%ld\r\n", 
                       gyro_x_dps_10, gyro_y_dps_10, gyro_z_dps_10);
                
                
                int32_t svm_mg = (int32_t)(g_filtered_data.svm * 1000);
                int32_t omega_dps_10 = (int32_t)(g_filtered_data.omega * 10);
                printf("  跌倒指标 - SVM: %ld mg, 角速度幅值: %ld (0.1°/s)\r\n", 
                       svm_mg, omega_dps_10);
                
                
                const char* state_str = "未知";
                switch(g_fall_detector.state) {
                    case FALL_STATE_NORMAL:
                        state_str = "正常";
                        break;
                    case FALL_STATE_POTENTIAL:
                        state_str = "潜在跌倒";
                        break;
                    case FALL_STATE_CONFIRMED:
                        state_str = "确认跌倒";
                        break;
                }
                printf("跌倒检测状态: %s (确认计数: %d/%d)\r\n", 
                       state_str, g_fall_detector.fall_confirm_count, FALL_CONFIRM_COUNT);
            } else {
                printf("运动传感器: 未初始化或无数据\r\n");
            }
            
            printf("================== 报告结束 ==================\r\n\n");
            
            last_spo2_report_time = current_time;
        }
        
        
        Health_UpdateDisplay();
        
        
        osDelay(DISPLAY_UPDATE_INTERVAL);
    }
}


static void health_monitor_demo(void)
{
    printf("启动健康监测系统!\r\n");
    
    osThreadAttr_t attr;
    attr.name = "DisplayTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASK_STACK_SIZE;
    attr.priority = osPriorityNormal;
    
    
    g_display_task_id = osThreadNew((osThreadFunc_t)Health_DisplayTask, NULL, &attr);
    if (g_display_task_id != NULL) {
        printf("ID = %d, 创建显示任务成功!\r\n", g_display_task_id);
    } else {
        printf("创建显示任务失败!\r\n");
    }
}

app_run(health_monitor_demo);