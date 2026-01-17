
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
#include "button.h"
#include "encoder_setting.h"
#include "encoder.h"
#include "main.h"

//==============================================================================
// SLE相关头文件
//==============================================================================
#include "sle_uart_server.h"
#include "sle_uart_server_adv.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"

//==============================================================================
// 条件编译配置
//==============================================================================
#define CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER

#ifdef CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"
#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT */

//==============================================================================
// 宏定义
//==============================================================================
// SLE UART任务相关配置
#define SLE_UART_TASK_PRIO                  24
#define SLE_UART_TASK_DURATION_MS           2000

#ifdef CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER
#define SLE_UART_SERVER_DELAY_COUNT         5
#define SLE_UART_TASK_STACK_SIZE            0x1200
#define SLE_ADV_HANDLE_DEFAULT              1
#define SLE_UART_SERVER_MSG_QUEUE_LEN       5
#define SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE  32
#define SLE_UART_SERVER_QUEUE_DELAY         0xFFFFFFFF
#define SLE_UART_SERVER_BUFF_MAX_SIZE       800
#ifdef CONFIG_SAMPLE_SUPPORT_PERFORMANCE_TYPE
#define SLE_UART_SERVER_SEND_BUFF_MAX_LEN   250
#else
#define SLE_UART_SERVER_SEND_BUFF_MAX_LEN   40
#endif
#define SLE_UART_SERVER_LOG                 "[sle uart server]"
#endif

#ifdef CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT
#define SLE_UART_TASK_STACK_SIZE            0x600
#endif

// UART总线配置
#define CONFIG_SLE_UART_BUS                 0

// 自定义任务配置
#define BUTTON_TASK_SIZE                    0x1500      // 按键任务栈大小
#define ENCODER_TASK_SIZE                   0x1500      // 编码器任务栈大小
#define SCREEN_TASK_SIZE                    0x1500      // 屏幕任务栈大小
#define BUTTON_TASK_PRIO                    25          // 按键任务优先级
#define ENCODER_TASK_PRIO                   25          // 编码器任务优先级
#define SCREEN_TASK_PRIO                    25          // 屏幕任务优先级

//==============================================================================
// 全局变量定义
//==============================================================================
#ifdef CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER
unsigned long g_sle_uart_server_msgqueue_id;           // SLE UART服务器消息队列ID
#endif

bool send_flag = 0;                                     // 发送标志
uint32_t Current_Mode = MODE_WORK;                      // 当前模式: 1:work, 2:home, 3:relax, 默认工作模式

//==============================================================================
// 静态函数声明
//==============================================================================
#ifdef CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER
static void sle_uart_server_read_int_handler(const void *buffer, uint16_t length, bool error);
static void ssaps_server_read_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_read_cb_t *read_cb_para, errcode_t status);
static void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para, errcode_t status);
static void sle_uart_server_create_msgqueue(void);
static void sle_uart_server_delete_msgqueue(void);
static void sle_uart_server_write_msgqueue(uint8_t *buffer_addr, uint16_t buffer_size);
static int32_t sle_uart_server_receive_msgqueue(uint8_t *buffer_addr, uint32_t *buffer_size);
static void sle_uart_server_rx_buf_init(uint8_t *buffer_addr, uint32_t *buffer_size);
static void *sle_uart_server_task(const char *arg);
#endif

static void SLE_Keyboard_entry(void);

//==============================================================================
// 静态函数实现
//==============================================================================
#ifdef CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER
/**
 * @brief SLE UART服务器读取中断处理函数
 * @param buffer 数据缓冲区
 * @param length 数据长度
 * @param error 错误标志
 */
static void sle_uart_server_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (sle_uart_client_is_connected()) {
        sle_uart_server_send_report_by_handle(buffer, length);
    } else {
        osal_printk("%s sle client is not connected! \r\n", SLE_UART_SERVER_LOG);
    }
}

/**
 * @brief SSAPS服务器读取请求回调函数
 * @param server_id 服务器ID
 * @param conn_id 连接ID
 * @param read_cb_para 读取回调参数
 * @param status 状态
 */
static void ssaps_server_read_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_read_cb_t *read_cb_para,
    errcode_t status)
{
    osal_printk("%s ssaps read request cbk callback server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, read_cb_para->handle, status);
}

/**
 * @brief SSAPS服务器写入请求回调函数
 * @param server_id 服务器ID
 * @param conn_id 连接ID
 * @param write_cb_para 写入回调参数
 * @param status 状态
 */
static void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para,
    errcode_t status)
{
    osal_printk("%s ssaps write request callback cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, write_cb_para->handle, status);
    if ((write_cb_para->length > 0) && write_cb_para->value) {
        uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
    }
}

/**
 * @brief 创建SLE UART服务器消息队列
 */
static void sle_uart_server_create_msgqueue(void)
{
    if (osal_msg_queue_create("sle_uart_server_msgqueue", SLE_UART_SERVER_MSG_QUEUE_LEN, \
        (unsigned long *)&g_sle_uart_server_msgqueue_id, 0, SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE) != OSAL_SUCCESS) {
        osal_printk("^%s sle_uart_server_create_msgqueue message queue create failed!\n", SLE_UART_SERVER_LOG);
    }
}

/**
 * @brief 删除SLE UART服务器消息队列
 */
static void sle_uart_server_delete_msgqueue(void)
{
    osal_msg_queue_delete(g_sle_uart_server_msgqueue_id);
}

/**
 * @brief 写入SLE UART服务器消息队列
 * @param buffer_addr 缓冲区地址
 * @param buffer_size 缓冲区大小
 */
static void sle_uart_server_write_msgqueue(uint8_t *buffer_addr, uint16_t buffer_size)
{
    osal_msg_queue_write_copy(g_sle_uart_server_msgqueue_id, (void *)buffer_addr, \
                              (uint32_t)buffer_size, 0);
}

/**
 * @brief 接收SLE UART服务器消息队列数据
 * @param buffer_addr 缓冲区地址
 * @param buffer_size 缓冲区大小指针
 * @return 接收状态
 */
static int32_t sle_uart_server_receive_msgqueue(uint8_t *buffer_addr, uint32_t *buffer_size)
{
    return osal_msg_queue_read_copy(g_sle_uart_server_msgqueue_id, (void *)buffer_addr, \
                                    buffer_size, SLE_UART_SERVER_QUEUE_DELAY);
}

/**
 * @brief 初始化SLE UART服务器接收缓冲区
 * @param buffer_addr 缓冲区地址
 * @param buffer_size 缓冲区大小指针
 */
static void sle_uart_server_rx_buf_init(uint8_t *buffer_addr, uint32_t *buffer_size)
{
    *buffer_size = SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE;
    (void)memset_s(buffer_addr, *buffer_size, 0, *buffer_size);
}

/**
 * @brief SLE UART服务器任务
 * @param arg 任务参数
 * @return 任务返回值
 */
static void *sle_uart_server_task(const char *arg)
{
    unused(arg);
    uint8_t rx_buf[SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE] = {0};
    uint32_t rx_length = SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE;
    uint8_t sle_connect_state[] = "sle_dis_connect";

    // 创建消息队列并初始化SLE服务器
    sle_uart_server_create_msgqueue();
    sle_uart_server_register_msg(sle_uart_server_write_msgqueue);
    sle_uart_server_init(ssaps_server_read_request_cbk, ssaps_server_write_request_cbk);

    // 注册UART接收回调
    errcode_t ret = uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS,
                                                   UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE,
                                                   1, sle_uart_server_read_int_handler);
    if (ret != ERRCODE_SUCC) {
        osal_printk("%s Register uart callback fail.[%x]\r\n", SLE_UART_SERVER_LOG, ret);
        return NULL;
    }

    // 主循环处理消息队列
    while (1) {
        sle_uart_server_rx_buf_init(rx_buf, &rx_length);
        sle_uart_server_receive_msgqueue(rx_buf, &rx_length);
        
        // 检查连接状态变化
        if (strncmp((const char *)rx_buf, (const char *)sle_connect_state, sizeof(sle_connect_state)) == 0) {
            ret = sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
            if (ret != ERRCODE_SLE_SUCCESS) {
                osal_printk("%s sle_connect_state_changed_cbk,sle_start_announce fail :%02x\r\n",
                    SLE_UART_SERVER_LOG, ret);
            }
        }
        osal_msleep(SLE_UART_TASK_DURATION_MS);
    }
    
    sle_uart_server_delete_msgqueue();
    return NULL;
}
#endif

/**
 * @brief 服务器入口函数
 */
static void SLE_Keyboard_entry(void)
{
    // 初始化各个模块
    uapi_button_init();
    encoder_init();
    LCD_setup_init();
    
    osal_task *task_handle = NULL;
    
    // 配置系统时钟
    if (uapi_clock_control(CLOCK_CONTROL_FREQ_LEVEL_CONFIG, CLOCK_FREQ_LEVEL_HIGH) == ERRCODE_SUCC) {
        osal_printk("Clock config succ.\r\n");
    } else {
        osal_printk("Clock config fail.\r\n");
    }
    
    // 创建任务
    osal_kthread_lock();
    
    // 注册SLE设备回调并创建SLE UART服务器任务
    sle_dev_register_cbks();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_server_task, 0, "SLEUartServerTask",
                                      SLE_UART_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
    }
  
    // 创建按键任务
    osal_task *button_task_handle = NULL;
    button_task_handle = osal_kthread_create((osal_kthread_handler)Button_task, 0, "button_task", BUTTON_TASK_SIZE);
    if (button_task_handle != NULL) {
        osal_printk("button_task_handle create success\r\n");
        osal_kthread_set_priority(button_task_handle, BUTTON_TASK_PRIO);
       // osal_kfree(button_task_handle);
    }

    // 创建编码器任务
    osal_task *encoder_task_handle = NULL;
    encoder_task_handle = osal_kthread_create((osal_kthread_handler)Encoder_task, 0, "encoder_task", ENCODER_TASK_SIZE);
    if (encoder_task_handle != NULL) {
        osal_printk("encoder_task_handle create success\r\n");
        osal_kthread_set_priority(encoder_task_handle, ENCODER_TASK_PRIO);
      //  osal_kfree(encoder_task_handle);
    }

    osal_kthread_unlock();
}

//==============================================================================
// 应用程序入口点
//==============================================================================
/* Run the sle_uart_entry. */
app_run(SLE_Keyboard_entry);