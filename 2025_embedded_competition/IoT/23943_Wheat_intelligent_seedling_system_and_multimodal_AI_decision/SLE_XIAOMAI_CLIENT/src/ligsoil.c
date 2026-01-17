#include <stdio.h>
#include <unistd.h>
#include "osal_debug.h"
#include "./inc/bh1750.h"
#include "./inc/soil_moisture.h"

// 传感器数据结构体
typedef struct {
    float Lux;               // 光照强度
    float SoilMoisture;      // 土壤湿度
} SensorData;

SensorData sensor_data = {0}; // 初始化传感器数据结构体

// BH1750 任务函数
void BH1750Task(void *arg)
{
    UNUSED(arg); // 使用宏标记参数未使用
    int ret;                            // 函数返回值存储变量
    E53IA1Data lux_data;                // BH1750传感器数据结构体
    static char LuxValue[32] = {0};     // 存储光照强度的字符串

    // 初始化 BH1750
    ret = E53IA1Init();
    if (ret != 0) {
        printf("E53_IA1 Init failed!\r\n");
        return;
    }

    while (1) {
        // 读取光照强度数据
        ret = BH1750ReadData(&lux_data);
        if (ret != 0) {
            printf("BH1750 Read Data failed!\r\n");
            continue;
        }
        // 更新传感器数据结构体中的光照强度
        sensor_data.Lux = lux_data.Lux;
        // 将光照强度转换为字符串
        sprintf(LuxValue, ": %.2f", sensor_data.Lux);
        // 打印光照强度
        printf("Lux Value is %s\r\n", LuxValue);
        // 休眠1秒
        osal_msleep(2500);
    }
}

// 土壤湿度任务函数
void SoilMoistureTask(void *arg)
{
    UNUSED(arg); // 使用宏标记参数未使用

    // 初始化 ADC
    adc_init();

    while (1) {
        // 读取土壤湿度数据
        adc_task();
        // 假设 adc_task 函数会更新传感器数据结构体中的土壤湿度
        // printf("Soil moisture: %.2f %%\n", sensor_data.SoilMoisture);
        // 休眠1秒
        osal_msleep(500);
    }
}



// 主任务入口函数
static void sensor_sample_entry(void)
{
    osal_task *bh1750_task_handle = NULL;           // 光照强度任务句柄
    osal_task *soil_moisture_task_handle = NULL;    // 土壤湿度任务句柄
    osal_kthread_lock();                            // 锁定内核线程

    // 创建光照强度读取线程
    bh1750_task_handle = osal_kthread_create((osal_kthread_handler)BH1750Task, 0, "BH1750Task", 4 * 1024);
    if (bh1750_task_handle != NULL) {
        osal_kthread_set_priority(bh1750_task_handle, 24); // 设置线程优先级
        osal_kfree(bh1750_task_handle);                   // 释放线程句柄
    }

    // 创建土壤湿度读取线程
    soil_moisture_task_handle = osal_kthread_create((osal_kthread_handler)SoilMoistureTask, 0, "SoilMoistureTask", 4 * 1024);
    if (soil_moisture_task_handle != NULL) {
        osal_kthread_set_priority(soil_moisture_task_handle, 24); // 设置线程优先级
        osal_kfree(soil_moisture_task_handle);                   // 释放线程句柄
    }

    osal_kthread_unlock(); // 解锁内核线程
}

/* 运行 sensor_sample_entry 任务 */
app_run(sensor_sample_entry);