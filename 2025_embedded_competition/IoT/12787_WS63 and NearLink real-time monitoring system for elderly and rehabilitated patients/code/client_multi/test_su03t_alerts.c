

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "cmsis_os2.h"
#include "su03t_uart.h"
#include "sle_client.h"


#define TEST_TASK_STACK_SIZE 0x1000
#define TEST_TASK_PRIORITY   20

static osThreadId_t g_test_task_id = NULL;


static health_data_t test_abnormal_data[] = {
    
    {0x55, 0x01, 80, 95, 200, 120, 0xAA, FALL_STATE_NORMAL},  
    {0x55, 0x01, 80, 95, 50, 30, 0xAA, FALL_STATE_NORMAL},    
    
    
    {0x55, 0x01, 150, 95, 120, 80, 0xAA, FALL_STATE_NORMAL},  
    {0x55, 0x01, 30, 95, 120, 80, 0xAA, FALL_STATE_NORMAL},   
    
    
    {0x55, 0x01, 80, 80, 120, 80, 0xAA, FALL_STATE_NORMAL},   
    
    
    {0x55, 0x01, 160, 80, 200, 120, 0xAA, FALL_STATE_NORMAL}, 
};

#define TEST_DATA_COUNT (sizeof(test_abnormal_data) / sizeof(test_abnormal_data[0]))


static void test_su03t_alerts_task(void *argument)
{
    (void)argument;
    
    printf("\r\n========================================\r\n");
    printf("       SU-03T 异常播报功能测试\r\n");
    printf("========================================\r\n");
    
    
    printf("等待系统稳定，5秒后开始测试...\r\n");
    osDelay(5000);
    
    printf("开始SU-03T异常播报功能测试...\r\n");
    printf("测试将模拟各种异常健康数据，观察SU-03T播报行为\r\n\r\n");
    
    for (size_t i = 0; i < TEST_DATA_COUNT; i++) {
        printf("测试用例 %zu/%zu:\r\n", i + 1, TEST_DATA_COUNT);
        printf("  心率: %d bpm, 血氧: %d%%, 血压: %d/%d mmHg\r\n",
               test_abnormal_data[i].heart_rate,
               test_abnormal_data[i].spo2,
               test_abnormal_data[i].systolic,
               test_abnormal_data[i].diastolic);
        
        
        bool bp_abnormal = (test_abnormal_data[i].systolic < 60 || test_abnormal_data[i].systolic > 180 ||
                           test_abnormal_data[i].diastolic < 40 || test_abnormal_data[i].diastolic > 110);
        bool hr_abnormal = (test_abnormal_data[i].heart_rate < 40 || test_abnormal_data[i].heart_rate > 140);
        bool spo2_abnormal = (test_abnormal_data[i].spo2 < 85);
        
        printf("  异常检测: 血压=%s, 心率=%s, 血氧=%s\r\n",
               bp_abnormal ? "异常" : "正常",
               hr_abnormal ? "异常" : "正常",
               spo2_abnormal ? "异常" : "正常");
        
        
        if (bp_abnormal) {
            printf("  -> 触发血压异常播报\r\n");
            su03t_send_blood_pressure_alert();
            osDelay(1000); 
        }
        
        if (hr_abnormal) {
            printf("  -> 触发心率异常播报\r\n");
            su03t_send_heart_rate_alert();
            osDelay(1000); 
        }
        
        if (spo2_abnormal) {
            printf("  -> 触发血氧异常播报\r\n");
            su03t_send_spo2_alert();
            osDelay(1000); 
        }
        
        printf("  测试用例 %zu 完成\r\n\r\n", i + 1);
        osDelay(3000); 
    }
    
    printf("所有测试用例完成！\r\n");
    printf("请观察SU-03T模块的播报行为是否符合预期\r\n");
    
    
    while (1) {
        printf("测试任务运行中...\r\n");
        osDelay(30000); 
    }
}


errcode_t test_su03t_alerts_init(void)
{
    const osThreadAttr_t attr = {
        .stack_size = TEST_TASK_STACK_SIZE,
        .priority = osPriorityNormal,
        .name = "SU03T_Test_Task"
    };

    g_test_task_id = osThreadNew((osThreadFunc_t)test_su03t_alerts_task, NULL, &attr);
    if (g_test_task_id == NULL) {
        printf("SU-03T测试任务创建失败!\r\n");
        return ERRCODE_FAIL;
    }

    printf("SU-03T异常播报测试任务创建成功\r\n");
    return ERRCODE_SUCC;
}


void test_trigger_alerts(void)
{
    printf("手动触发SU-03T异常播报测试...\r\n");
    
    printf("1. 触发血压异常播报\r\n");
    su03t_send_blood_pressure_alert();
    osDelay(2000);
    
    printf("2. 触发心率异常播报\r\n");
    su03t_send_heart_rate_alert();
    osDelay(2000);
    
    printf("3. 触发血氧异常播报\r\n");
    su03t_send_spo2_alert();
    osDelay(2000);
    
    printf("手动触发测试完成\r\n");
} 