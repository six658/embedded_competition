

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "soc_osal.h"
#include "osal_debug.h"
#include "uart.h"
#include "pinctrl.h"
#include "gpio.h"
#include "common_def.h"
#include "cmsis_os2.h"
#include "cJSON.h"
#include "uwb_receiver.h"
#include "app_init.h"
#include "hal_dma.h"
#include "dma.h"
#include "securec.h"


#define UWB_UART_BUS            UART_BUS_2
#define UWB_UART_BAUDRATE       115200
#define UWB_UART_DATA_BITS      UART_DATA_BIT_8
#define UWB_UART_STOP_BITS      UART_STOP_BIT_1
#define UWB_UART_PARITY         UART_PARITY_NONE


#define UWB_UART_TX_PIN         (pin_t)7
#define UWB_UART_RX_PIN         (pin_t)8
#define UWB_UART_TX_PIN_MODE    (pin_mode_t)2
#define UWB_UART_RX_PIN_MODE    (pin_mode_t)2


#define UWB_RX_BUFFER_SIZE      2048
#define UWB_JSON_MAX_SIZE       512
#define RING_BUFFER_SIZE        512
#define UWB_TASK_STACK_SIZE     4096


typedef struct {
    uint8_t buffer[RING_BUFFER_SIZE];
    volatile uint32_t head;
    volatile uint32_t tail;
    volatile uint32_t count;
} ring_buffer_t;


static uint8_t g_uwb_rx_buffer[UWB_RX_BUFFER_SIZE];
static bool g_uwb_initialized = false;
static uwb_data_callback_t g_uwb_data_callback = NULL;
static ring_buffer_t g_ring_buffer = {0};
static osal_semaphore g_uwb_data_sem;
static osal_task *g_uwb_task_handle = NULL;


static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_uwb_rx_buffer,
    .rx_buffer_size = UWB_RX_BUFFER_SIZE
};


static bool uwb_parse_json_data(const char *json_str, uwb_data_t *uwb_data);
static void uwb_uart_rx_callback(const void *buffer, uint16_t length, bool error);
static errcode_t uwb_uart_dma_init(void);
static void uwb_write_to_ring_buffer(const uint8_t *data, uint32_t length);
static uint32_t uwb_read_from_ring_buffer(uint8_t *data, uint32_t max_length);
static void uwb_data_task(void);
static bool uwb_find_and_process_json(void);


static void uwb_write_to_ring_buffer(const uint8_t *data, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        if (g_ring_buffer.count < RING_BUFFER_SIZE) {
            g_ring_buffer.buffer[g_ring_buffer.head] = data[i];
            g_ring_buffer.head = (g_ring_buffer.head + 1) % RING_BUFFER_SIZE;
            g_ring_buffer.count++;
        } else {
            
            g_ring_buffer.buffer[g_ring_buffer.head] = data[i];
            g_ring_buffer.head = (g_ring_buffer.head + 1) % RING_BUFFER_SIZE;
            g_ring_buffer.tail = (g_ring_buffer.tail + 1) % RING_BUFFER_SIZE;
        }
    }
}


static uint32_t uwb_read_from_ring_buffer(uint8_t *data, uint32_t max_length)
{
    uint32_t read_count = 0;
    
    while (g_ring_buffer.count > 0 && read_count < max_length) {
        data[read_count] = g_ring_buffer.buffer[g_ring_buffer.tail];
        g_ring_buffer.tail = (g_ring_buffer.tail + 1) % RING_BUFFER_SIZE;
        g_ring_buffer.count--;
        read_count++;
    }
    
    return read_count;
}


static bool uwb_parse_json_data(const char *json_str, uwb_data_t *uwb_data)
{
    if (json_str == NULL || uwb_data == NULL) {
        return false;
    }
    
    cJSON *json = cJSON_Parse(json_str);
    if (json == NULL) {
        return false;
    }
    
    cJSON *twr = cJSON_GetObjectItem(json, "TWR");
    if (twr == NULL) {
        cJSON_Delete(json);
        return false;
    }

    uwb_data->twr.D = cJSON_GetObjectItem(twr, "D") ? cJSON_GetObjectItem(twr, "D")->valueint : 0;
    uwb_data->twr.Xcm = cJSON_GetObjectItem(twr, "Xcm") ? cJSON_GetObjectItem(twr, "Xcm")->valueint : 0;
    uwb_data->twr.Ycm = cJSON_GetObjectItem(twr, "Ycm") ? cJSON_GetObjectItem(twr, "Ycm")->valueint : 0;
    
    
    uwb_data->valid = (cJSON_GetObjectItem(twr, "D") != NULL);

    cJSON_Delete(json);
    return uwb_data->valid;
}


static bool uwb_find_and_process_json(void)
{
    static char accumulate_buffer[UWB_JSON_MAX_SIZE * 2] = {0};
    static uint16_t accumulate_idx = 0;
    
    uint8_t temp_buffer[256];
    uint32_t read_length = uwb_read_from_ring_buffer(temp_buffer, sizeof(temp_buffer) - 1);
    
    if (read_length == 0) {
        return false;
    }
    
    temp_buffer[read_length] = '\0';
    
    
    if (accumulate_idx + read_length >= sizeof(accumulate_buffer)) {
        accumulate_idx = 0;
    }
    
    
    if (memcpy_s(&accumulate_buffer[accumulate_idx], sizeof(accumulate_buffer) - accumulate_idx, 
                 temp_buffer, read_length) != EOK) {
        return false;
    }
    accumulate_idx += read_length;
    accumulate_buffer[accumulate_idx] = '\0';
    
    
    char *packet_start = accumulate_buffer;
    char *packet_end;
    bool found_packet = false;

    while ((packet_end = strstr(packet_start, "\r\n")) != NULL) {
        *packet_end = '\0';

        char *json_start = strchr(packet_start, '{');
        if (json_start != NULL) {
            uwb_data_t parsed_data = {0};
            if (uwb_parse_json_data(json_start, &parsed_data)) {
                
                if (parsed_data.twr.D > 0 && parsed_data.twr.D < 10000) { 
                    if (g_uwb_data_callback != NULL) {
                        g_uwb_data_callback(&parsed_data);
                    }
                }
                found_packet = true;
            }
        }
        
        packet_start = packet_end + 2; // 跳过 "\r\n"
    }
    
    
    if (packet_start < accumulate_buffer + accumulate_idx) {
        uint16_t remaining = accumulate_idx - (packet_start - accumulate_buffer);
        if (remaining > 0) {
            memmove(accumulate_buffer, packet_start, remaining);
            accumulate_idx = remaining;
        } else {
            accumulate_idx = 0;
        }
    } else {
        accumulate_idx = 0;
    }
    
    return found_packet;
}


static void uwb_uart_rx_callback(const void *buffer, uint16_t length, bool error)
{
    if (error || buffer == NULL || length == 0) {
        return;
    }

    
    uwb_write_to_ring_buffer((const uint8_t *)buffer, length);
    
    
    osal_sem_up(&g_uwb_data_sem);
}


static void uwb_data_task(void)
{
    printf("[UWB] 数据处理任务启动\r\n");
    
    while (1) {
        
        if (osal_sem_down_timeout(&g_uwb_data_sem, 1000) == OSAL_SUCCESS) {
            
            while (uwb_find_and_process_json()) {
                
            }
        }
        
        
        osal_msleep(1);
    }
}


static errcode_t uwb_uart_dma_init(void)
{
    errcode_t ret;
    
    
    uapi_pin_set_mode(UWB_UART_RX_PIN, UWB_UART_RX_PIN_MODE);
    uapi_pin_set_mode(UWB_UART_TX_PIN, UWB_UART_TX_PIN_MODE);
    printf("[UWB] UART引脚配置完成: RX=%d (MODE %d), TX=%d (MODE %d)\r\n", 
           UWB_UART_RX_PIN, UWB_UART_RX_PIN_MODE, UWB_UART_TX_PIN, UWB_UART_TX_PIN_MODE);

    
    uapi_dma_init();
    uapi_dma_open();
    printf("[UWB] DMA初始化完成\r\n");

    
    uart_pin_config_t pin_config = {
        .tx_pin = UWB_UART_TX_PIN, .rx_pin = UWB_UART_RX_PIN,
        .cts_pin = PIN_NONE, .rts_pin = PIN_NONE
    };
    uart_attr_t uart_attr = {
        .baud_rate = UWB_UART_BAUDRATE, .data_bits = UWB_UART_DATA_BITS,
        .stop_bits = UWB_UART_STOP_BITS, .parity = UWB_UART_PARITY
    };
    uart_extra_attr_t extra_attr = {
        .tx_dma_enable = false, .rx_dma_enable = true,
        .tx_int_threshold = UART_FIFO_INT_TX_LEVEL_EQ_0_CHARACTER,
        .rx_int_threshold = UART_FIFO_INT_RX_LEVEL_1_8
    };

    uapi_uart_deinit(UWB_UART_BUS);
    ret = uapi_uart_init(UWB_UART_BUS, &pin_config, &uart_attr, &extra_attr, &g_app_uart_buffer_config);
    if (ret != ERRCODE_SUCC) {
        printf("[UWB] UART初始化失败: %d\r\n", ret);
        return ret;
    }

    
    ret = uapi_uart_register_rx_callback(UWB_UART_BUS, 
                                         UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE,
                                         1, 
                                         uwb_uart_rx_callback);
    if (ret != ERRCODE_SUCC) {
        printf("[UWB] UART接收回调注册失败: %d\r\n", ret);
        uapi_uart_deinit(UWB_UART_BUS);
        return ret;
    }

    printf("[UWB] UART & DMA初始化成功, Bus=%d, Baud=%d\r\n", UWB_UART_BUS, UWB_UART_BAUDRATE);
    return ERRCODE_SUCC;
}


errcode_t uwb_receiver_init(void)
{
    if (g_uwb_initialized) {
        return ERRCODE_SUCC;
    }
    
    printf("[UWB] 开始初始化UWB接收器...\r\n");
    
    
    memset_s(&g_ring_buffer, sizeof(g_ring_buffer), 0, sizeof(g_ring_buffer));
    
    
    errcode_t ret = osal_sem_init(&g_uwb_data_sem, 0);
    if (ret != OSAL_SUCCESS) {
        printf("[UWB] 信号量初始化失败: %d\r\n", ret);
        return ERRCODE_FAIL;
    }
    
    ret = uwb_uart_dma_init();
    if (ret != ERRCODE_SUCC) {
        printf("[UWB] 核心驱动(UART/DMA)初始化失败!\r\n");
        osal_sem_destroy(&g_uwb_data_sem);
        return ret;
    }
    
    
    osal_kthread_lock();
    g_uwb_task_handle = osal_kthread_create((osal_kthread_handler)uwb_data_task, NULL, "uwb_data_task", UWB_TASK_STACK_SIZE);
    if (g_uwb_task_handle == NULL) {
        printf("[UWB] UWB数据处理任务创建失败\r\n");
        osal_kthread_unlock();
        osal_sem_destroy(&g_uwb_data_sem);
        return ERRCODE_FAIL;
    }
    
    
    ret = osal_kthread_set_priority(g_uwb_task_handle, 25); 
    if (ret != OSAL_SUCCESS) {
        printf("[UWB] 设置任务优先级失败: %d\r\n", ret);
        osal_kthread_destroy(g_uwb_task_handle, 0);
        g_uwb_task_handle = NULL;
        osal_kthread_unlock();
        osal_sem_destroy(&g_uwb_data_sem);
        return ERRCODE_FAIL;
    }
    osal_kthread_unlock();
    
    g_uwb_initialized = true;
    printf("[UWB] UWB接收器初始化成功!\r\n");
    return ERRCODE_SUCC;
}


void uwb_receiver_deinit(void)
{
    if (!g_uwb_initialized) {
        return;
    }
    
    
    if (g_uwb_task_handle != NULL) {
        osal_kthread_destroy(g_uwb_task_handle, 0);
        g_uwb_task_handle = NULL;
    }
    
    uapi_uart_deinit(UWB_UART_BUS);
    osal_sem_destroy(&g_uwb_data_sem);
    g_uwb_initialized = false;
    printf("[UWB] UWB接收器已去初始化\r\n");
}


bool uwb_receiver_is_initialized(void)
{
    return g_uwb_initialized;
}


errcode_t uwb_receiver_register_callback(uwb_data_callback_t callback)
{
    if (callback == NULL) {
        return ERRCODE_INVALID_PARAM;
    }
    g_uwb_data_callback = callback;
    printf("[UWB] 数据回调函数注册成功\r\n");
    return ERRCODE_SUCC;
}


errcode_t uwb_set_module_state(bool enable_ranging)
{
    
    if (enable_ranging) {
        // uapi_uart_write(UWB_UART_BUS, "RANGING_ON", 10, 0);
        printf("[UWB_CTRL] 已发送 '开始测距' 命令 (模拟)\r\n");
    } else {
        // uapi_uart_write(UWB_UART_BUS, "RANGING_OFF", 11, 0);
        printf("[UWB_CTRL] 已发送 '进入空闲' 命令 (模拟)\r\n");
    }
    return ERRCODE_SUCC;
} 