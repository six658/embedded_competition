#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
#include "sle_ssap_server.h"
#include "sle_low_latency.h"
#include "securec.h"
#include "sle_uart_server.h"
#include "sle_uart_server_adv.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"
#include "gpio.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "tcxo.h" 
#include "pinctrl_porting.h"
#include <stdlib.h> 

#define SLE_UART_TASK_PRIO                  28
#define SLE_UART_TASK_DURATION_MS           100
#define SLE_UART_BAUDRATE                   115200
#define SLE_UART_TRANSFER_SIZE              512  // 缓冲区大小

#define CONFIG_SLE_UART_BUS                  1//0
#define CONFIG_UART_TXD_PIN                  15//17
#define CONFIG_UART_RXD_PIN                  16//18
#define BUTTON_PIN1                          11

// 全局存储数据
static char g_uart_string_buffer[SLE_UART_TRANSFER_SIZE] = {0};
char data[13];  // 字符串缓冲区
//static char g_uart_string_buffer1[SLE_UART_TRANSFER_SIZE] = {0};
static char stop_str[12]={9,9,9,9,9,9,9,9,9,9,9,9};             //终止
static uint16_t g_uart_data_length = 0;  // 存储实际数据长度
static int x1, y1, x2, y2; // 坐标点
static bool new_data_available = false; // 新数据到达标志
static bool check = false; // 新数据到达标志
static bool uart_initialized = false;//初始化标志位
static bool isr_flag1 = false;  // 按键触发

static void Btn1_callback_func(pin_t pin, uintptr_t param);
static void send_current_string(void);
static void init_button(void);

static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = (uint8_t*)g_uart_string_buffer,  
    .rx_buffer_size = SLE_UART_TRANSFER_SIZE
};

// 按键初始化函数
static void init_button(void) {
    uapi_pin_set_mode(BUTTON_PIN1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(BUTTON_PIN1, PIN_PULL_TYPE_UP);
    uapi_gpio_set_dir(BUTTON_PIN1, GPIO_DIRECTION_INPUT);    
    uapi_gpio_register_isr_func(BUTTON_PIN1, GPIO_INTERRUPT_FALLING_EDGE, Btn1_callback_func);
    osal_printk("Button1 initialized on pin %d\n", BUTTON_PIN1);
}

// 按键1回调函数（带消抖）
static void Btn1_callback_func(pin_t pin, uintptr_t param) {
    UNUSED(pin);
    UNUSED(param);
    
    // 软件消抖：延时20ms后再次检测
    osDelay(10);
    if (uapi_gpio_get_val(pin) == GPIO_LEVEL_LOW) {
        isr_flag1 = true;
        osal_printk("Button1 pressed (debounced).\r\n");
    }
}

static void uart_init_pin(void)
{
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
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

#define SLE_UART_SERVER_DELAY_COUNT         5
#define SLE_UART_TASK_STACK_SIZE            0x1200
#define SLE_ADV_HANDLE_DEFAULT              1
#define SLE_UART_SERVER_MSG_QUEUE_LEN       5
#define SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE  32
#define SLE_UART_SERVER_QUEUE_DELAY         0xFFFFFFFF
#define SLE_UART_SERVER_BUFF_MAX_SIZE       800

unsigned long g_sle_uart_server_msgqueue_id;
#define SLE_UART_SERVER_LOG                 "[sle uart server]"

static void ssaps_server_read_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_read_cb_t *read_cb_para,
    errcode_t status)
{
    osal_printk("%s ssaps read request cbk callback server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, read_cb_para->handle, status);
}

static void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para,
    errcode_t status)
{
    osal_printk("%s ssaps write request callback cbk server_id:%x, conn_id:%x, handle:%x, status:%x\r\n",
        SLE_UART_SERVER_LOG, server_id, conn_id, write_cb_para->handle, status);
    
    if ((write_cb_para->length > 0) && write_cb_para->value) {
        osal_printk("\n Received client data: %.*s\r\n", write_cb_para->length, (char*)write_cb_para->value);
        
        // 如果客户端发送'0'，发送当前数据
        if (write_cb_para->value[0] == '0') {
            send_current_string();
        } else {
            uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)write_cb_para->value, write_cb_para->length, 0);
        }
    }
}

// 串口中断处理函数：处理字符串数据
static void sle_uart_server_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    uint16_t safe_length = (length >= SLE_UART_TRANSFER_SIZE) ? SLE_UART_TRANSFER_SIZE - 1 : length;
     
     memcpy(g_uart_string_buffer, buffer, safe_length);
     g_uart_string_buffer[safe_length] = '\0';
     g_uart_data_length = safe_length;

    osal_printk("%s Received string: %s\n", SLE_UART_SERVER_LOG, g_uart_string_buffer);
    osal_printk("%s Saved %d bytes (strlen: %d)\n", SLE_UART_SERVER_LOG, safe_length, strlen(g_uart_string_buffer));
    
    osal_printk("%s Data saved. Press button to send.\r\n", SLE_UART_SERVER_LOG);
}

// 发送当前字符串数据
static void send_current_string(void)//g_uart_string_buffer
{
    if (g_uart_data_length > 0 && sle_uart_client_is_connected()) {
        // 确保字符串以'\0'结尾
        if (g_uart_string_buffer[g_uart_data_length] != '\0') {
            g_uart_string_buffer[g_uart_data_length] = '\0';
        }
        
        // 发送字符串数据
        sle_uart_server_send_report_by_handle((uint8_t*)g_uart_string_buffer, g_uart_data_length);
        
        osal_printk("%s Sent string: %s\n", SLE_UART_SERVER_LOG, g_uart_string_buffer);
        osal_printk("%s Sent %d bytes\n", SLE_UART_SERVER_LOG, g_uart_data_length);
    } else if (!sle_uart_client_is_connected()) {
        osal_printk("%s Client not connected\n", SLE_UART_SERVER_LOG);
    } else {
        osal_printk("%s No data to send\n", SLE_UART_SERVER_LOG);
    }
}

// 解析坐标并计算距离平方
static bool check_distance_and_trigger(void)
{
    char temp[4] = {0}; 
    //  x1 
    memcpy(temp, g_uart_string_buffer, 3);
    x1 = atoi(temp);
    //  y1 
    memcpy(temp, g_uart_string_buffer + 3, 3);
    y1 = atoi(temp);
    //  x2 
    memcpy(temp, g_uart_string_buffer + 6, 3);
    x2 = atoi(temp);
    //  y2
    memcpy(temp, g_uart_string_buffer + 9, 3);
    y2 = atoi(temp);
    // 计算距离
    
    int  distance_squared=9001;
    if (!((x1==0&&y1==0)||(x2==0&&y2==0)))
    {
        int dx = x1 - x2;
        int dy = y1 - y2;
        distance_squared = dx * dx + dy * dy;
    }
    
    if(distance_squared < 6000){
        osal_printk("%s Distance squared: %d\n", SLE_UART_SERVER_LOG, distance_squared);
        }
    return (distance_squared < 6000);
}

static void send_stop_string(void)//stop_str
{

        // 发送stop_str
        sle_uart_server_send_report_by_handle((uint8_t*)stop_str, 12);
        osal_printk(" Sent stop string");

}




static void sle_uart_server_create_msgqueue(void)
{
    if (osal_msg_queue_create("sle_uart_server_msgqueue", SLE_UART_SERVER_MSG_QUEUE_LEN, \
        (unsigned long *)&g_sle_uart_server_msgqueue_id, 0, SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE) != OSAL_SUCCESS) {
        osal_printk("%s Message queue create failed!\n", SLE_UART_SERVER_LOG);
    }
}

static void sle_uart_server_delete_msgqueue(void)
{
    osal_msg_queue_delete(g_sle_uart_server_msgqueue_id);
}

static void sle_uart_server_write_msgqueue(uint8_t *buffer_addr, uint16_t buffer_size)
{
    osal_msg_queue_write_copy(g_sle_uart_server_msgqueue_id, (void *)buffer_addr, \
                              (uint32_t)buffer_size, 0);
}

static int32_t sle_uart_server_receive_msgqueue(uint8_t *buffer_addr, uint32_t *buffer_size)
{
    return osal_msg_queue_read_copy(g_sle_uart_server_msgqueue_id, (void *)buffer_addr, \
                                    buffer_size, SLE_UART_SERVER_QUEUE_DELAY);
}

static void sle_uart_server_rx_buf_init(uint8_t *buffer_addr, uint32_t *buffer_size)
{
    *buffer_size = SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE;
    (void)memset_s(buffer_addr, *buffer_size, 0, *buffer_size);
}

static void *sle_uart_server_task(const char *arg)
{
    unused(arg);
    uint8_t rx_buf[SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE] = {0};
    uint32_t rx_length = SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE;
    uint8_t sle_connect_state[] = "sle_dis_connect";
    
    // 初始化按键
    init_button();

    // 初始化字符串缓冲区
    memset(g_uart_string_buffer, 0, sizeof(g_uart_string_buffer));
    g_uart_data_length = 0;

    sle_uart_server_create_msgqueue();
    sle_uart_server_register_msg(sle_uart_server_write_msgqueue);
    sle_uart_server_init(ssaps_server_read_request_cbk, ssaps_server_write_request_cbk);

    /* UART pinmux. */
    uart_init_pin();

    /* UART init config. */
    uart_init_config();

    uapi_uart_unregister_rx_callback(CONFIG_SLE_UART_BUS);
    errcode_t ret = uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS,
                                                   UART_RX_CONDITION_FULL_OR_IDLE,
                                                   1, sle_uart_server_read_int_handler);
    if (ret != ERRCODE_SUCC) {
        osal_printk("%s Register uart callback fail.[%x]\r\n", SLE_UART_SERVER_LOG, ret);
        return NULL;
    }
    
    osal_printk("%s Server started. Press button1 to send data.\n", SLE_UART_SERVER_LOG);
    osal_printk("%s String buffer size: %d bytes\n", SLE_UART_SERVER_LOG, SLE_UART_TRANSFER_SIZE);
    
    while (1) {
        // 消息队列处理
        uint32_t rx_length = sizeof(rx_buf);
        int32_t ret = osal_msg_queue_read_copy(
            g_sle_uart_server_msgqueue_id, 
            (void *)rx_buf, 
            &rx_length, 
            0  // 非阻塞读取
        );
        
        if (ret == OSAL_SUCCESS) {
            if (strncmp((const char *)rx_buf, (const char *)sle_connect_state, sizeof(sle_connect_state)) == 0) {
                ret = sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
                if (ret != ERRCODE_SLE_SUCCESS) {
                    osal_printk("%s Start announce failed: %02x\r\n", SLE_UART_SERVER_LOG, ret);
                }
            }
        }
        
        // 检测按键1按下
        if (isr_flag1) {
            osDelay(50);
            if (isr_flag1) {
                osal_printk("%s Button1 pressed. Sending string data...\n", SLE_UART_SERVER_LOG);
                send_current_string();
                isr_flag1 = false;
                check = true;
            }
        }
    if (check){
            if (g_uart_data_length >= 12) {
                if(check_distance_and_trigger()){
                    send_stop_string();
                    check = false;
                }
            }
            
            osal_msleep(50);
        } else {
            osal_msleep(50);
        }
    }
    sle_uart_server_delete_msgqueue();
    return NULL;
}

static void sle_uart_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_server_task, 0, "SLEUartServerTask",
                                      SLE_UART_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
    }
    osal_kthread_unlock();
}

/* Run the sle_uart_entry. */
app_run(sle_uart_entry);