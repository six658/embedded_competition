/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: SLE UART Sample Source. \n
 *
 * History: \n
 * 2023-07-17, Create file. \n
 */
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
// #include "pm_clock.h"
#include "sle_low_latency.h"
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER)
#include "securec.h"
#include "sle_uart_server.h"
#include "sle_uart_server_adv.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"
#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT)
#define SLE_UART_TASK_STACK_SIZE            0x600
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"
#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT */

#define SLE_UART_TASK_PRIO                  28
#define SLE_UART_TASK_DURATION_MS           2000
#define SLE_UART_TRANSFER_SIZE              512
#define CONFIG_UART_TXD_PIN                 17
#define CONFIG_UART_RXD_PIN                 18
#define CONFIG_UART_BUS_ID                  1

static uint8_t g_app_uart_rx_buff[SLE_UART_TRANSFER_SIZE] = { 0 };

static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = SLE_UART_TRANSFER_SIZE
};
//串口引脚初始化
// static void uart_init_pin(void)
// {
//     if (CONFIG_SLE_UART_BUS == 0) {
//         uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
//         uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
//     }else if (CONFIG_SLE_UART_BUS == 1) {
//         uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
//         uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
//     }
// }
// //串口基础部分的设置
// static void uart_init_config(void)
// {
//     uart_attr_t attr = {
//         .baud_rate = SLE_UART_BAUDRATE,
//         .data_bits =3,// UART_DATA_BIT_8,
//         .stop_bits = UART_STOP_BIT_1,
//         .parity = UART_PARITY_NONE
//     };

//     uart_pin_config_t pin_config = {
//         .tx_pin = CONFIG_UART_TXD_PIN,
//         .rx_pin = CONFIG_UART_RXD_PIN,
//         .cts_pin = PIN_NONE,
//         .rts_pin = PIN_NONE
//     };
//     uapi_uart_deinit(CONFIG_SLE_UART_BUS);
//     uapi_uart_init(CONFIG_SLE_UART_BUS, &pin_config, &attr, NULL, &g_app_uart_buffer_config);

// }
#include "string.h"























































































#define SLE_UART_BAUDRATE                  9600
#define UART_DATA_BITS                     3
#define UART_STOP_BITS                     1
#define UART_PARITY_BIT                    0

static void uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);
}

static void uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = SLE_UART_BAUDRATE,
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






















































































unsigned char Longitude_Latitude_Buff[4];

typedef struct {
	uint8_t Effect_Flag;
	uint8_t Month;
	uint8_t Day;
	uint8_t Hours;
	uint8_t Minutes;
	char Longitude_Direction;
	char Latitude_Direction;
	float Longitude;
	float Latitude;

} Position_Struct;

Position_Struct Position_Analyse;
char buffer1[50];
union HexToFloat {
	unsigned int hex;
	float f;
};

float hex_array_to_float(unsigned char hex_array[4]) {
	union HexToFloat converter;
	// 将四个十六进制数合并成一个32位整数
	converter.hex = (hex_array[0] << 24) | (hex_array[1] << 16) | (hex_array[2] << 8) | hex_array[3];
	return converter.f;
}


void Uart_Position_Requste(uint8_t *Buff) {
	Position_Analyse.Effect_Flag = *(Buff + 4);
	Position_Analyse.Month = *(Buff + 8);
	Position_Analyse.Day = *(Buff + 10);
	Position_Analyse.Hours = *(Buff + 12) + 8;
	Position_Analyse.Minutes = *(Buff + 14);
	Position_Analyse.Longitude_Direction = *(Buff + 18);
	Position_Analyse.Latitude_Direction = *(Buff + 24);
	Longitude_Latitude_Buff[0] = *(Buff + 19);
	Longitude_Latitude_Buff[1] = *(Buff + 20);
	Longitude_Latitude_Buff[2] = *(Buff + 21);
	Longitude_Latitude_Buff[3] = *(Buff + 22);
	Position_Analyse.Longitude = hex_array_to_float(Longitude_Latitude_Buff);
	Longitude_Latitude_Buff[0] = *(Buff + 25);
	Longitude_Latitude_Buff[1] = *(Buff + 26);
	Longitude_Latitude_Buff[2] = *(Buff + 27);
	Longitude_Latitude_Buff[3] = *(Buff + 28);
	Position_Analyse.Latitude = hex_array_to_float(Longitude_Latitude_Buff);

}
void Uart_Position_Print(const void *buffer)
{
    uint8_t *buff = (uint8_t *)buffer;
    Uart_Position_Requste(buff);
	osal_printk("有效标志%d\r\n", Position_Analyse.Effect_Flag);
	osal_printk("月份%d\r\n", Position_Analyse.Month);
	osal_printk("天数%d\r\n", Position_Analyse.Day);
	osal_printk("小时%d\r\n", Position_Analyse.Hours);
	osal_printk("分钟%d\r\n", Position_Analyse.Minutes);
	osal_printk("经度%c\r\n", Position_Analyse.Latitude_Direction);
	osal_printk("纬度%c\r\n", Position_Analyse.Longitude_Direction);
    snprintf(buffer1, sizeof(buffer1), "%.18f", Position_Analyse.Longitude);
    osal_printk("Converted float: %s\n", buffer1);
    snprintf(buffer1, sizeof(buffer1), "%.18f", Position_Analyse.Latitude);
    osal_printk("Converted float: %s\n", buffer1);
}














































































char* RxFlag_Instance=0;
typedef struct{
					uint8_t H;
					uint8_t F;
					uint8_t D;
					uint8_t S;
				  }DATA;
DATA Pack;


//服务器模式
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER)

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
        osal_printk("\n sle uart recived data : %s\r\n", write_cb_para->value);
        uapi_uart_write(CONFIG_UART_BUS_ID, (uint8_t *)write_cb_para->value, write_cb_para->length, 50);
    }
}








//串口屏收到的信息解析
static void sle_uart_server_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (sle_uart_client_is_connected()) {
    sle_uart_server_send_report_by_handle(buffer, length);
    }  
    else {
        osal_printk("%s sle client is not connected! \r\n", SLE_UART_SERVER_LOG);
    }
}






static void sle_uart_server_create_msgqueue(void)
{
    if (osal_msg_queue_create("sle_uart_server_msgqueue", SLE_UART_SERVER_MSG_QUEUE_LEN, \
        (unsigned long *)&g_sle_uart_server_msgqueue_id, 0, SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE) != OSAL_SUCCESS) {
        osal_printk("^%s sle_uart_server_create_msgqueue message queue create failed!\n", SLE_UART_SERVER_LOG);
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

    sle_uart_server_create_msgqueue();
    sle_uart_server_register_msg(sle_uart_server_write_msgqueue);
    sle_uart_server_init(ssaps_server_read_request_cbk, ssaps_server_write_request_cbk);


    /* UART pinmux. */
    uart_init_pin();

    /* UART init config. */
    uart_init_config();

    uapi_uart_unregister_rx_callback(CONFIG_UART_BUS_ID);
    errcode_t ret = uapi_uart_register_rx_callback(CONFIG_UART_BUS_ID,
                                                   UART_RX_CONDITION_FULL_OR_IDLE,
                                                   1, sle_uart_server_read_int_handler);
    if (ret != ERRCODE_SUCC) {
        osal_printk("%s Register uart callback fail.[%x]\r\n", SLE_UART_SERVER_LOG, ret);
        return NULL;
    }
    while (1) {
        sle_uart_server_rx_buf_init(rx_buf, &rx_length);
        sle_uart_server_receive_msgqueue(rx_buf, &rx_length);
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



































































#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT)

void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data : %s\r\n", data->data);
    uapi_uart_write(CONFIG_UART_BUS_ID, (uint8_t *)(data->data), data->data_len, 50);
}

void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    osal_printk("\n sle uart recived data : %s\r\n", data->data);
    uapi_uart_write(CONFIG_UART_BUS_ID, (uint8_t *)(data->data), data->data_len, 50);
}

static void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)buffer;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

void sle_uart_client_send_data(const uint8_t *data, uint16_t length)
{
    ssapc_write_param_t *sle_uart_send_param = get_g_sle_uart_send_param();
    uint16_t g_sle_uart_conn_id = get_g_sle_uart_conn_id();
    sle_uart_send_param->data_len = length;
    sle_uart_send_param->data = (uint8_t *)data;
    ssapc_write_req(0, g_sle_uart_conn_id, sle_uart_send_param);
}

static void *sle_uart_client_task(const char *arg)
{
    unused(arg);
    /* UART pinmux. */
    uart_init_pin();

    /* UART init config. */
    uart_init_config();
    uapi_uart_unregister_rx_callback(CONFIG_SLE_UART_BUS);
    errcode_t ret = uapi_uart_register_rx_callback(CONFIG_SLE_UART_BUS,
                                                   UART_RX_CONDITION_FULL_OR_IDLE,
                                                   1, sle_uart_client_read_int_handler);
    sle_uart_client_init(sle_uart_notification_cb, sle_uart_indication_cb);
    if (ret != ERRCODE_SUCC) {
        osal_printk("Register uart callback fail.");
        return NULL;
    }

while(1)
{
    sle_uart_client_send_data(test_array, array_length);
    osal_msleep(2000);
}
return NULL;

}


#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT */

static void sle_uart_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER)
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_server_task, 0, "SLEUartServerTask",
                                      SLE_UART_TASK_STACK_SIZE);
#endif 
#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT)
    task_handle = osal_kthread_create((osal_kthread_handler)sle_uart_client_task, 0, "SLEUartDongleTask",
                                      SLE_UART_TASK_STACK_SIZE);
#endif /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT */
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UART_TASK_PRIO);
    }
    osal_kthread_unlock();
}

/* Run the sle_uart_entry. */
app_run(sle_uart_entry);