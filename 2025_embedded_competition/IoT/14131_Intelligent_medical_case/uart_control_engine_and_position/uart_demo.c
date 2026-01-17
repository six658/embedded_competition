/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: UART Sample Source. \n
 *
 * History: \n
 * 2023-06-29, Create file. \n
 */
#include "pinctrl.h"
#include "soc_osal.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "mconfig.h"
#include "hal_gpio.h"
#include "gpio.h"
#include "string.h"

#define UART_BAUDRATE                      9600
#define UART_DATA_BITS                     3
#define UART_STOP_BITS                     1
#define UART_PARITY_BIT                    0
#define UART_TRANSFER_SIZE                 10
#define UART_send_size                     22
#define CONFIG_UART_INT_WAIT_MS            5
#define BLINKY_TASK_STACK_SIZE    0x1000
#define BLINKY_TASK_PRIO          (osPriority_t)(17)

#define UART_RX_CAR_SIZE                   5

#define UART_TASK_STACK_SIZE               0x1000
#define UART_TASK_DURATION_MS              1000
#define UART_TASK_PRIO                     (osPriority_t)(17)
#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
static uint8_t g_app_uart_tx_buff[UART_send_size] = "page1.t5.txt=\"29.7\"\xff\xff\xff";
#endif
static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = { 0 };
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
static uint8_t g_app_uart_int_rx_flag = 0;
#endif
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};


static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity = UART_PARITY_BIT
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_UART_BUS_ID); 
    uapi_uart_init(CONFIG_UART_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);

}

#if defined(CONFIG_UART_INT_TRANSFER_MODE)
static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART_BUS_ID);
        return;
    }

    uint8_t *buff = (uint8_t *)buffer;
    if (memcpy_s(g_app_uart_rx_buff, length, buff, length) != EOK) {
        osal_printk("uart%d int mode data copy fail!\r\n", CONFIG_UART_BUS_ID);
        return;
    }
    g_app_uart_int_rx_flag = 1;
}

static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    uint8_t *buff = (void *)buffer;
    for (uint32_t i = 0; i < length; i++) {
        osal_printk("uart%d write data[%d] = %d\r\n", CONFIG_UART_BUS_ID, i, buff[i]);
    }
    
}
#endif

static void *uart_task(const char *arg)
{
    unused(arg);
    /* UART pinmux. */
    app_uart_init_pin();

    /* UART init config. */
    app_uart_init_config();

#if defined(CONFIG_UART_INT_TRANSFER_MODE)
    osal_printk("uart%d int mode register receive callback start!\r\n", CONFIG_UART_BUS_ID);
    if (uapi_uart_register_rx_callback(CONFIG_UART_BUS_ID, UART_RX_CONDITION_FULL_OR_IDLE,
                                       1, app_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", CONFIG_UART_BUS_ID);
    }
#endif

    while (1) {
        osal_msleep(UART_TASK_DURATION_MS);
#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
        osal_printk("uart%d poll mode send start!, len = %d\r\n", CONFIG_UART_BUS_ID, sizeof(g_app_uart_rx_buff));
        (void)uapi_watchdog_kick();
        if (uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_buff, UART_send_size, 0) == UART_TRANSFER_SIZE) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART_BUS_ID);
        }
        if (uapi_uart_read(CONFIG_UART_BUS_ID, g_app_uart_rx_buff, UART_TRANSFER_SIZE, 0) > 0) {
            osal_printk("uart%d poll mode receive succ!, g_app_uart_rx_buff = %s\r\n", CONFIG_UART_BUS_ID,
                        g_app_uart_rx_buff);
            uapi_pin_set_mode(7, PIN_MODE_0);
            uapi_gpio_set_dir(7, GPIO_DIRECTION_OUTPUT);
            uapi_gpio_set_val(7, GPIO_LEVEL_LOW);
            uapi_pin_set_mode(8, PIN_MODE_0);
            uapi_gpio_set_dir(8, GPIO_DIRECTION_OUTPUT);
            uapi_gpio_set_val(8, GPIO_LEVEL_LOW);            
            uapi_pin_set_mode(9, PIN_MODE_0);
            uapi_gpio_set_dir(9, GPIO_DIRECTION_OUTPUT);
            uapi_gpio_set_val(9, GPIO_LEVEL_LOW);
            uapi_pin_set_mode(10, PIN_MODE_0);
            uapi_gpio_set_dir(10, GPIO_DIRECTION_OUTPUT);
            uapi_gpio_set_val(10, GPIO_LEVEL_LOW);
            if (strcmp((const char *)g_app_uart_rx_buff, "F")==0)
            {
            uapi_gpio_set_val(7, GPIO_LEVEL_HIGH);
            uapi_gpio_set_val(8, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(9, GPIO_LEVEL_HIGH);
            uapi_gpio_set_val(10, GPIO_LEVEL_LOW);
            }
            if (strcmp((const char *)g_app_uart_rx_buff, "L")==0)
            {
            uapi_gpio_set_val(7, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(8, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(9, GPIO_LEVEL_HIGH);
            uapi_gpio_set_val(10, GPIO_LEVEL_LOW);
            }
            if (strcmp((const char *)g_app_uart_rx_buff, "R")==0)
            {
            uapi_gpio_set_val(7, GPIO_LEVEL_HIGH);
            uapi_gpio_set_val(8, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(9, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(10, GPIO_LEVEL_LOW);
            }
            /*if (strcmp((const char *)g_app_uart_rx_buff, "S")==0)
            {
            uapi_gpio_set_val(7, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(8, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(9, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(10, GPIO_LEVEL_LOW);
            osal_msleep(30000);
            }*/
        }


#endif
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
        while (g_app_uart_int_rx_flag != 1) {
            osal_msleep(CONFIG_UART_INT_WAIT_MS);
        }
        g_app_uart_int_rx_flag = 0;
        osal_printk("uart%d int mode send back!\r\n", CONFIG_UART_BUS_ID);
        if (uapi_uart_write_int(CONFIG_UART_BUS_ID, g_app_uart_rx_buff, UART_TRANSFER_SIZE, 0,
                                app_uart_write_int_handler) == ERRCODE_SUCC) {
            osal_printk("uart%d int mode send back succ!\r\n", CONFIG_UART_BUS_ID);
        }
#endif
    }

    return NULL;
}

static void *blinky_task(const char *arg)
{
    unused(arg);
    uapi_pin_set_mode(0, PIN_MODE_0);
    uapi_gpio_set_dir(0, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(0, GPIO_LEVEL_LOW);

    return NULL;
}

static void blinky_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "BlinkyTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = BLINKY_TASK_STACK_SIZE;
    attr.priority = BLINKY_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)blinky_task, NULL, &attr) == NULL) {
        /* Create task fail. */
    }
}

static void uart_entry(void)
{
    uapi_pin_set_mode(2, PIN_MODE_0);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(2, GPIO_LEVEL_LOW);
    blinky_entry();
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)uart_task, 0, "UartTask", UART_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, UART_TASK_PRIO);
        osal_kfree(task_handle);
    }
    /*char stringcmp[2];
    stringcmp[0]=g_app_uart_rx_buff;
    stringcmp[1]="F";*/
    if (strcmp((const char *)g_app_uart_rx_buff, "F")==1)
    {
        uapi_gpio_set_val(2, GPIO_LEVEL_HIGH);
        osal_msleep(1000);
        uapi_gpio_set_val(2, GPIO_LEVEL_LOW);
    }
    
    osal_kthread_unlock();
}

/* Run the uart_entry. */
app_run(uart_entry);