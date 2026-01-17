

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "soc_osal.h"
#include "osal_debug.h"
#include "osal_task.h"
#include "securec.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "common_def.h"
#include "sle_common.h"
#include "sle_errcode.h"
#include "vest_sle_server.h"
#include "vest_sle_server_adv.h"
#include "uwb_receiver.h"
#include "su03t_uart.h"


#define TASK_STACK_SIZE          0x2000    
#define VEST_INIT_DELAY_MS       2000      
#define MAIN_LOOP_INTERVAL_MS    100       


static osal_task *g_vest_main_task_handle = NULL;    
static bool g_vest_sle_initialized = false;         
static bool g_vest_uwb_initialized = false;         
static uwb_data_t g_current_uwb_data = {0};            
static bool g_data_ready = false;                   
static uint32_t g_data_update_count = 0;            
static uint32_t g_last_send_count = 0;              
static uint32_t g_send_interval = 200;              


static void Vest_MainTask(void);
static void Vest_UWB_DataCallback(const uwb_data_t *uwb_data);
static bool Vest_InitializeSLE(void);
static bool Vest_InitializeUWB(void);
static void Vest_PrintStatus(void);


static void Vest_UWB_DataCallback(const uwb_data_t *uwb_data)
{
    if (uwb_data == NULL || !uwb_data->valid) {
        return;
    }

    
    g_current_uwb_data = *uwb_data;
    g_data_ready = true;
    g_data_update_count++;
    
    
    if (vest_sle_client_is_connected() && 
        (g_data_update_count - g_last_send_count) >= g_send_interval) {
        
        
        double angle = 0.0;
        if (uwb_data->twr.Ycm != 0) {
            angle = atan2((double)uwb_data->twr.Xcm, (double)uwb_data->twr.Ycm) * 180.0 / 3.14159265;
        }
        int16_t angle_int = (int16_t)(angle * 10);
        
        
        errcode_t ret = vest_send_uwb_data(
            (uint16_t)uwb_data->twr.D,
            (int16_t)uwb_data->twr.Xcm,
            (int16_t)uwb_data->twr.Ycm,
            angle_int
        );
        
        if (ret == ERRCODE_SUCC) {
            
            const char* direction = "中心";
            if (uwb_data->twr.Xcm > 5) direction = "右";
            else if (uwb_data->twr.Xcm < -5) direction = "左";
            else if (uwb_data->twr.Ycm > 5) direction = "前";
            else if (uwb_data->twr.Ycm < -5) direction = "后";
            
            printf("[SLE] 发送: 距离:%dcm|角度:%.1f°|X:%dcm|Y:%dcm|方向:%s (第%u次发送)\r\n",
                   uwb_data->twr.D, angle/10.0, uwb_data->twr.Xcm, uwb_data->twr.Ycm, direction, g_data_update_count);
            
            
            g_last_send_count = g_data_update_count;
        }
    }
}


static bool Vest_InitializeSLE(void)
{
    printf("[VEST SLE] 开始初始化SLE服务...\r\n");
    if (vest_sle_server_init() != ERRCODE_SLE_SUCCESS) {
        printf("[VEST SLE] 星闪服务端初始化失败!\r\n");
        return false;
    }
    printf("[VEST SLE] 星闪服务端初始化成功\r\n");
    
    osal_msleep(500);
    
    if (vest_sle_server_adv_init() != ERRCODE_SLE_SUCCESS) {
        printf("[VEST SLE] 星闪广播初始化失败!\r\n");
        return false;
    }
    printf("[VEST SLE] 星闪广播初始化成功\r\n");
    
    return true;
}


static bool Vest_InitializeUWB(void)
{
    printf("[VEST] UWB初始化开始...\r\n");
    
    
    if (uwb_receiver_register_callback(Vest_UWB_DataCallback) != ERRCODE_SUCC) {
        printf("[VEST UWB] UWB数据回调注册失败!\r\n");
        return false;
    }
    
    
    errcode_t uwb_ret = uwb_receiver_init();
    if (uwb_ret != ERRCODE_SUCC) {
        printf("[VEST UWB] UWB接收器初始化失败! 错误码: %d\r\n", uwb_ret);
        return false;
    }
    
    g_vest_uwb_initialized = true;
    printf("[VEST UWB] UWB接收器初始化成功!\r\n");
    return true;
}


static void Vest_PrintStatus(void)
{
    printf("\r\n[VEST] ========== 系统状态 ==========\r\n");
    printf("[VEST] SLE Inited: %s, Connected: %s\r\n", 
           g_vest_sle_initialized ? "OK" : "NO",
           vest_sle_client_is_connected() ? "YES" : "NO");
    printf("[VEST] UWB Inited: %s, Data Valid: %s\r\n", 
           g_vest_uwb_initialized ? "OK" : "NO",
           g_data_ready ? "YES" : "NO");

    if (g_data_ready) {
        printf("[VEST] Last UWB: D=%d, X=%d, Y=%d (总计收到 %u 个包)\r\n",
               g_current_uwb_data.twr.D, g_current_uwb_data.twr.Xcm, g_current_uwb_data.twr.Ycm, g_data_update_count);
    }
    printf("[VEST] ===============================\r\n\r\n");
}


static void Vest_MainTask(void)
{
    printf("========================================\r\n");
    printf("== VEST UWB星闪第二服务端应用启动 ==\r\n");
    printf("========================================\r\n");
    
    osal_msleep(VEST_INIT_DELAY_MS);

    
    printf("[VEST] 第一阶段：初始化SLE协议栈和服务...\r\n");
    if (Vest_InitializeSLE()) {
        g_vest_sle_initialized = true;
        printf("[VEST] SLE初始化完成!\r\n");
    } else {
        printf("[VEST] SLE初始化失败，程序退出!\r\n");
        return;
    }
    
    osal_msleep(1000);
    
    
    printf("[VEST] 第二阶段：初始化UWB接收器...\r\n");
    if (Vest_InitializeUWB()) {
        g_vest_uwb_initialized = true;
        printf("[VEST] UWB初始化完成!\r\n");
    } else {
        printf("[VEST] UWB初始化失败，但继续运行SLE服务!\r\n");
    }
    
    
    printf("[VEST] 第三阶段：初始化SU-03T语音播报模块...\r\n");
    errcode_t su03t_ret = su03t_uart_task_init();
    if (su03t_ret == ERRCODE_SUCC) {
        printf("[VEST] SU-03T初始化完成!\r\n");
        
        
        printf("[VEST] 设置测试健康数据...\r\n");
        su03t_test_set_health_data(75, 120, 80, 98);
        printf("[VEST] 测试健康数据设置完成!\r\n");
        

    } else {
        printf("[VEST] SU-03T初始化失败，错误码: 0x%x\r\n", su03t_ret);
    }
    
    printf("\r\n[VEST] VEST UWB星闪服务端启动完成! 等待客户端连接...\r\n\r\n");
    
    printf("[VEST] 应用程序启动完成，开始主循环...\r\n");
    
    uint32_t cycle_count = 0;
    while (1) {
        cycle_count++;
        
        
        if (cycle_count % 50 == 0) {  
            Vest_PrintStatus();
        }
        
        
        osal_msleep(MAIN_LOOP_INTERVAL_MS);
    }
}


static void vest_sle_server_demo(void)
{
    printf("进入VEST SLE服务端演示程序!\r\n");
    
    
    osal_kthread_lock();
    g_vest_main_task_handle = osal_kthread_create((osal_kthread_handler)Vest_MainTask, NULL, "VestMainTask", TASK_STACK_SIZE);
    if (g_vest_main_task_handle != NULL) {
        
        if (osal_kthread_set_priority(g_vest_main_task_handle, 24) == OSAL_SUCCESS) {
            printf("ID = %p, VEST主任务创建成功! 优先级=24\r\n", g_vest_main_task_handle);
        } else {
            printf("VEST主任务优先级设置失败!\r\n");
        }
    } else {
        printf("VEST主任务创建失败!\r\n");
    }
    osal_kthread_unlock();
}

app_run(vest_sle_server_demo);