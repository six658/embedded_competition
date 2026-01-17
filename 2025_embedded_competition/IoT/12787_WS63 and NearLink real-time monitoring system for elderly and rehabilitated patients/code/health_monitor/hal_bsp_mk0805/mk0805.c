
#include "mk0805.h"
#include <stdio.h>
#include <string.h>
#include "pinctrl.h"
#include "cmsis_os2.h"
#include "securec.h"
#include "osal_debug.h"


#define MK0805_TAG                 "MK0805"
#define MK0805_MAX_RETRY           3       
#define MK0805_RETRY_DELAY         100     
#define MK0805_INVALID_VALUE       0xFF    


static uint8_t g_tx_buffer[MK0805_CMD_LENGTH] = {0xFD, 0x01, 0x00, 0x00, 0x00, 0x00}; 
static uint8_t g_rx_buffer[MK0805_FRAME_LENGTH] = {0}; 
static bool g_is_initialized = false; 
static bool g_rx_complete = false; 
static void (*g_data_callback)(mk0805_data_t *data) = NULL; 
static mk0805_data_t g_last_valid_data = {0}; 


static uart_buffer_config_t g_uart_buffer_config = {
    .rx_buffer = g_rx_buffer,
    .rx_buffer_size = MK0805_FRAME_LENGTH
};


static errcode_t mk0805_uart_init(void);
static errcode_t mk0805_uart_deinit(void);
static errcode_t mk0805_gpio_init(void);


void mk0805_receive_callback(const void *buffer, uint16_t length, bool error)
{
    mk0805_data_t data = {0};

    if (error || buffer == NULL || length == 0) {
        osal_printk("MK0805: 接收错误\n");
        return;
    }

    
    osal_printk("MK0805: 接收到数据, 长度: %d\n", length);
    for (int i = 0; i < length && i < MK0805_FRAME_LENGTH; i++) {
        osal_printk("0x%02X ", ((uint8_t *)buffer)[i]);
    }
    osal_printk("\n");

    
    if (memcpy_s(g_rx_buffer, MK0805_FRAME_LENGTH, buffer, length) != EOK) {
        osal_printk("MK0805: 内存复制错误\n");
        return;
    }
    
    
    if (mk0805_parse_data(g_rx_buffer, length, &data) == ERRCODE_SUCC) {
        
        if (mk0805_is_data_valid(&data)) {
            g_last_valid_data = data;
            
            
            if (g_data_callback != NULL) {
                g_data_callback(&data);
            }
            
            
            osal_printk("MK0805: 有效数据 - 收缩压: %d, 舒张压: %d, 心率: %d\n", 
                      data.systolic, data.diastolic, data.heartRate);
        } else {
            osal_printk("MK0805: 无效数据\n");
        }
    }
    
    g_rx_complete = true;
    
    
    uapi_uart_register_rx_callback(MK0805_UART_BUS, UART_RX_CONDITION_MASK_IDLE, 1, mk0805_receive_callback);
}


static errcode_t mk0805_gpio_init(void)
{
    
    if (uapi_pin_set_mode(MK0805_TX_PIN, PIN_MODE_2) != 0 || 
        uapi_pin_set_mode(MK0805_RX_PIN, PIN_MODE_2) != 0) {
        osal_printk("MK0805: GPIO初始化失败\n");
        return ERRCODE_GPIO_ERROR;
    }
    
    printf("MK0805: GPIO配置成功 - TX引脚: %d(MODE_2), RX引脚: %d(MODE_2)\r\n", 
           MK0805_TX_PIN, MK0805_RX_PIN);
    
    return ERRCODE_SUCC;
}


static errcode_t mk0805_uart_init(void)
{
    uart_attr_t attr = {
        .baud_rate = MK0805_BAUD_RATE,
        .data_bits = MK0805_DATA_BITS,
        .stop_bits = MK0805_STOP_BITS,
        .parity = MK0805_PARITY
    };
    
    uart_pin_config_t pin_config = {
        .tx_pin = MK0805_TX_PIN,
        .rx_pin = MK0805_RX_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    
    
    uapi_uart_deinit(MK0805_UART_BUS);
    
    
    int ret = uapi_uart_init(MK0805_UART_BUS, &pin_config, &attr, NULL, &g_uart_buffer_config);
    if (ret != 0) {
        osal_printk("MK0805: UART初始化失败, ret = %d\n", ret);
        return ERRCODE_UART_ERROR;
    }
    
    
    osal_printk("MK0805: UART配置 - 总线: %d, 波特率: %d, RX引脚: %d(MODE_2), TX引脚: %d(MODE_2)\n", 
              MK0805_UART_BUS, MK0805_BAUD_RATE, MK0805_RX_PIN, MK0805_TX_PIN);
    
    
    ret = uapi_uart_register_rx_callback(MK0805_UART_BUS, UART_RX_CONDITION_MASK_IDLE, 1, mk0805_receive_callback);
    if (ret != 0) {
        osal_printk("MK0805: 注册UART接收回调失败, ret = %d\n", ret);
        uapi_uart_deinit(MK0805_UART_BUS);
        return ERRCODE_UART_ERROR;
    }
    
    return ERRCODE_SUCC;
}


static errcode_t mk0805_uart_deinit(void)
{
    int ret = uapi_uart_deinit(MK0805_UART_BUS);
    if (ret != 0) {
        osal_printk("MK0805: UART反初始化失败, ret = %d\n", ret);
        return ERRCODE_UART_ERROR;
    }
    
    return ERRCODE_SUCC;
}


errcode_t mk0805_init(void)
{
    if (g_is_initialized) {
        return ERRCODE_SUCC;
    }
    
    
    errcode_t ret = mk0805_gpio_init();
    if (ret != ERRCODE_SUCC) {
        return ret;
    }
    
    
    ret = mk0805_uart_init();
    if (ret != ERRCODE_SUCC) {
        return ret;
    }
    
    
    memset_s(g_rx_buffer, sizeof(g_rx_buffer), 0, sizeof(g_rx_buffer));
    memset_s(&g_last_valid_data, sizeof(g_last_valid_data), 0, sizeof(g_last_valid_data));
    
    g_is_initialized = true;
    osal_printk("MK0805: 初始化成功\n");
    
    
    mk0805_request_data();
    
    return ERRCODE_SUCC;
}


errcode_t mk0805_deinit(void)
{
    if (!g_is_initialized) {
        return ERRCODE_SUCC;
    }
    
    
    errcode_t ret = mk0805_uart_deinit();
    if (ret != ERRCODE_SUCC) {
        return ret;
    }
    
    g_is_initialized = false;
    g_data_callback = NULL;
    
    osal_printk("MK0805: 反初始化成功\n");
    
    return ERRCODE_SUCC;
}


errcode_t mk0805_request_data(void)
{
    if (!g_is_initialized) {
        return ERRCODE_NOT_INIT;
    }
    
    
    g_rx_complete = false;
    
    
    osal_printk("MK0805: 发送命令: ");
    for (int i = 0; i < MK0805_CMD_LENGTH; i++) {
        osal_printk("0x%02X ", g_tx_buffer[i]);
    }
    osal_printk("\n");
    
    int ret = uapi_uart_write(MK0805_UART_BUS, g_tx_buffer, MK0805_CMD_LENGTH, 0);
    if (ret <= 0) {
        osal_printk("MK0805: 发送命令失败, ret = %d\n", ret);
        return ERRCODE_UART_ERROR;
    }
    
    return ERRCODE_SUCC;
}


errcode_t mk0805_receive_data(mk0805_data_t *data, uint32_t timeout)
{
    if (!g_is_initialized || data == NULL) {
        return ERRCODE_INVALID_PARAM;
    }
    
    
    uint32_t start_time = osKernelGetTickCount();
    while (!g_rx_complete) {
        osDelay(1);
        if (osKernelGetTickCount() - start_time > timeout) {
            osal_printk("MK0805: 接收数据超时\n");
            return ERRCODE_TIMEOUT;
        }
    }
    
    g_rx_complete = false;
    
    
    return mk0805_parse_data(g_rx_buffer, MK0805_FRAME_LENGTH, data);
}


errcode_t mk0805_parse_data(const uint8_t *buffer, uint16_t length, mk0805_data_t *data)
{
    if (buffer == NULL || data == NULL || length < MK0805_FRAME_LENGTH) {
        return ERRCODE_INVALID_PARAM;
    }
    
    
    if (buffer[0] != MK0805_FRAME_HEADER) {
        osal_printk("MK0805: 无效的帧头 0x%02X, 期望 0x%02X\n", buffer[0], MK0805_FRAME_HEADER);
        return ERRCODE_DATA_ERROR;
    }
    
    
    data->systolic = buffer[1];
    data->diastolic = buffer[2];
    data->heartRate = buffer[3];
    
    return ERRCODE_SUCC;
}


bool mk0805_is_data_valid(const mk0805_data_t *data)
{
    if (data == NULL) {
        return false;
    }
    
    
    
    if (data->systolic == MK0805_INVALID_VALUE || 
        data->diastolic == MK0805_INVALID_VALUE || 
        data->heartRate == MK0805_INVALID_VALUE) {
        osal_printk("MK0805: 无效值检测 - 收缩压: %d, 舒张压: %d, 心率: %d\n", 
                  data->systolic, data->diastolic, data->heartRate);
        return false;
    }
    
    
    if (data->systolic < 50 || data->systolic > 250 || 
        data->diastolic < 30 || data->diastolic > 150 || 
        data->heartRate < 30 || data->heartRate > 200) {
        osal_printk("MK0805: 超出范围值 - 收缩压: %d, 舒张压: %d, 心率: %d\n", 
                  data->systolic, data->diastolic, data->heartRate);
        return false;
    }
    
    return true;
}


errcode_t mk0805_register_data_callback(void (*callback)(mk0805_data_t *data))
{
    if (!g_is_initialized) {
        return ERRCODE_NOT_INIT;
    }
    
    g_data_callback = callback;
    
    return ERRCODE_SUCC;
}


errcode_t mk0805_get_last_valid_data(mk0805_data_t *data)
{
    if (data == NULL) {
        return ERRCODE_INVALID_PARAM;
    }
    
    if (!g_is_initialized) {
        return ERRCODE_NOT_INIT;
    }
    
    
    *data = g_last_valid_data;
    
    return ERRCODE_SUCC;
}
