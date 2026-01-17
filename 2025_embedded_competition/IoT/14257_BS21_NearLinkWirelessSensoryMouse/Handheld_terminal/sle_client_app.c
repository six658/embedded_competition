/***ABO***/


#include "common_def.h"               // 公共定义
#include "soc_osal.h"                 // 操作系统抽象层
#include "cmsis_os2.h"
#include "app_init.h"                // 应用初始化接口
#include "pinctrl.h"                 // 管脚控制接口
#include "uart.h"                    // UART 接口
#include "pm_clock.h"                // 电源管理时钟控制
#include "sle_low_latency.h"         // SLE 低延迟支持

#define SLE_UART_TASK_STACK_SIZE 0x2000  // UART任务栈大小

#include "sle_connection_manager.h" // SLE连接管理
#include "sle_ssap_client.h"        // SSAP客户端接口
#include "sle_client.h"             // SLE客户端核心接口


#define SLE_UART_TASK_PRIO              osPriorityNormal      // 任务优先级
#define SLE_UART_TASK_DURATION_MS       100    // 任务延迟时间（未使用）
#define SLE_UART_BAUDRATE               115200  // 波特率设置
#define SLE_UART_TRANSFER_SIZE          256     // 单次传输数据大小

static osThreadId_t sleThreadHandle; //SLE线程句柄

static uint8_t g_app_uart_rx_buff[SLE_UART_TRANSFER_SIZE] = { 0 }; // 接收缓冲区

// UART缓冲区配置结构体
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = SLE_UART_TRANSFER_SIZE
};


#define CONFIG_SLE_UART_BUS 0 // Assuming UART0 for this example
#define CONFIG_UART_TXD_PIN 19 // Example pin for TXD
#define CONFIG_UART_RXD_PIN 20 // Example pin for RXD

static void uart_init_pin(void)
{
    if (CONFIG_SLE_UART_BUS == 0) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, HAL_PIO_UART_L0_TXD);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, HAL_PIO_UART_L0_RXD);       
    }else if (CONFIG_SLE_UART_BUS == 1) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, HAL_PIO_UART_H0_TXD);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, HAL_PIO_UART_H0_RXD);       
    }else if (CONFIG_SLE_UART_BUS == 2) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, HAL_PIO_UART_L1_TXD);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, HAL_PIO_UART_L1_RXD);       
    }    
}

static void uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = SLE_UART_BAUDRATE,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_SLE_UART_BUS);
    uapi_uart_init(CONFIG_SLE_UART_BUS, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
}

// 通知类型的回调处理函数
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
unused(client_id);
unused(conn_id);
unused(data);
unused(status);

// 打印接收到的数据并通过UART输出
//osal_printk("\n sle uart recived data : %s\r\n", data->data);
//uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}


// 指示类型的回调处理函数
void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
unused(client_id);
unused(conn_id);
unused(data);
unused(status);

// 打印接收到的数据并通过UART输出
//osal_printk("\n sle uart recived data : %s\r\n", data->data);
//uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}


// // UART数据读取中断处理函数
// static void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error)
// {
//     unused(error);
    
//     // 获取发送参数结构体指针和连接ID
//     ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
//     uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();

//     // 填写发送参数并发送SLE写请求
//     sle_uart_send_param->data_len = length;
//     sle_uart_send_param->data = (uint8_t *)buffer;
//     ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
// }


//客户端主任务函数
static void *sle_client_task(const char *arg)
{
    unused(arg);
    //uint8_t buffer[10] = "1"; // 用于存储接收数据的缓冲区
    /* 初始化UART引脚 */
    uart_init_pin();

    /* 初始化UART配置 */
    uart_init_config();
    // uapi_uart_unregister_rx_callback(CONFIG_SLE_UART_BUS);
    // errcode_t ret = uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS,
    //                                                UART_RX_CONDITION_FULL_OR_IDLE,
    //                                                1, sle_uart_client_read_int_handler);
    // if (ret != ERRCODE_SUCC) {
    //     osal_printk("Register uart callback fail.");
    //     return NULL;
    // }
    while(1)
    {
    
         osDelay(SLE_UART_TASK_DURATION_MS); // 延时等待     
    }
    return NULL;
}


// SLE UART 示例入口
static void sle_uart_entry(void)
{
    osThreadAttr_t thread_attr;

    // 配置系统主频为高性能模式
    if (uapi_clock_control(CLOCK_CONTROL_FREQ_LEVEL_CONFIG, CLOCK_FREQ_LEVEL_HIGH) == ERRCODE_SUCC) {
        osal_printk("Clock config succ.\r\n");
    } else {
        osal_printk("Clock config fail.\r\n");
    }

    osal_kthread_lock();  // 锁线程调度器（防止资源竞争）

    sle_uart_client_sample_dev_cbk_register(); // 注册SLE相关回调

    // 创建UART任务线程
    thread_attr.name = "SLETask";
    thread_attr.attr_bits = 0U;
    thread_attr.cb_mem = NULL;
    thread_attr.cb_size = 0U;
    thread_attr.stack_mem = NULL;
    thread_attr.stack_size = SLE_UART_TASK_STACK_SIZE;
    thread_attr.priority = SLE_UART_TASK_PRIO;

    sleThreadHandle = osThreadNew((osThreadFunc_t)sle_client_task, NULL, &thread_attr);
    if (sleThreadHandle == NULL) {
        /* Create task fail. */
    }

    osal_kthread_unlock();  // 解锁线程调度器
}


/* Run the sle_uart_entry. */
app_run(sle_uart_entry);