/**
 * Copyright (c) @CompanyNameMagicTag 2023-2023. All rights reserved.
 * 
 * Description: Main source file for End_Dongle2 project - SLE UART Client
 * Author: @CompanyNameTag
 * History: 2023-04-03, Create file.
 */

//==============================================================================
// 系统头文件
//==============================================================================
#include "boards.h"
#include "osal_debug.h"
#include "app_init.h"
#include "tcxo.h"
#include "common_def.h"
#include "soc_osal.h"
#include "uart.h"
#include "pm_clock.h"
#include "securec.h"

//==============================================================================
// 项目头文件
//==============================================================================
#include "main.h"
#include "cmd_queue.h"
#include "judge.h"
#include "surface_dial_hid.h"
#include "usb_init_keyboard_app.h"
#include "keyscan_init.h"

//==============================================================================
// SLE相关头文件
//==============================================================================
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"

//==============================================================================
// 宏定义
//==============================================================================
#define CONFIG_SLE_UART_BUS                 0          // SLE UART总线号
#define CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT           // 启用SLE UART客户端支持
#define SLE_UART_TASK_STACK_SIZE            0x600      // SLE任务栈大小
#define SLE_UART_TASK_PRIO                  28         // SLE任务优先级
#define SLE_UART_SERVER_LOG                 "[sle uart server]"

//==============================================================================
// 全局变量定义
//==============================================================================
// 供judge.c使用的全局变量
int counter = 0;                    // Surface Dial旋转计数器
uint8_t *g_buff;                   // 当前处理的命令数据指针
uint8_t g_buff_len;                // 当前命令数据长度
uint8_t screenflag = 0;            // 屏幕切换状态标志

// SLE相关全局变量
unsigned long g_sle_uart_server_msgqueue_id;

//==============================================================================
// 静态函数声明
//==============================================================================
static void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error);
static void *sle_dongle_task(const char *arg);
static void sle_dongle_entry(void);

//==============================================================================
// SLE回调函数实现
//==============================================================================
/**
 * @brief SLE通知回调函数 - 接收来自SLE服务器的数据
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param data 接收到的数据
 * @param status 状态码
 */
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    
    // 将接收到的数据放入命令队列
    if (data != NULL && data->data_len > 0) {
        cmd_queue_put(data->data, data->data_len);
    }
}

/**
 * @brief SLE指示回调函数 - 处理SLE指示数据
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param data 接收到的数据
 * @param status 状态码
 */
void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    
    // 将数据通过UART发送出去
    uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}

//==============================================================================
// 静态函数实现
//==============================================================================
/**
 * @brief UART接收中断处理函数
 * @param buffer 接收到的数据缓冲区
 * @param length 数据长度
 * @param error 错误标志
 */
static void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    
    // 获取SLE发送参数并发送数据
    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)buffer;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

/**
 * @brief SLE UART客户端主任务
 * @param arg 任务参数（未使用）
 * @return 任务返回值
 */
static void *sle_dongle_task(const char *arg)
{
    unused(arg);
    
    // 初始化键盘和Surface Dial设备
    keyandsur_init();
    
    // 初始化命令队列
    cmd_queue_init();
    
    // 注册UART接收回调
    uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS, 
                                  UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE, 
                                  1, 
                                  sle_uart_client_read_int_handler);
    
    cmd_msg_t cmd_msg;
    osal_printk("Dongle task started\n");
    
    // 主循环：不断从队列中获取命令并处理
    while(1) {
        if (cmd_queue_get(&cmd_msg) == 0) {
            // 设置全局变量供judge函数使用
            g_buff = cmd_msg.data;
            g_buff_len = cmd_msg.data_len;
            
            // 处理命令
            judge();
        }
        
        // 短暂延时，避免CPU占用过高
        osal_msleep(10);

    }
    
    return NULL;
}

/**
 * @brief SLE Dongle入口函数
 */
static void sle_dongle_entry(void)
{
    osal_task *task_handle = NULL;

    // 配置时钟频率
    if (uapi_clock_control(CLOCK_CONTROL_FREQ_LEVEL_CONFIG, CLOCK_FREQ_LEVEL_HIGH) == ERRCODE_SUCC) {
        osal_printk("Clock ready\n");
    } else {
        osal_printk("Clock config failed\n");
    }
    
    // 创建SLE客户端任务
    osal_kthread_lock();
    sle_uart_client_sample_dev_cbk_register();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_dongle_task, 
                                      0, 
                                      "SLEUartDongleTask",
                                      SLE_UART_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
    }
    osal_kthread_unlock();
}

//==============================================================================
// 公共函数实现
//==============================================================================
/**
 * @brief 初始化键盘和Surface Dial设备
 */
void keyandsur_init(void)
{
    // 初始化USB键盘应用
    int keyboard_index = usb_init_keyboard_app();
    if (keyboard_index < 0) {
        surface_dial_deinit(); 
        return;
    } 
    osal_msleep(1000);  // 等待初始化完成

    // 初始化Surface Dial
    int hid_index = surface_dial_init();
    if (hid_index < 0) {
        osal_printk("Surface Dial init failed!\n");
        return;
    }
   
    // 初始化键盘扫描
    keyscan_init(keyboard_index);
    
    // 初始化USB复合设备
    if (usb_init(DEVICE, DEV_HID) != 0) {
        osal_printk("Failed to init USB composite device\n");
        return;
    }
    
    // 检查初始化结果
    if (keyboard_index >= 0 && hid_index >= 0) {
        osal_printk("Dongle ready: KB=%d, Dial=%d\n", keyboard_index, hid_index);
    } else {
        osal_printk("Init failed\n");
        surface_dial_deinit();
        return;
    }
}

//==============================================================================
// 应用程序入口点
//==============================================================================
app_run(sle_dongle_entry);