#include "driver_monitor.h"
#include "obstacle_detection.h"
#include "hi3863_comm.h"
#include "buzzer_control.h"
#include <stdio.h>
#include <hi_task.h>
#include <hi_watchdog.h>

// 任务优先级
#define DRIVER_MONITOR_TASK_PRIORITY 24
#define OBSTACLE_DETECTION_TASK_PRIORITY 25
#define UART_TASK_PRIORITY 26

// 任务堆栈大小
#define TASK_STACK_SIZE 4096

// 任务句柄
static hi_u32 driver_monitor_task_id = 0;
static hi_u32 obstacle_detection_task_id = 0;
static hi_u32 uart_task_id = 0;

// 全局运行标志
static bool g_running = true;

// 驾驶员监测任务
static void* driver_monitor_task(void* arg) {
    (void)arg;
    
    // 初始化驾驶员监测
    if (!init_driver_monitor()) {
        printf("Failed to initialize driver monitor\n");
        g_running = false;
        return NULL;
    }
    
    while (g_running) {
        // 处理摄像头帧数据
        process_camera_frame();
        
        // 延时
        hi_sleep(100); // 100ms
    }
    
    // 清理资源
    deinit_driver_monitor();
    
    return NULL;
}

// 障碍物检测任务
static void* obstacle_detection_task(void* arg) {
    (void)arg;
    
    // 初始化障碍物检测
    if (!init_obstacle_detection()) {
        printf("Failed to initialize obstacle detection\n");
        g_running = false;
        return NULL;
    }
    
    while (g_running) {
        // 处理障碍物检测
        process_obstacle_detection();
        
        // 延时
        hi_sleep(200); // 200ms
    }
    
    // 清理资源
    deinit_obstacle_detection();
    
    return NULL;
}

// UART通信任务
static void* uart_task(void* arg) {
    (void)arg;
    
    // 初始化通信
    if (!init_hi3863_communication()) {
        printf("Failed to initialize communication\n");
        g_running = false;
        return NULL;
    }
    
    while (g_running) {
        // 处理通信消息
        handle_hi3863_messages();
        
        // 延时
        hi_sleep(50); // 50ms
    }
    
    // 清理资源
    deinit_hi3863_communication();
    
    return NULL;
}

// 警报处理回调
void handle_alert(AlertType alert_type) {
    switch (alert_type) {
        case ALERT_EYE_CLOSED:
            printf("Eye closed alert received\n");
            control_buzzer(BUZZER_THREE_TIMES);
            break;
        case ALERT_OBSTACLE_DETECTED:
            printf("Obstacle detected alert received\n");
            control_buzzer(BUZZER_ONE_TIME);
            break;
        default:
            printf("Unknown alert type: %d\n", alert_type);
    }
}

// 主函数
int main(void) {
    // 禁用看门狗
    hi_watchdog_disable();
    
    printf("=== Starting Driver Assistant System ===\n");
    
    // 初始化蜂鸣器
    if (!init_buzzer()) {
        printf("Failed to initialize buzzer!\n");
        return -1;
    }
    
    // 创建驾驶员监测任务
    hi_task_attr driver_monitor_task_attr = {0};
    driver_monitor_task_attr.stack_size = TASK_STACK_SIZE;
    driver_monitor_task_attr.priority = DRIVER_MONITOR_TASK_PRIORITY;
    driver_monitor_task_attr.task_name = "driver_monitor";
    
    hi_s32 ret = hi_task_create(&driver_monitor_task_id, &driver_monitor_task_attr, 
                               driver_monitor_task, NULL);
    if (ret != HI_ERR_SUCCESS) {
        printf("Failed to create driver monitor task: %d\n", ret);
        deinit_buzzer();
        return -1;
    }
    
    // 创建障碍物检测任务
    hi_task_attr obstacle_detection_task_attr = {0};
    obstacle_detection_task_attr.stack_size = TASK_STACK_SIZE;
    obstacle_detection_task_attr.priority = OBSTACLE_DETECTION_TASK_PRIORITY;
    obstacle_detection_task_attr.task_name = "obstacle_detection";
    
    ret = hi_task_create(&obstacle_detection_task_id, &obstacle_detection_task_attr, 
                        obstacle_detection_task, NULL);
    if (ret != HI_ERR_SUCCESS) {
        printf("Failed to create obstacle detection task: %d\n", ret);
        hi_task_delete(driver_monitor_task_id);
        deinit_buzzer();
        return -1;
    }
    
    // 创建UART通信任务
    hi_task_attr uart_task_attr = {0};
    uart_task_attr.stack_size = TASK_STACK_SIZE;
    uart_task_attr.priority = UART_TASK_PRIORITY;
    uart_task_attr.task_name = "uart";
    
    ret = hi_task_create(&uart_task_id, &uart_task_attr, 
                        uart_task, NULL);
    if (ret != HI_ERR_SUCCESS) {
        printf("Failed to create UART task: %d\n", ret);
        hi_task_delete(driver_monitor_task_id);
        hi_task_delete(obstacle_detection_task_id);
        deinit_buzzer();
        return -1;
    }
    
    // 主循环
    while (g_running) {
        // 主任务可以处理低优先级工作或待机
        hi_sleep(1000); // 1秒
    }
    
    // 等待所有任务结束
    hi_task_delete(driver_monitor_task_id);
    hi_task_delete(obstacle_detection_task_id);
    hi_task_delete(uart_task_id);
    
    // 清理蜂鸣器
    deinit_buzzer();
    
    printf("=== System shutdown ===\n");
    
    return 0;
}  