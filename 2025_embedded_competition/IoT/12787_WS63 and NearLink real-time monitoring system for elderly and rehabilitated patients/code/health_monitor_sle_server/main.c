#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "soc_osal.h"
#include "securec.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "../health_monitor/hal_bsp_oled/hal_bsp_ssd1306.h"
#include "../health_monitor/hal_bsp_max30102/hal_bsp_max30102.h"
#include "../health_monitor/hal_bsp_mk0805/mk0805.h"
#include "../health_monitor/hal_bsp_imu660ra/hal_bsp_imu660ra.h"
#include "sle_server.h"
#include "sle_errcode.h"


#define TASK_STACK_SIZE  0x2000    
#define DISPLAY_UPDATE_INTERVAL 200 
#define MK0805_REQUEST_INTERVAL 10000 
#define IMU660RA_READ_INTERVAL 20 
#define MAX30102_INIT_MAX_RETRIES 3 
#define MK0805_INIT_MAX_RETRIES 3 
#define IMU660RA_INIT_MAX_RETRIES 3 
#define SLE_REPORT_INTERVAL 5000 
#define DATA_BUF_LEN 64   


typedef enum {
    HEALTH_DATA = 0x01,
    DEBUG_DATA = 0x02
} data_type_t;


static osThreadId_t g_display_task_id = NULL;   
static bool g_max30102_initialized = false;     
static bool g_mk0805_initialized = false;       
static bool g_imu660ra_initialized = false;     
static mk0805_data_t g_mk0805_data = {0};       
static bool g_mk0805_data_valid = false;        
static uint8_t g_spo2_value = 0;                
static uint32_t g_last_mk0805_request_time = 0; 
static uint32_t g_last_sle_report_time = 0;     
static uint32_t g_last_imu660ra_read_time = 0;  


static imu660ra_data_t g_imu660ra_data = {0};   
static fall_detection_t g_fall_detector = {0};  
static filtered_imu_data_t g_filtered_data = {0}; 
static uint32_t g_sample_count = 0;             
static bool g_fall_detection_enabled = false;   


static fall_detection_state_t g_last_fall_state = FALL_STATE_NORMAL;  
static uint8_t g_last_fall_count = 0;           


#define SENSOR_RETRY_DELAY 1000     


#define HEALTH_DATA 0x01 


static uint8_t g_max30102_retry_count = 0;  
static uint8_t g_mk0805_retry_count = 0;    
static uint8_t g_imu660ra_retry_count = 0;  


static void Health_DisplayTask(void);
static void MAX30102_DataCallback(uint8_t spo2_value);
static void MK0805_DataCallback(mk0805_data_t *data);
static void Health_UpdateDisplay(void);
static void Health_ReportToSleClient(void);
static bool Health_InitMAX30102WithRetry(void);
static bool Health_InitMK0805WithRetry(void);
static bool Health_InitIMU660RAWithRetry(void);
static void Health_ProcessIMU660RA(void);
static const char* Health_GetFallStateString(fall_detection_state_t state);


static bool Health_InitMAX30102WithRetry(void)
{
    for (g_max30102_retry_count = 0; g_max30102_retry_count < MAX30102_INIT_MAX_RETRIES; g_max30102_retry_count++) {
        printf("尝试初始化MAX30102，第%d次...\r\n", g_max30102_retry_count + 1);
        
        if (MAX30102_Init(MAX30102_DataCallback) == 0) {
            printf("MAX30102初始化成功！\r\n");
            g_max30102_initialized = true;
            return true;
        }
        
        printf("MAX30102初始化失败，%d秒后重试...\r\n", SENSOR_RETRY_DELAY / 1000);
        osDelay(SENSOR_RETRY_DELAY);
    }
    
    printf("MAX30102初始化失败，已达到最大重试次数(%d)\r\n", MAX30102_INIT_MAX_RETRIES);
    g_max30102_initialized = false;
    return false;
}


static bool Health_InitMK0805WithRetry(void)
{
    for (g_mk0805_retry_count = 0; g_mk0805_retry_count < MK0805_INIT_MAX_RETRIES; g_mk0805_retry_count++) {
        printf("尝试初始化MK0805，第%d次...\r\n", g_mk0805_retry_count + 1);
        
        if (mk0805_init() == ERRCODE_SUCC) {
            printf("MK0805初始化成功！\r\n");
            
            mk0805_register_data_callback(MK0805_DataCallback);
            g_mk0805_initialized = true;
            return true;
        }
        
        printf("MK0805初始化失败，%d秒后重试...\r\n", SENSOR_RETRY_DELAY / 1000);
        osDelay(SENSOR_RETRY_DELAY);
    }
    
    printf("MK0805初始化失败，已达到最大重试次数(%d)\r\n", MK0805_INIT_MAX_RETRIES);
    g_mk0805_initialized = false;
    return false;
}


static bool Health_InitIMU660RAWithRetry(void)
{
    for (g_imu660ra_retry_count = 0; g_imu660ra_retry_count < IMU660RA_INIT_MAX_RETRIES; g_imu660ra_retry_count++) {
        printf("尝试初始化IMU660RA，第%d次...\r\n", g_imu660ra_retry_count + 1);
        
        if (IMU660RA_Init() == ERRCODE_SUCC) {
            printf("IMU660RA初始化成功！\r\n");
            
            FallDetection_Init(&g_fall_detector);
            g_imu660ra_initialized = true;
            g_fall_detection_enabled = true;
            printf("跌倒检测器初始化完成！\r\n");
            return true;
        }
        
        printf("IMU660RA初始化失败，%d秒后重试...\r\n", SENSOR_RETRY_DELAY / 1000);
        osDelay(SENSOR_RETRY_DELAY);
    }
    
    printf("IMU660RA初始化失败，已达到最大重试次数(%d)\r\n", IMU660RA_INIT_MAX_RETRIES);
    g_imu660ra_initialized = false;
    g_fall_detection_enabled = false;
    return false;
}


static void Health_ProcessIMU660RA(void)
{
    if (!g_imu660ra_initialized || !g_fall_detection_enabled) {
        return;
    }
    
    
    uint32_t result = IMU660RA_GetAllData(&g_imu660ra_data);
    if (result != ERRCODE_SUCC) {
        return;
    }
    
    g_sample_count++;
    
    
    fall_detection_state_t prev_state = g_fall_detector.state;
    uint8_t prev_count = g_fall_detector.fall_confirm_count;
    
    
    bool fall_detected = FallDetection_ProcessData(&g_fall_detector, &g_imu660ra_data, &g_filtered_data);
    
    
    printf("原始数据 - 加速度: X=%d, Y=%d, Z=%d\r\n", 
           g_imu660ra_data.acc_x, g_imu660ra_data.acc_y, g_imu660ra_data.acc_z);
    
    
    printf("滤波数据 - 加速度(mg): X=%d, Y=%d, Z=%d\r\n", 
           (int)(g_filtered_data.acc_x * 1000),
           (int)(g_filtered_data.acc_y * 1000), 
           (int)(g_filtered_data.acc_z * 1000));
    printf("滤波数据 - 陀螺仪(0.1°/s): X=%d, Y=%d, Z=%d\r\n", 
           (int)(g_filtered_data.gyro_x * 10),
           (int)(g_filtered_data.gyro_y * 10), 
           (int)(g_filtered_data.gyro_z * 10));
    printf("跌倒指标 - SVM: %d mg, 角速度幅值: %d (0.1°/s)\r\n", 
           (int)(g_filtered_data.svm * 1000), (int)(g_filtered_data.omega * 10));
    printf("跌倒检测状态: %s (确认计数: %d/2)\r\n",
           Health_GetFallStateString(g_fall_detector.state), g_fall_detector.fall_confirm_count);
    
    
    bool should_send_immediately = false;
    
    
    if (prev_state != g_fall_detector.state || prev_count != g_fall_detector.fall_confirm_count) {
        printf("跌倒状态变化检测: 从 %s(%d) -> %s(%d)\r\n",
               Health_GetFallStateString(prev_state), prev_count,
               Health_GetFallStateString(g_fall_detector.state), g_fall_detector.fall_confirm_count);
        
        
        
        if (prev_state == FALL_STATE_NORMAL && 
            g_fall_detector.state == FALL_STATE_POTENTIAL && 
            g_fall_detector.fall_confirm_count == 1) {
            should_send_immediately = true;
            printf("*** 检测到潜在跌倒，立即发送数据包给客户端 ***\r\n");
        }
        
        
        if (prev_state == FALL_STATE_POTENTIAL && 
            g_fall_detector.state == FALL_STATE_CONFIRMED) {
            should_send_immediately = true;
            printf("*** 确认跌倒事件，立即发送数据包给客户端 ***\r\n");
        }
        
        
        if (prev_state == FALL_STATE_POTENTIAL && 
            g_fall_detector.state == FALL_STATE_POTENTIAL && 
            prev_count == 1 && g_fall_detector.fall_confirm_count == 2) {
            should_send_immediately = true;
            printf("*** 潜在跌倒确认计数增加到2，立即发送数据包给客户端 ***\r\n");
        }
    }
    
    
    if (should_send_immediately) {
        printf("立即发送跌倒状态变化数据包...\r\n");
        Health_ReportToSleClient();
    }
    
    
    g_last_fall_state = g_fall_detector.state;
    g_last_fall_count = g_fall_detector.fall_confirm_count;
    
    
    if (fall_detected) {
        printf("*** 警告：检测到跌倒事件！请立即检查用户状态！***\r\n");
    }
}


static const char* Health_GetFallStateString(fall_detection_state_t state)
{
    switch (state) {
        case FALL_STATE_NORMAL:
            return "正常状态";
        case FALL_STATE_POTENTIAL:
            return "潜在跌倒";
        case FALL_STATE_CONFIRMED:
            return "确认跌倒";
        default:
            return "未知状态";
    }
}


static void MAX30102_DataCallback(uint8_t spo2_value)
{
    
    if (spo2_value > 0 && spo2_value <= 100) {
        
        g_spo2_value = spo2_value;
        printf("SpO2: %d%% (有效数据)\r\n", spo2_value);
    } else {
        printf("SpO2: %d%% (无效数据，可能信号质量差)\r\n", spo2_value);
        
    }
}


static void MK0805_DataCallback(mk0805_data_t *data)
{
    if (data == NULL) {
        return;
    }
    
    
    if (data->systolic > 0 && data->diastolic > 0 && data->heartRate > 0) {
        
        g_mk0805_data = *data;
        g_mk0805_data_valid = true;
        
        printf("收到有效血压心率数据：收缩压: %d, 舒张压: %d, 心率: %d\r\n", 
            data->systolic, data->diastolic, data->heartRate);
    } else {
        printf("收到无效血压心率数据：收缩压: %d, 舒张压: %d, 心率: %d\r\n", 
            data->systolic, data->diastolic, data->heartRate);
    }
}


static void Health_ReportToSleClient(void)
{
    
    if (!sle_client_is_connected()) {
        printf("[%s] 无法发送数据: 客户端未连接\r\n", __FUNCTION__);
        return;
    }
    
    
    uint16_t conn_id = get_connect_id();
    printf("[%s] 准备发送健康数据，连接ID=0x%04X\r\n", __FUNCTION__, conn_id);
    
    msg_data_t msg_data = {0};
    uint8_t *data = NULL;
    
    
    data = (uint8_t *)osal_vmalloc(DATA_BUF_LEN);
    if (data == NULL) {
        printf("[%s] 内存分配失败，无法发送健康数据!\r\n", __FUNCTION__);
        return;
    }
    
    memset_s(data, DATA_BUF_LEN, 0, DATA_BUF_LEN);

    
    data[0] = 0x55;            
    data[1] = 0x01;            
    data[2] = g_mk0805_data.heartRate;    
    data[3] = g_spo2_value;               
    data[4] = g_mk0805_data.systolic;     
    data[5] = g_mk0805_data.diastolic;    
    
    
    if (g_imu660ra_initialized && g_fall_detection_enabled) {
        
        int16_t acc_x = (int16_t)(g_filtered_data.acc_x * 1000);
        int16_t acc_y = (int16_t)(g_filtered_data.acc_y * 1000);
        int16_t acc_z = (int16_t)(g_filtered_data.acc_z * 1000);
        
        // 角速度数据 (0.1°/s) - 使用2字节存储
        int16_t gyro_x = (int16_t)(g_filtered_data.gyro_x * 10);
        int16_t gyro_y = (int16_t)(g_filtered_data.gyro_y * 10);
        int16_t gyro_z = (int16_t)(g_filtered_data.gyro_z * 10);
        
        
        uint16_t svm = (uint16_t)(g_filtered_data.svm * 1000);
        uint16_t omega = (uint16_t)(g_filtered_data.omega * 10);
        
        
        uint8_t fall_state = (uint8_t)g_fall_detector.state;
        uint8_t fall_count = (uint8_t)g_fall_detector.fall_confirm_count;
        
        
        data[6] = (acc_x >> 8) & 0xFF;    
        data[7] = acc_x & 0xFF;           
        data[8] = (acc_y >> 8) & 0xFF;    
        data[9] = acc_y & 0xFF;           
        data[10] = (acc_z >> 8) & 0xFF;   
        data[11] = acc_z & 0xFF;          
        
        data[12] = (gyro_x >> 8) & 0xFF;  
        data[13] = gyro_x & 0xFF;         
        data[14] = (gyro_y >> 8) & 0xFF;  
        data[15] = gyro_y & 0xFF;         
        data[16] = (gyro_z >> 8) & 0xFF;  
        data[17] = gyro_z & 0xFF;         
        
        data[18] = (svm >> 8) & 0xFF;     
        data[19] = svm & 0xFF;            
        data[20] = (omega >> 8) & 0xFF;   
        data[21] = omega & 0xFF;          
        
        data[22] = fall_state;            
        data[23] = fall_count;            
        data[24] = 0xAA;                  
        
        msg_data.value_len = 25;          
        
        
        printf("[%s] 健康数据: 心率=%d bpm, 血氧=%d%%, 血压=%d/%d mmHg\r\n",
               __FUNCTION__, data[2], data[3], data[4], data[5]);
        printf("[%s] IMU数据: 加速度(mg)=(%d,%d,%d), 陀螺仪(0.1°/s)=(%d,%d,%d)\r\n",
               __FUNCTION__, acc_x, acc_y, acc_z, gyro_x, gyro_y, gyro_z);
        printf("[%s] 跌倒数据: SVM=%d mg, 角速度幅值=%d (0.1°/s), 状态=%s, 计数=%d\r\n",
               __FUNCTION__, svm, omega, Health_GetFallStateString(fall_state), fall_count);
        printf("[%s] 跌倒检测状态: %s (确认计数: %d/2)\r\n",
               __FUNCTION__, Health_GetFallStateString(fall_state), fall_count);
    } else {
        data[6] = 0xAA;            
        msg_data.value_len = 7;    
        
        
        printf("[%s] 健康数据: 心率=%d bpm, 血氧=%d%%, 血压=%d/%d mmHg (无IMU数据)\r\n",
               __FUNCTION__, data[2], data[3], data[4], data[5]);
    }
    
    
    msg_data.value = data;
    
    
    sle_server_print_status();
    
    
    errcode_t ret = sle_server_send_report_by_handle(msg_data);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 发送健康数据失败: 0x%x\r\n", __FUNCTION__, ret);
    } else {
        printf("[%s] 发送健康数据成功!\r\n", __FUNCTION__);
    }
    
    
    if (data != NULL) {
        osal_vfree(data);
    }
}


static void Health_UpdateDisplay(void)
{
    char display_buffer[64] = {0};
    static bool first_display = true;
    
    
    printf("MK0805数据状态：有效=%d, 收缩压=%d, 舒张压=%d, 心率=%d\r\n", 
           g_mk0805_data_valid, g_mk0805_data.systolic, g_mk0805_data.diastolic, g_mk0805_data.heartRate);
    
    
    printf("SpO2: %d%%", g_spo2_value);
    
    
    if (g_imu660ra_initialized && g_fall_detection_enabled) {
        printf("滤波数据 - 加速度(mg): X=%d, Y=%d, Z=%d\r\n", 
               (int)(g_filtered_data.acc_x * 1000),
               (int)(g_filtered_data.acc_y * 1000), 
               (int)(g_filtered_data.acc_z * 1000));
        printf("滤波数据 - 陀螺仪(0.1°/s): X=%d, Y=%d, Z=%d\r\n", 
               (int)(g_filtered_data.gyro_x * 10),
               (int)(g_filtered_data.gyro_y * 10), 
               (int)(g_filtered_data.gyro_z * 10));
        printf("跌倒指标 - SVM: %d mg, 角速度幅值: %d (0.1°/s)\r\n", 
               (int)(g_filtered_data.svm * 1000), (int)(g_filtered_data.omega * 10));
        printf("跌倒检测状态: %s (确认计数: %d/2)\r\n",
               Health_GetFallStateString(g_fall_detector.state), g_fall_detector.fall_confirm_count);
    } else {
        printf("\r\n");
    }
    
    
    if (first_display) {
        
        ssd1306_cls();
        
        
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_0, " Health Monitor ", TEXT_SIZE_16);
        first_display = false;
    }
    
    
    
    
    memset_s(display_buffer, sizeof(display_buffer), 0, sizeof(display_buffer));
    if (g_mk0805_data_valid && g_mk0805_initialized) {
        if (sprintf_s(display_buffer, sizeof(display_buffer), "HR: %3d     bpm", g_mk0805_data.heartRate) > 0) {
            ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, display_buffer, TEXT_SIZE_16);
        }
    } else if (!g_mk0805_initialized) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, "HR: ERR     bpm", TEXT_SIZE_16);
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, "HR: ---     bpm", TEXT_SIZE_16);
    }
    
    
    memset_s(display_buffer, sizeof(display_buffer), 0, sizeof(display_buffer));
    if (g_mk0805_data_valid && g_mk0805_initialized) {
        if (sprintf_s(display_buffer, sizeof(display_buffer), "BP:%3d/%3d mmHg", 
                     g_mk0805_data.systolic, g_mk0805_data.diastolic) > 0) {
            ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, display_buffer, TEXT_SIZE_16);
        }
    } else if (!g_mk0805_initialized) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, "BP:ERR/ERR mmHg", TEXT_SIZE_16);
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, "BP:---/--- mmHg", TEXT_SIZE_16);
    }
    
    
    memset_s(display_buffer, sizeof(display_buffer), 0, sizeof(display_buffer));
    if (g_spo2_value > 0 && g_max30102_initialized) {
        if (sprintf_s(display_buffer, sizeof(display_buffer), "SpO2:%3d%%      ", g_spo2_value) > 0) {
            ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, display_buffer, TEXT_SIZE_16);
        }
    } else if (!g_max30102_initialized) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, "SpO2:ERR%      ", TEXT_SIZE_16);
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, "SpO2:---%      ", TEXT_SIZE_16);
    }
    
    
    if (sle_client_is_connected()) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 120, OLED_TEXT16_LINE_0, "*", TEXT_SIZE_16);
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
    
    
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " Init MAX30102...", TEXT_SIZE_16);
    if (!Health_InitMAX30102WithRetry()) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " SpO2 Init Error ", TEXT_SIZE_16);
        osDelay(3000);
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " SpO2 Init OK    ", TEXT_SIZE_16);
        osDelay(1000);
    }
    
    
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " Init MK0805...  ", TEXT_SIZE_16);
    
    
    osDelay(1000);
    
    if (!Health_InitMK0805WithRetry()) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " BP Init Error   ", TEXT_SIZE_16);
        osDelay(3000);
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " BP Init OK      ", TEXT_SIZE_16);
        osDelay(1000);
    }
    
    
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " Init IMU660RA...", TEXT_SIZE_16);
    
    
    osDelay(500);
    
    if (!Health_InitIMU660RAWithRetry()) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " IMU Init Error  ", TEXT_SIZE_16);
        osDelay(3000);
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " IMU Init OK     ", TEXT_SIZE_16);
        osDelay(1000);
    }
    
    
    
    
    printf("初始化星闪服务器...\r\n");
    if (sle_server_init() != ERRCODE_SUCC) {
        printf("星闪服务器初始化失败!\r\n");
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, " SLE Init Error  ", TEXT_SIZE_16);
        osDelay(3000);
    } else {
        printf("星闪服务器初始化成功!\r\n");
        
        sle_server_print_status();
    }
    
    
    current_time = osKernelGetTickCount();
    printf("发送第一次MK0805数据请求...\r\n");
    mk0805_request_data();
    g_last_mk0805_request_time = current_time;
    g_last_sle_report_time = current_time;
    
    printf("初始化完成，开始监测!\r\n");
    
    
    while (1) {
        current_time = osKernelGetTickCount();
        
        
        if (current_time - g_last_mk0805_request_time >= MK0805_REQUEST_INTERVAL) {
            printf("请求MK0805数据...\r\n");
            mk0805_request_data();
            g_last_mk0805_request_time = current_time;
        }
        
        
        if (g_imu660ra_initialized && 
            current_time - g_last_imu660ra_read_time >= IMU660RA_READ_INTERVAL) {
            Health_ProcessIMU660RA();
            g_last_imu660ra_read_time = current_time;
        }
        
        
        if (current_time - last_spo2_read_time >= 500) {
            if (MAX30102_ReadRawData(&red_data, &ir_data) == ERRCODE_SUCC) {
                
                if (MAX30102_CalculateSPO2(red_data, ir_data, &spo2_data) == ERRCODE_SUCC) {
                    if (spo2_data.is_valid) {
                        g_spo2_value = spo2_data.spo2_value;
                        printf("血氧更新: %d%%\r\n", g_spo2_value);
                    }
                }
            }
            last_spo2_read_time = current_time;
        }
        
        
        if (current_time - last_spo2_report_time >= 5000) {
            printf("当前血氧状态: 原始数据 - Red: %u, IR: %u\r\n", red_data, ir_data);
            printf("血氧值: %d%%, 数据有效: %s\r\n", 
                   g_spo2_value, 
                   g_spo2_value > 0 ? "是" : "否");
            
            last_spo2_report_time = current_time;
        }
        
        
        if (current_time - g_last_sle_report_time >= SLE_REPORT_INTERVAL) {
            
            if ((current_time / 10000) != (g_last_sle_report_time / 10000)) {
                sle_server_print_status();
            }
            
            Health_ReportToSleClient();
            g_last_sle_report_time = current_time;
        }
        
        
        Health_UpdateDisplay();
        
        
        osDelay(DISPLAY_UPDATE_INTERVAL);
    }
}


static void health_monitor_sle_server_demo(void)
{
    printf("启动健康监测与星闪服务器系统!\r\n");
    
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

app_run(health_monitor_sle_server_demo);