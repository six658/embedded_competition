/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: SLE UART Client Sample Source. \n
 *
 * History: \n
 * 2023-07-17, Create file. \n
 */
/*
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"

#include "chuangan.h"
#include "gpio.h"
#include "bj.h"
#include "duoji.h"
#include "guang.h"

#define TASKS_TEST_TASK_STACK_SIZE    0x3000
#define TASKS_TEST_TASK_PRIO          (osPriority_t)(17)
#define TASKS_TEST_DURATION_MS        1000
#define SLE_UART_TASK_PRIO                  28
#define SLE_UART_TASK_DURATION_MS           2000
#define SLE_UART_BAUDRATE                   115200
#define SLE_UART_TRANSFER_SIZE              512
#define SLE_UART_TASK_STACK_SIZE            0x600

#define SLE_UART_CLIENT_LOG                 "[sle uart client]"
#define CONFIG_SLE_UART_BUS 0
#define CONFIG_UART_TXD_PIN 15
#define CONFIG_UART_RXD_PIN 16

static uint8_t g_app_uart_rx_buff[SLE_UART_TRANSFER_SIZE] = { 0 };
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = SLE_UART_TRANSFER_SIZE
};

static void uart_init_pin(void)
{
    if (CONFIG_SLE_UART_BUS == 0) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
    } else if (CONFIG_SLE_UART_BUS == 1) {
        uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
        uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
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

//客户端 读
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    //uint8_t num = *(data->data);

    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data_C_1 : %s\r\n", data->data);

}

void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data_C_2 : %s\r\n", data->data);
    uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}
//客户端 读

//客户端  写 十位 各位(0:十位  ， 1:个位)

void sle_client_writer(uint8_t work, uint8_t sf, uint8_t number)
{
    //客户端  写
    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = sizeof(ssapc_write_param_t);
    sle_uart_send_param->data = (uint8_t *)malloc(sle_uart_send_param->data_len * sizeof(uint16_t));  //分配内存
    if(sf == 0)  //十位
    {
        *(sle_uart_send_param->data) = (number/10) | 0x00;
        if(work == 0)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x00;
        }
        else if(work == 1)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x20;
        }
        else if(work == 2)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x40;
        }
        else if(work == 3)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x60;
        }
        else if(work == 1)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x80;
        }
    }
    else if(sf == 1)  //个位
    {
        *(sle_uart_send_param->data) = (number%10) | 0x10;
        if(work == 0)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x00;
        }
        else if(work == 1)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x20;
        }
        else if(work == 2)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x40;
        }
        else if(work == 3)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x60;
        }
        else if(work == 1)
        {
            *(sle_uart_send_param->data) = *(sle_uart_send_param->data) | 0x80;
        }
    }
    
    ssapc_write_cmd(0, g_sle_uart_conn_id, sle_uart_send_param);

    free(sle_uart_send_param->data);   //释放内存
    sle_uart_send_param->data = NULL;
    //客户端  写
}
//客户端  写 十位 各位

//static void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error)
//{
//    unused(error);

//    uint8_t a = 5;

//    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
//    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
//    sle_uart_send_param->data_len = sizeof(ssapc_write_param_t);
//    sle_uart_send_param->data = (uint8_t *)malloc(sle_uart_send_param->data_len * sizeof(uint16_t));  //分配内存
//    *(sle_uart_send_param->data) = 5+'0';

//    ssapc_write_cmd(0, g_sle_uart_conn_id, sle_uart_send_param);

//    free(sle_uart_send_param->data);   //释放内存
//    sle_uart_send_param->data = NULL;
//}

static void *sle_uart_client_task(const char *arg)
{
    unused(arg);
    uart_init_pin();
    uart_init_config();

    //uapi_uart_unregister_rx_callback(CONFIG_SLE_UART_BUS);
    //errcode_t ret = uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS,UART_RX_CONDITION_FULL_OR_IDLE,
                                                 //  1, sle_uart_client_read_int_handler);
    
    
    //if (ret != ERRCODE_SUCC) {
    //    osal_printk("Register uart callback fail.");
    //    return NULL;
    //}
    
    while(1){
    
    
        //osal_msleep(I2C_TASK_DURATION_MS);
        
        //ssd1306_SetCursor(0, 0);
        //ssd1306_DrawString("Hello BearPi", Font_7x10, White);
        //ssd1306_UpdateScreen();
    
        //osal_msleep(20);
        uint8_t TR = (turang()*100)/4096;
        uint8_t YG = (yangguang()*100)/4096;
        uint8_t MQ2 = (MQ2_co2()*100)/4096;
        //printf("t1.txt=\"%d\"\xff\xff\xff",RYHT);
        sle_uart_client_init(sle_uart_notification_cb, sle_uart_indication_cb);  //星闪 读
        sle_client_writer(0, 0, TR);
        sle_client_writer(0, 1, TR);
        sle_client_writer(1, 0, YG);
        sle_client_writer(1, 1, YG);
        sle_client_writer(2, 0, MQ2);
        sle_client_writer(2, 1, MQ2);
        //osal_msleep(20);
        return NULL;
    }

   
}


static void sle_uart_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_client_task, 0, "SLEUartClientTask", SLE_UART_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
    }
    osal_kthread_unlock();
}


app_run(sle_uart_entry);
*/




