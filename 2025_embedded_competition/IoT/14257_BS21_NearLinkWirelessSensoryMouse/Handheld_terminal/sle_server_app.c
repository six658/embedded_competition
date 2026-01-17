/**
 * Copyright (c) @CompanyNameMagicTag 2023-2023. All rights reserved. \n
 * Description: SLE 通信服务端实现 \n
 * Author: @ABO \n
 * History: \n
 * 2025-06-14, Create file. \n
 */

/* 系统头文件引入 */
#include "common_def.h"          // 通用宏定义
#include "soc_osal.h"           // 操作系统抽象层
#include "cmsis_os2.h"
#include "app_init.h"           // 应用初始化
#include "pinctrl.h"            // 引脚控制驱动
#include "gpio.h"              // GPIO驱动接口
#include "uart.h"               // UART驱动接口
#include "pm_clock.h"           // 电源时钟管理
#include "sle_low_latency.h"    // 低延迟通信模块
#include "securec.h"            // 安全内存操作
#include "sle_server.h"         // SLE服务端核心
#include "sle_server_adv.h"     // 广播服务
#include "sle_device_discovery.h" // 设备发现
#include "sle_errcode.h"        // 错误码定义

/* 任务参数配置 */
#define SLE_UART_TASK_PRIO      osPriorityNormal      // 任务优先级(值越小优先级越高)
#define SLE_UART_TASK_DURATION_MS 500  // 任务周期(ms)

static osThreadId_t sleThreadHandle; //SLE线程句柄


/* 服务端专用配置 */
#define SLE_UART_SERVER_DELAY_COUNT     5       // 广播重试次数
#define SLE_UART_TASK_STACK_SIZE        0x1200  // 任务栈大小(4.5KB)
#define SLE_ADV_HANDLE_DEFAULT          1       // 默认广播句柄
#define SLE_UART_SERVER_MSG_QUEUE_LEN   5       // 消息队列深度
#define SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE 32   // 单条消息最大长度
#define SLE_UART_SERVER_QUEUE_DELAY     0xFFFFFFFF // 队列读取超时时间
#define SLE_UART_SERVER_BUFF_MAX_SIZE   32     // 数据缓冲区最大尺寸
#define SLE_UART_SERVER_SEND_BUFF_MAX_LEN 32    // 单次发送数据最大长度
#define SLE_UART_SERVER_LOG "[sle tx]" // 日志前缀

/* 全局变量声明 */
unsigned long g_sle_uart_server_msgqueue_id;    // 消息队列ID
uint8_t sle_tx_buff[SLE_UART_SERVER_BUFF_MAX_SIZE] = {0}; // 数据缓冲区
uint16_t sle_tx_data_len = 0;                  // 有效数据长度
uint8_t sle_tx_data_valid = 0;                 // 数据有效标志位
uint8_t g_mcs_flag = 0;                        // 多通道切换标志

/**
 * @brief 服务端读请求回调
 * @param server_id 服务标识符
 * @param conn_id 连接ID
 * @param read_cb_para 读取参数结构体
 * @param status 操作状态码
 */
static void ssaps_server_read_request_cbk(uint8_t server_id, uint16_t conn_id, 
                                       ssaps_req_read_cb_t *read_cb_para,
                                       errcode_t status)
{
    osal_printk("%s read req cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
              SLE_UART_SERVER_LOG, server_id, conn_id, 
              read_cb_para->handle, status);
}

/**
 * @brief 服务端写请求回调（数据接收处理）
 * @note 将接收到的数据通过UART发送出去
 */
static void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id,
                                        ssaps_req_write_cb_t *write_cb_para,
                                        errcode_t status)
{
    osal_printk("%s write req cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
              SLE_UART_SERVER_LOG, server_id, conn_id, 
              write_cb_para->handle, status);
              
    // // 有效数据检查后通过UART发送
    // if ((write_cb_para->length > 0) && write_cb_para->value) {
    //     uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, 
    //                    write_cb_para->length, 0);
    // }
}


/**
 * @brief 低延迟发送回调函数
 * @param len [OUT] 返回有效数据长度
 * @return 数据缓冲区指针
 * @note 被低延迟模块周期性调用获取待发送数据
 */
uint8_t *sle_uart_low_latency_tx_cbk(uint16_t *len)
{

    // 数据有效性检查
    if (sle_tx_data_valid == 0 || sle_tx_data_len == 0) {
        *len = 0;
        return NULL;
    }
    
    *len = sle_tx_data_len;
    sle_tx_data_valid = 0;  // 清除有效标志
    return sle_tx_buff;
}

/**
 * @brief 注册低延迟发送回调
 */
void sle_uart_low_latency_tx_cbk_register(void)
{
    sle_low_latency_tx_callbacks_t cbk_func = {0};
    cbk_func.low_latency_tx_cb = sle_uart_low_latency_tx_cbk;
    sle_low_latency_tx_register_callbacks(&cbk_func);
}

/**
 * @brief 创建服务端消息队列
 */
static void sle_uart_server_create_msgqueue(void)
{
    if (osal_msg_queue_create("sle_server_msgqueue", 
                            SLE_UART_SERVER_MSG_QUEUE_LEN,
                            (unsigned long *)&g_sle_uart_server_msgqueue_id, 
                            0, 
                            SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE) != OSAL_SUCCESS) {
        osal_printk("%s Msg queue create failed!\n", SLE_UART_SERVER_LOG);
    }
}

/**
 * @brief 删除消息队列
 */
static void sle_uart_server_delete_msgqueue(void)
{
    osal_msg_queue_delete(g_sle_uart_server_msgqueue_id);
}

/**
 * @brief 消息队列写入接口
 */
static void sle_uart_server_write_msgqueue(uint8_t *buffer_addr, 
                                        uint16_t buffer_size)
{
    osal_msg_queue_write_copy(g_sle_uart_server_msgqueue_id, 
                            (void *)buffer_addr,
                            (uint32_t)buffer_size, 0);
}

/**
 * @brief 消息队列读取接口
 */
static int32_t sle_uart_server_receive_msgqueue(uint8_t *buffer_addr,
                                             uint32_t *buffer_size)
{
    return osal_msg_queue_read_copy(g_sle_uart_server_msgqueue_id,
                                  (void *)buffer_addr,
                                  buffer_size, 
                                  SLE_UART_SERVER_QUEUE_DELAY);
}

/**
 * @brief 接收缓冲区初始化
 */
static void sle_uart_server_rx_buf_init(uint8_t *buffer_addr, 
                                     uint32_t *buffer_size)
{
    *buffer_size = SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE;
    (void)memset_s(buffer_addr, *buffer_size, 0, *buffer_size);
}

/**
 * @brief 服务端主任务函数
 * @param arg 未使用的参数
 * @return NULL
 */
static void *sle_uart_server_task(const char *arg)
{
    unused(arg);
    uint8_t rx_buf[SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE] = {0};
    uint32_t rx_length = SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE;
    uint8_t sle_connect_state[] = "sle_dis_connect";
    errcode_t ret = 0;

    // 初始化消息队列  处理连接状态改变
    sle_uart_server_create_msgqueue();
    sle_uart_server_register_msg(sle_uart_server_write_msgqueue);
    
    // 初始化SLE服务
    sle_uart_server_init(ssaps_server_read_request_cbk, 
                       ssaps_server_write_request_cbk);

    // 注册低延迟回调
    sle_uart_low_latency_tx_cbk_register();



        

    // 主任务循环
    while (1) {
        sle_uart_server_rx_buf_init(rx_buf, &rx_length);
        sle_uart_server_receive_msgqueue(rx_buf, &rx_length);
        
        // 处理连接状态变化
        if (strncmp((const char *)rx_buf, 
                   (const char *)sle_connect_state, 
                   sizeof(sle_connect_state)) == 0) {
            ret = sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
            if (ret != ERRCODE_SLE_SUCCESS) {
                osal_printk("%s Announce failed:%02x\r\n",
                           SLE_UART_SERVER_LOG, ret);
            }
        }
        osal_msleep(SLE_UART_TASK_DURATION_MS);
    }
    
    sle_uart_server_delete_msgqueue();
    return NULL;
}

/**
 * @brief 主任务入口函数
 */
static void sle_entry(void)
{
    osThreadAttr_t thread_attr;
    
    // 配置系统时钟
    if (uapi_clock_control(CLOCK_CONTROL_FREQ_LEVEL_CONFIG, 
                          CLOCK_FREQ_LEVEL_HIGH) == ERRCODE_SUCC) {
        osal_printk("Clock config success.\r\n");
    } else {
        osal_printk("Clock config failed.\r\n");
    }
    
    // 线程安全锁
    osal_kthread_lock();

    // 注册设备回调
    sle_dev_register_cbks();
    
    // 创建SLE任务线程
    thread_attr.name = "SLETask";
    thread_attr.attr_bits = 0U;
    thread_attr.cb_mem = NULL;
    thread_attr.cb_size = 0U;
    thread_attr.stack_mem = NULL;
    thread_attr.stack_size = SLE_UART_TASK_STACK_SIZE;
    thread_attr.priority = SLE_UART_TASK_PRIO;
    sleThreadHandle = osThreadNew((osThreadFunc_t)sle_uart_server_task, NULL, &thread_attr);
    if (sleThreadHandle == NULL) {
        /* Create task fail. */
    }

    osal_kthread_unlock();
}

/* 应用入口宏 */
app_run(sle_entry);